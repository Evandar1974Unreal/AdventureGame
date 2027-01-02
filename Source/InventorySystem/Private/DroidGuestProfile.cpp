#include "DroidGuestProfile.h"
#include "Itemisation.h"
#include "DroidPower.h"
#include "JsonObjectConverter.h"
#include "Kismet/GameplayStatics.h"
#include "Policies/CondensedJsonPrintPolicy.h"
#include "Serialization/JsonSerializer.h"
#include "UObject/TextProperty.h"

namespace
{
	void SortProfileKeys(const TSharedRef<FJsonObject>& Object)
	{
		TArray<FString> Keys; Object->Values.GetKeys(Keys);
		Keys.Sort([](const FString& A, const FString& B) { return A.ToLower() < B.ToLower(); });
		TMap<FString, TSharedPtr<FJsonValue>> Values;
		TFunction<void(const TSharedPtr<FJsonValue>&)> Visit = [&](const TSharedPtr<FJsonValue>& Value)
		{
			if (Value->Type == EJson::Object) { SortProfileKeys(Value->AsObject().ToSharedRef()); }
			else if (Value->Type == EJson::Array) { for (const auto& Child : Value->AsArray()) { Visit(Child); } }
		};
		for (const FString& Key : Keys) { const auto Value = Object->Values[Key]; Visit(Value); Values.Add(Key.ToLower(), Value); }
		Object->Values = MoveTemp(Values);
	}

	FString ProfileDigest(UGeneratedDroidProfile& Profile, FString& Error)
	{
		const FString Previous = Profile.Checksum;
		Profile.Checksum.Empty();
		const FJsonObjectConverter::CustomExportCallback Export = FJsonObjectConverter::CustomExportCallback::CreateLambda(
			[](FProperty* Property, const void* Value) -> TSharedPtr<FJsonValue>
			{
				if (const FNumericProperty* Number = CastField<FNumericProperty>(Property); Number && Number->IsFloatingPoint())
				{
					const double Numeric = Number->GetFloatingPointPropertyValue(Value);
					return MakeShared<FJsonValueNumber>(Numeric == 0 ? 0.0 : Numeric);
				}
				if (const FTextProperty* Text = CastField<FTextProperty>(Property))
				{ return MakeShared<FJsonValueString>(Text->GetPropertyValue(Value).BuildSourceString()); }
				return nullptr;
			});
		TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
		bool Success = FJsonObjectConverter::UStructToJsonObject(Profile.GetClass(), &Profile, Object, 0, 0, &Export);
		FString Canonical;
		if (Success)
		{
			if (Profile.ItemCatalogHash == UItemCatalog::CreateLegacyDefault(GetTransientPackage())->Fingerprint() ||
				Profile.ItemCatalogHash == UItemCatalog::CreateVersion2Default(GetTransientPackage())->Fingerprint())
			{ FDroidPower::StripLegacyFields(MakeShared<FJsonValueObject>(Object)); }
			SortProfileKeys(Object);
			if (Profile.Version == 1) { Object->RemoveField(TEXT("dispatchprepared")); }
			if (Profile.Version < 3) { Object->RemoveField(TEXT("boundcampaignid")); }
			const auto Writer = TJsonWriterFactory<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>::Create(&Canonical);
			Success = FJsonSerializer::Serialize(Object, Writer);
		}
		Profile.Checksum = Previous;
		if (!Success) { Error = TEXT("Cannot serialize guest profile."); return FString(); }
		return FLevelArchitect::Digest(Canonical);
	}
}

bool UGeneratedDroidProfile::Seal(FString& Error)
{
	Checksum = ProfileDigest(*this, Error);
	return !Checksum.IsEmpty();
}

