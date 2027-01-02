#include "DroidGuestTransfer.h"
#include "DroidGuestProfile.h"
#include "GeneratedCampaign.h"
#include "Itemisation.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDroidGuestTransferTest, "Adventure.Squad.GuestTransferRules", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FDroidGuestTransferTest::RunTest(const FString& Parameters)
{
	UItemCatalog* Catalog = UItemCatalog::CreateDefault(GetTransientPackage());
	FString Error;
	TArray<FGeneratedDroidSave> Active;
	for (int32 Slot = 0; Slot < 4; ++Slot)
	{
		FGeneratedDroidSave Droid;
		Droid.DroidId = FGuid(1, 2, 3, Slot + 1); Droid.Slot = Slot;
		Droid.Inventory.SetNum(64); Droid.Equipment.SetNum(int32(E_EquipmentSlot::ES_TotalCount));
		Droid.Health = 70 + Slot;
		if (!UItemisationLibrary::RollItem(Catalog, TEXT("Internal.0"), Slot + 1, 1, E_Quality::Q_Common,
			Droid.Equipment[int32(E_EquipmentSlot::ES_Accessory)], Error)) { AddError(Error); return false; }
		Active.Add(MoveTemp(Droid));
	}
	FGeneratedDroidSave Guest = Active[1]; Guest.DroidId = FGuid(9, 8, 7, 6);
	if (!UItemisationLibrary::RollItem(Catalog, TEXT("Internal.0"), 999, 1, E_Quality::Q_Common,
		Guest.Equipment[int32(E_EquipmentSlot::ES_Accessory)], Error)) { AddError(Error); return false; }
	const FGuid Profile(10, 11, 12, 13), Transfer(20, 21, 22, 23);
	TArray<FDroidGuestTransfer> Transfers, NextTransfers;
	TArray<FDroidReturnReceipt> Receipts, NextReceipts;
	TArray<F_InventoryItem> WorldItems;
	TArray<FGeneratedDroidSave> Next;
	if (!TestTrue(TEXT("Prepare valid guest import"), FDroidGuestTransferRules::PrepareImport(Active, Transfers, Receipts, WorldItems,
		Guest, Catalog->Fingerprint(), Profile, Transfer, 1, *Catalog, Next, NextTransfers, Error))) { AddError(Error); return false; }
	TestEqual(TEXT("Input host state remains unchanged"), Active[1].DroidId, FGuid(1, 2, 3, 2));
	TestEqual(TEXT("Imported droid occupies requested slot"), Next[1].DroidId, Guest.DroidId);
	TestEqual(TEXT("Displaced host is parked"), NextTransfers[0].Parked.DroidId, Active[1].DroidId);
	F_InventoryItem Charge;
	if (!UItemisationLibrary::RollItem(UItemCatalog::CreateDemolitionDefault(GetTransientPackage()), TEXT("Utility.DemolitionCharge"), 600, 1, E_Quality::Q_Common, Charge, Error)) { AddError(Error); return false; }
	FGeneratedDroidSave GuestWithCharge = Guest; GuestWithCharge.Inventory[0] = Charge;
	TArray<FGeneratedDroidSave> RejectedCharge = Active; TArray<FDroidGuestTransfer> RejectedChargeTransfers;
	TestFalse(TEXT("Guest import rejects unsupported charge"), FDroidGuestTransferRules::PrepareImport(Active, Transfers, Receipts, WorldItems,
		GuestWithCharge, Catalog->Fingerprint(), Profile, Transfer, 1, *Catalog, RejectedCharge, RejectedChargeTransfers, Error));
	TestTrue(TEXT("Rejected charge import preserves output"), RejectedCharge[1].DroidId == Active[1].DroidId && RejectedChargeTransfers.IsEmpty());
	UGeneratedDroidProfile* Unsupported = NewObject<UGeneratedDroidProfile>();
	Unsupported->ProfileId = Profile; Unsupported->ItemCatalogHash = Catalog->Fingerprint(); Unsupported->Droid = GuestWithCharge;
	if (!Unsupported->Seal(Error)) { AddError(Error); return false; }
	TestFalse(TEXT("Existing profile version rejects charge even with valid checksum"), Unsupported->Validate(Error));
	UGeneratedDroidProfile* Local = NewObject<UGeneratedDroidProfile>();
	Local->ProfileId = Profile; Local->ItemCatalogHash = Catalog->Fingerprint(); Local->Droid = Guest;
	if (!TestTrue(TEXT("Seal local profile"), Local->Seal(Error)) || !TestTrue(TEXT("Lock profile before offer"), Local->LockForTransfer(Transfer, Error)))
	{ AddError(Error); return false; }
	TestFalse(TEXT("Locked profile cannot be offered twice"), Local->LockForTransfer(FGuid(40, 41, 42, 43), Error));
	TArray<uint8> ProfileBytes;
	TestTrue(TEXT("Serialize locked profile"), UGameplayStatics::SaveGameToMemory(Local, ProfileBytes));
	Local = Cast<UGeneratedDroidProfile>(UGameplayStatics::LoadGameFromMemory(ProfileBytes));
	if (!TestNotNull(TEXT("Deserialize locked profile"), Local) || !TestTrue(TEXT("Validate locked profile"), Local->Validate(Error)))
	{ AddError(Error); return false; }
	TestEqual(TEXT("Unresolved transfer survives reload"), Local->PendingTransfer, Transfer);
	UGeneratedCampaignSave* Save = NewObject<UGeneratedCampaignSave>();
	Save->Schema = 4; Save->Sequence = 1; Save->Inventory.SetNum(64);
	Save->LayoutHash = TEXT("1234567890123456789012345678901234567890"); Save->ItemCatalogHash = Catalog->Fingerprint();
	Save->Squad = Next; Save->GuestTransfers = NextTransfers;
	if (!TestTrue(TEXT("Seal guest journal"), Save->Seal(Error)) || !TestTrue(TEXT("Validate guest journal"), Save->Validate(Error)))
	{ AddError(Error); return false; }
	TArray<uint8> Bytes;
	TestTrue(TEXT("Serialize journal"), UGameplayStatics::SaveGameToMemory(Save, Bytes));
	UGeneratedCampaignSave* Loaded = Cast<UGeneratedCampaignSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
	if (!TestNotNull(TEXT("Deserialize journal"), Loaded) || !TestTrue(TEXT("Validate restored journal"), Loaded->Validate(Error)))
	{ AddError(Error); return false; }
	TestEqual(TEXT("Parked droid survives binary round trip"), Loaded->GuestTransfers[0].Parked.DroidId, Active[1].DroidId);
	Loaded->GuestTransfers[0].Parked.Inventory[0] = Loaded->Squad[0].Equipment[int32(E_EquipmentSlot::ES_Accessory)];
	Loaded->Seal(Error);
	TestFalse(TEXT("Duplicate parked and active item rejected"), Loaded->Validate(Error));
	TArray<FGeneratedDroidSave> Rejected = Active;
	TArray<FDroidGuestTransfer> RejectedTransfers;
	TestFalse(TEXT("Duplicate import rejected"), FDroidGuestTransferRules::PrepareImport(Next, NextTransfers, Receipts, WorldItems,
		Guest, Catalog->Fingerprint(), Profile, Transfer, 2, *Catalog, Rejected, RejectedTransfers, Error));
	TestEqual(TEXT("Rejected import preserves outputs"), Rejected[1].DroidId, Active[1].DroidId);
	Guest.DroidId = FGuid(30, 31, 32, 33);
	Guest.Equipment[int32(E_EquipmentSlot::ES_Accessory)] = Active[0].Equipment[int32(E_EquipmentSlot::ES_Accessory)];
	TestFalse(TEXT("Duplicate item across guest and host rejected"), FDroidGuestTransferRules::PrepareImport(Active, Transfers, Receipts, WorldItems,
		Guest, Catalog->Fingerprint(), Profile, Transfer, 1, *Catalog, Rejected, RejectedTransfers, Error));
	TestFalse(TEXT("Incompatible catalog rejected"), FDroidGuestTransferRules::PrepareImport(Active, Transfers, Receipts, WorldItems,
		Guest, TEXT("different"), Profile, Transfer, 1, *Catalog, Rejected, RejectedTransfers, Error));
	Next[1].Health = 41; Next[1].Transform.SetLocation(FVector(300, 400, 90));
	FDroidReturnReceipt Receipt;
	TArray<FGeneratedDroidSave> Returned;
	TArray<FDroidGuestTransfer> ReturnedTransfers;
	Next[1].Inventory[0] = Charge;
	TestFalse(TEXT("Guest return rejects charge before committing"), FDroidGuestTransferRules::PrepareReturn(Next, NextTransfers, Receipts, WorldItems, *Catalog,
		Transfer, Returned, ReturnedTransfers, NextReceipts, Receipt, Error));
	TestTrue(TEXT("Rejected return preserves guest and outputs"), Next[1].Inventory[0].Instance.Identity == Charge.Instance.Identity && Returned.IsEmpty() && ReturnedTransfers.IsEmpty() && NextReceipts.IsEmpty());
	Next[1].Inventory[0] = F_InventoryItem();
	if (!TestTrue(TEXT("Prepare guest return"), FDroidGuestTransferRules::PrepareReturn(Next, NextTransfers, Receipts, WorldItems, *Catalog,
		Transfer, Returned, ReturnedTransfers, NextReceipts, Receipt, Error))) { AddError(Error); return false; }
	TestEqual(TEXT("Parked host restored unchanged"), Returned[1].DroidId, Active[1].DroidId);
	TestEqual(TEXT("Parked host health restored"), Returned[1].Health, Active[1].Health);
	TestEqual(TEXT("Restored host uses current guest location"), Returned[1].Transform.GetLocation(), Next[1].Transform.GetLocation());
	TestEqual(TEXT("Return captures guest health"), Receipt.Returned.Health, 41.f);
	TestEqual(TEXT("Reservation removed"), ReturnedTransfers.Num(), 0);
	FDroidReturnReceipt Retry;
	TArray<FGeneratedDroidSave> RetryActive; TArray<FDroidGuestTransfer> RetryTransfers; TArray<FDroidReturnReceipt> RetryReceipts;
	TestTrue(TEXT("Return retry returns existing receipt"), FDroidGuestTransferRules::PrepareReturn(Returned, ReturnedTransfers, NextReceipts,
		WorldItems, *Catalog, Transfer, RetryActive, RetryTransfers, RetryReceipts, Retry, Error));
	TestEqual(TEXT("Retry does not create another receipt"), RetryReceipts.Num(), 1);
	TestEqual(TEXT("Retry returns the same droid"), Retry.Returned.DroidId, Receipt.Returned.DroidId);
	FDroidReturnReceipt Wrong = Receipt; Wrong.ProfileId = FGuid(77, 78, 79, 80);
	TestFalse(TEXT("Wrong profile receipt rejected"), Local->ApplyReturn(Wrong, Error));
	FDroidReturnReceipt ChargeReceipt = Receipt; ChargeReceipt.Returned.Inventory[0] = Charge;
	const int32 LockedSequence = Local->Sequence; const FString LockedChecksum = Local->Checksum;
	TestFalse(TEXT("Profile rejects return receipt containing charge"), Local->ApplyReturn(ChargeReceipt, Error));
	TestTrue(TEXT("Rejected receipt preserves profile lock"), Local->PendingTransfer == Transfer && Local->Sequence == LockedSequence && Local->Checksum == LockedChecksum);
	UGeneratedDroidProfile* Staged = DuplicateObject<UGeneratedDroidProfile>(Local, GetTransientPackage());
	Staged->Version = 4; Staged->DispatchPrepared = true; Staged->BoundCampaignId = FGuid(70, 71, 72, 73);
	ChargeReceipt.CampaignId = Staged->BoundCampaignId;
	if (!Staged->Seal(Error)) { AddError(Error); return false; }
	TestFalse(TEXT("Staged export rejects charge receipt"), Staged->CompleteLocalExport(ChargeReceipt, Error));
	TestTrue(TEXT("Rejected export receipt retains stage"), Staged->Version == 4 && Staged->PendingTransfer == Transfer);
	if (!TestTrue(TEXT("Apply matching return"), Local->ApplyReturn(Receipt, Error))) { AddError(Error); return false; }
	TestFalse(TEXT("Return releases local profile lock"), Local->PendingTransfer.IsValid());
	TestEqual(TEXT("Return applies exact health"), Local->Droid.Health, 41.f);
	const int32 AppliedSequence = Local->Sequence;
	Local->Droid.Health = 35; Local->Seal(Error);
	TestTrue(TEXT("Repeated receipt is accepted"), Local->ApplyReturn(Receipt, Error));
	TestEqual(TEXT("Repeated receipt does not reapply state"), Local->Droid.Health, 35.f);
	TestEqual(TEXT("Repeated receipt does not increment sequence"), Local->Sequence, AppliedSequence);
	TestFalse(TEXT("Previously applied transfer ID cannot be reused"), Local->LockForTransfer(Transfer, Error));
	Save->Squad = Returned; Save->GuestTransfers = ReturnedTransfers; Save->GuestReceipts = NextReceipts;
	TestTrue(TEXT("Seal return receipt"), Save->Seal(Error));
	TestTrue(TEXT("Validate returned roster and receipt"), Save->Validate(Error));
	Bytes.Reset(); UGameplayStatics::SaveGameToMemory(Save, Bytes);
	Loaded = Cast<UGeneratedCampaignSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
	if (!TestNotNull(TEXT("Deserialize return receipt"), Loaded) || !TestTrue(TEXT("Validate restored receipt"), Loaded->Validate(Error)))
	{ AddError(Error); return false; }
	TestEqual(TEXT("Returned state persists"), Loaded->GuestReceipts[0].Returned.Health, 41.f);
	return true;
}
#endif