bool UGeneratedDroidProfile::Validate(FString& Error)
{
	Error.Empty();
	if ((Version != 1 && Version != 2 && Version != 3 && Version != 4 && Version != 5) || Sequence < 1 || !ProfileId.IsValid() || AppliedTransfers.Num() > 256 ||
		(DispatchPrepared && (Version == 1 || !PendingTransfer.IsValid())) ||
		(Version < 3 && BoundCampaignId.IsValid()) || (Version == 3 && (DispatchPrepared != BoundCampaignId.IsValid())) ||
		(Version >= 4 && (!DispatchPrepared || !PendingTransfer.IsValid() || !BoundCampaignId.IsValid())))
	{ Error = TEXT("Unsupported or invalid guest profile header."); return false; }
	UItemCatalog* Catalog = UItemCatalog::CreateDefault(this);
	if (!Catalog || !Catalog->AcceptsFingerprint(ItemCatalogHash))
	{ Error = TEXT("Guest profile item catalog is incompatible."); return false; }
	if (FDroidGuestTransferRules::ContainsDemolitionCharge(Droid))
	{ Error = TEXT("Demolition charges are not supported in droid profiles."); return false; }
	TSet<FGuid> Items, Applied;
	if (!FDroidGuestTransferRules::ValidateDroid(Droid, *Catalog, Items, Error)) { return false; }
	for (const FGuid& Transfer : AppliedTransfers)
	{
		if (!Transfer.IsValid() || Applied.Contains(Transfer) || Transfer == PendingTransfer)
		{ Error = TEXT("Guest profile contains invalid or duplicate transfer receipts."); return false; }
		Applied.Add(Transfer);
	}
	const FString Expected = ProfileDigest(*this, Error);
	if (Expected.IsEmpty() || Checksum != Expected) { Error = TEXT("Guest profile checksum failed."); return false; }
	return true;
}

bool UGeneratedDroidProfile::LockForTransfer(const FGuid& TransferId, FString& Error)
{
	if (!Validate(Error)) { return false; }
	if (!TransferId.IsValid() || PendingTransfer.IsValid() || AppliedTransfers.Contains(TransferId) || AppliedTransfers.Num() >= 256 || Sequence == MAX_int32 || Droid.Health <= 0)
	{ Error = TEXT("Guest profile is locked, disabled or its transfer capacity is exhausted."); return false; }
	const FString PreviousChecksum = Checksum; const int32 PreviousVersion = Version; const bool PreviousDispatch = DispatchPrepared;
	Version = 2; DispatchPrepared = false; PendingTransfer = TransferId; ++Sequence;
	if (Seal(Error)) { return true; }
	Version = PreviousVersion; DispatchPrepared = PreviousDispatch; PendingTransfer.Invalidate(); --Sequence; Checksum = PreviousChecksum; return false;
}

bool UGeneratedDroidProfile::PrepareDispatch(FString& Error)
{
	if (!Validate(Error)) { return false; }
	if (Version != 2 || !PendingTransfer.IsValid() || DispatchPrepared || Sequence == MAX_int32)
	{ Error = TEXT("Guest profile has no unsent transfer to prepare."); return false; }
	const FString PreviousChecksum = Checksum;
	DispatchPrepared = true; ++Sequence;
	if (Seal(Error)) { return true; }
	DispatchPrepared = false; --Sequence; Checksum = PreviousChecksum; return false;
}

bool UGeneratedDroidProfile::PrepareBoundDispatch(const FGuid& CampaignId, FString& Error)
{
	if (!Validate(Error)) { return false; }
	if (Version != 2 || !PendingTransfer.IsValid() || DispatchPrepared || !CampaignId.IsValid() || Sequence == MAX_int32)
	{ Error = TEXT("Guest profile has no unsent transfer or durable campaign identity."); return false; }
	const FString PreviousChecksum = Checksum;
	Version = 3; BoundCampaignId = CampaignId; DispatchPrepared = true; ++Sequence;
	if (Seal(Error)) { return true; }
	Version = 2; BoundCampaignId.Invalidate(); DispatchPrepared = false; --Sequence; Checksum = PreviousChecksum; return false;
}

bool UGeneratedDroidProfile::ApplyReturn(const FDroidReturnReceipt& Receipt, FString& Error)
{
	if (!Validate(Error)) { return false; }
	if (Version >= 4) { Error = TEXT("A staged or retired local export cannot accept a network return."); return false; }
	if (Receipt.ProfileId != ProfileId || !Receipt.TransferId.IsValid()) { Error = TEXT("Return receipt belongs to a different profile."); return false; }
	if (AppliedTransfers.Contains(Receipt.TransferId)) { return true; }
	if (PendingTransfer != Receipt.TransferId || Receipt.Returned.DroidId != Droid.DroidId || AppliedTransfers.Num() >= 256 || Sequence == MAX_int32 ||
		(Version == 3 && Receipt.CampaignId != BoundCampaignId))
	{ Error = TEXT("Return receipt does not match the unresolved transfer or campaign."); return false; }
	if (FDroidGuestTransferRules::ContainsDemolitionCharge(Receipt.Returned))
	{ Error = TEXT("Demolition charges are not supported in droid profiles."); return false; }
	UItemCatalog* Catalog = UItemCatalog::CreateDefault(this); TSet<FGuid> Items;
	if (!FDroidGuestTransferRules::ValidateDroid(Receipt.Returned, *Catalog, Items, Error)) { return false; }
	const FGeneratedDroidSave PreviousDroid = Droid; const FGuid PreviousTransfer = PendingTransfer; const FString PreviousChecksum = Checksum; const bool PreviousDispatch = DispatchPrepared; const FGuid PreviousCampaign = BoundCampaignId;
	Droid = Receipt.Returned; PendingTransfer.Invalidate(); BoundCampaignId.Invalidate(); DispatchPrepared = false; AppliedTransfers.Add(Receipt.TransferId); ++Sequence;
	if (Seal(Error)) { return true; }
	Droid = PreviousDroid; PendingTransfer = PreviousTransfer; BoundCampaignId = PreviousCampaign; DispatchPrepared = PreviousDispatch; AppliedTransfers.Pop(); --Sequence; Checksum = PreviousChecksum; return false;
}

bool UGeneratedDroidProfile::CompleteLocalExport(const FDroidReturnReceipt& Receipt, FString& Error)
{
	if (!Validate(Error)) { return false; }
	if (Version != 4 || Receipt.ProfileId != ProfileId || Receipt.TransferId != PendingTransfer ||
		Receipt.CampaignId != BoundCampaignId || Receipt.Returned.DroidId != Droid.DroidId ||
		Sequence == MAX_int32 || AppliedTransfers.Num() >= 256)
	{ Error = TEXT("Export receipt does not match the staged local profile."); return false; }
	if (FDroidGuestTransferRules::ContainsDemolitionCharge(Receipt.Returned))
	{ Error = TEXT("Demolition charges are not supported in droid profiles."); return false; }
	UItemCatalog* Catalog = UItemCatalog::CreateDefault(this); TSet<FGuid> Items;
	if (!FDroidGuestTransferRules::ValidateDroid(Receipt.Returned, *Catalog, Items, Error)) { return false; }
	const FGeneratedDroidSave PreviousDroid = Droid; const FGuid Transfer = PendingTransfer; const FGuid Campaign = BoundCampaignId;
	const FString PreviousChecksum = Checksum;
	Droid = Receipt.Returned; PendingTransfer.Invalidate(); BoundCampaignId.Invalidate(); DispatchPrepared = false;
	AppliedTransfers.Add(Transfer); Version = 3; ++Sequence;
	if (Seal(Error)) { return true; }
	Droid = PreviousDroid; PendingTransfer = Transfer; BoundCampaignId = Campaign; DispatchPrepared = true;
	AppliedTransfers.Pop(); Version = 4; --Sequence; Checksum = PreviousChecksum; return false;
}

bool UGeneratedDroidProfile::RetireLocalExport(const FDroidCancellationReceipt& Receipt, FString& Error)
{
	if (!Validate(Error)) { return false; }
	if (Receipt.ProfileId != ProfileId || Receipt.TransferId != PendingTransfer || Receipt.CampaignId != BoundCampaignId || Receipt.DroidId != Droid.DroidId || (Version != 4 && Version != 5))
	{ Error = TEXT("Export retirement does not match the staged local profile."); return false; }
	if (Version == 5) { return true; }
	if (Sequence == MAX_int32) { Error = TEXT("Export profile sequence is exhausted."); return false; }
	const FString PreviousChecksum = Checksum;
	Version = 5; ++Sequence;
	if (Seal(Error)) { return true; }
	Version = 4; --Sequence; Checksum = PreviousChecksum; return false;
}

bool UGeneratedDroidProfile::ApplyCancellation(const FDroidCancellationReceipt& Receipt, FString& Error)
{
	if (!Validate(Error)) { return false; }
	if (Receipt.ProfileId != ProfileId || !Receipt.TransferId.IsValid()) { Error = TEXT("Cancellation belongs to a different profile."); return false; }
	if (AppliedTransfers.Contains(Receipt.TransferId)) { return true; }
	if (Version != 3 || !DispatchPrepared || Receipt.CampaignId != BoundCampaignId || Receipt.TransferId != PendingTransfer ||
		Receipt.DroidId != Droid.DroidId || AppliedTransfers.Num() >= 256 || Sequence == MAX_int32)
	{ Error = TEXT("Cancellation does not match the bound unresolved transfer."); return false; }
	const FString PreviousChecksum = Checksum; const FGuid PreviousTransfer = PendingTransfer; const FGuid PreviousCampaign = BoundCampaignId;
	PendingTransfer.Invalidate(); BoundCampaignId.Invalidate(); DispatchPrepared = false; AppliedTransfers.Add(Receipt.TransferId); ++Sequence;
	if (Seal(Error)) { return true; }
	PendingTransfer = PreviousTransfer; BoundCampaignId = PreviousCampaign; DispatchPrepared = true; AppliedTransfers.Pop(); --Sequence; Checksum = PreviousChecksum; return false;
}

bool UGeneratedDroidProfile::CancelRejectedTransfer(const FGuid& TransferId, FString& Error)
{
	if (!Validate(Error)) { return false; }
	if (Version != 2 || DispatchPrepared || !TransferId.IsValid() || PendingTransfer != TransferId || Sequence == MAX_int32 || AppliedTransfers.Num() >= 256)
	{ Error = TEXT("Only a provably undispatched transfer can be cancelled locally."); return false; }
	const FString PreviousChecksum = Checksum;
	PendingTransfer.Invalidate(); AppliedTransfers.Add(TransferId); ++Sequence;
	if (Seal(Error)) { return true; }
	PendingTransfer = TransferId; AppliedTransfers.Pop(); --Sequence; Checksum = PreviousChecksum; return false;
}

namespace
{
	FString GuestSlot(const FGuid& ProfileId, int32 Index)
	{
		return FString::Printf(TEXT("DroidGuest_%s_%d"), *ProfileId.ToString(EGuidFormats::Digits), Index);
	}

	bool ReadGuestSlots(const FGuid& ProfileId, UGeneratedDroidProfile*& Latest, int32& LatestIndex, FString& Error)
	{
		Latest = nullptr; LatestIndex = INDEX_NONE;
		if (!ProfileId.IsValid()) { Error = TEXT("Invalid guest profile identity."); return false; }
		for (int32 Index = 0; Index != 2; ++Index)
		{
			const FString Slot = GuestSlot(ProfileId, Index);
			if (!UGameplayStatics::DoesSaveGameExist(Slot, 0)) { continue; }
			UGeneratedDroidProfile* Profile = Cast<UGeneratedDroidProfile>(UGameplayStatics::LoadGameFromSlot(Slot, 0));
			if (!Profile || Profile->ProfileId != ProfileId || !Profile->Validate(Error))
			{ Error = TEXT("Guest profile slot is unreadable or incompatible; refusing rollback."); return false; }
			if (Latest && Profile->Sequence == Latest->Sequence && Profile->Checksum != Latest->Checksum)
			{ Error = TEXT("Conflicting guest profile generations."); return false; }
			if (!Latest || Profile->Sequence > Latest->Sequence) { Latest = Profile; LatestIndex = Index; }
		}
		return true;
	}
}

bool FDroidGuestProfileStore::Load(const FGuid& ProfileId, UGeneratedDroidProfile*& OutProfile, FString& Error)
{
	Error.Empty(); int32 Index;
	return ReadGuestSlots(ProfileId, OutProfile, Index, Error);
}

bool FDroidGuestProfileStore::Write(UGeneratedDroidProfile* Candidate, int32 ExpectedSequence, const FString& ExpectedChecksum, FString& Error)
{
	Error.Empty();
	if (!Candidate || !Candidate->Validate(Error)) { if (Error.IsEmpty()) { Error = TEXT("Invalid guest profile candidate."); } return false; }
	UGeneratedDroidProfile* Existing = nullptr; int32 Index;
	if (!ReadGuestSlots(Candidate->ProfileId, Existing, Index, Error)) { return false; }
	if ((Existing && (Existing->Sequence != ExpectedSequence || Existing->Checksum != ExpectedChecksum ||
		Existing->Sequence == MAX_int32 || Candidate->Sequence != Existing->Sequence + 1)) ||
		(!Existing && (ExpectedSequence != 0 || !ExpectedChecksum.IsEmpty() || Candidate->Sequence != 1)))
	{ Error = TEXT("Guest profile changed externally; refusing to overwrite it."); return false; }
	const FString Slot = GuestSlot(Candidate->ProfileId, Index == 0 ? 1 : 0);
	if (!UGameplayStatics::SaveGameToSlot(Candidate, Slot, 0))
	{ Error = TEXT("Guest profile write failed; previous generation retained."); return false; }
	UGeneratedDroidProfile* ReadBack = Cast<UGeneratedDroidProfile>(UGameplayStatics::LoadGameFromSlot(Slot, 0));
	if (!ReadBack || !ReadBack->Validate(Error) || ReadBack->Sequence != Candidate->Sequence || ReadBack->Checksum != Candidate->Checksum)
	{ Error = TEXT("Guest profile read-back verification failed; previous generation retained."); return false; }
	return true;
}
