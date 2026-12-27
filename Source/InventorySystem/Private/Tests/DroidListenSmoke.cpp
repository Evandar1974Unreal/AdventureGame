#include "GeneratedCampaign.h"
#include "DroidSessionRecovery.h"
#include "Engine/GameInstance.h"

#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
#include "DroidGuestProfile.h"
#include "DroidInstructions.h"
#include "DroidSessionWidget.h"
#include "BaseInventoryComponent.h"
#include "GeneratedLevel.h"
#include "LevelBuilder.h"
#include "LevelMechanism.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Serialization/BufferArchive.h"
#include "Serialization/ObjectAndNameAsStringProxyArchive.h"
#include "UnrealClient.h"
#include "HAL/FileManager.h"

namespace
{
	FString ListenDroidFingerprint(UGeneratedDroidProfile* Profile)
	{
		UGeneratedDroidProfile* Canonical = DuplicateObject<UGeneratedDroidProfile>(Profile, GetTransientPackage());
		Canonical->Version = 3; Canonical->Sequence = 1; Canonical->PendingTransfer.Invalidate();
		Canonical->BoundCampaignId.Invalidate(); Canonical->DispatchPrepared = false; Canonical->AppliedTransfers.Empty();
		FString Error;
		return Canonical->Seal(Error) ? Canonical->Checksum : FString();
	}
}

void AGeneratedCampaignController::OnListenSmokeSignal(const FString& Signal)
{
	if (FParse::Param(FCommandLine::Get(), TEXT("SquadNetLiftSmoke")) && IsLocalController() && !HasAuthority())
	{
		AGeneratedCampaignPlayer* Droid = Cast<AGeneratedCampaignPlayer>(GetPawn());
		UPrimitiveComponent* Base = Droid ? Droid->GetMovementBase() : nullptr;
		ALevelMechanism* Lift = Base ? Cast<ALevelMechanism>(Base->GetOwner()) : nullptr;
		if (Signal == TEXT("ListenLift start"))
		{
			if (!Lift || !Lift->bLift) { UE_LOG(LogTemp, Error, TEXT("ListenLift FAIL: client is not based on replicated lift.")); ListenMovementPhase = -1; }
			else { ListenMovementOrigin = Droid->GetActorLocation() - Lift->GetActorLocation(); ListenMovementPhase = 1; UE_LOG(LogTemp, Display, TEXT("ListenLift client boarded id=%d"), Lift->StableId); }
		}
		else if (Signal == TEXT("ListenLift verify") && ListenMovementPhase == 1)
		{
			const float Drift = Lift ? FVector::Dist(Droid->GetActorLocation() - Lift->GetActorLocation(), ListenMovementOrigin) : -1;
			if (!Lift || !Lift->bLift || Drift > 35) { UE_LOG(LogTemp, Error, TEXT("ListenLift FAIL: client lost platform or drift=%.2f"), Drift); }
			else { UE_LOG(LogTemp, Display, TEXT("ListenLift PASS: client rode replicated lift id=%d drift=%.2f"), Lift->StableId, Drift); }
			ListenMovementPhase = 2;
		}
		return;
	}
	if (!FParse::Param(FCommandLine::Get(), TEXT("SquadNetTransitionSmoke")) || !IsLocalController() || HasAuthority() || LocalWorldEpoch() < 2) { return; }
	if (Signal == TEXT("ListenTransition movement check") && ListenMovementPhase == 0)
	{
		ListenMovementStarted = FPlatformTime::Seconds(); ListenMovementPhase = 10;
		return;
	}
	if (Signal == TEXT("ListenTransition correction check") && ListenMovementPhase == 4)
	{
		if (AGeneratedCampaignPlayer* Droid = Cast<AGeneratedCampaignPlayer>(GetPawn()))
		{ Droid->Forward = 1; ListenMovementStarted = FPlatformTime::Seconds(); ListenMovementPhase = 5; }
		return;
	}
	if (Signal != TEXT("ListenTransition race start") || ListenSmokePhase != 0) { return; }
	if (const AGeneratedCampaignPlayer* Droid = Cast<AGeneratedCampaignPlayer>(GetPawn()); Droid && Droid->DroidId.IsValid())
	{
		ListenSmokePhase = 1;
		ServerClaimDroid(LocalWorldEpoch(), Droid->DroidId, 3);
		UE_LOG(LogTemp, Display, TEXT("ListenTransition client claim requested epoch=%d current=%d"), LocalWorldEpoch(), Droid->SquadSlot);
	}
}

void AGeneratedCampaignController::TickListenSmoke()
{
	if (!IsLocalController()) { return; }
	const int32 NetMode = int32(GetNetMode());
	if (ListenSmokeNetMode != NetMode) { ListenSmokeNetMode = NetMode; ListenSmokePhase = 0; }
	if (ListenSmokePhase < 0 || FPlatformTime::Seconds() < ListenSmokeNext) { return; }
	ListenSmokeNext = FPlatformTime::Seconds() + 0.25;
#if WITH_DEV_AUTOMATION_TESTS
	FString ReconcileId;
	const bool InterruptExport = FParse::Param(FCommandLine::Get(), TEXT("SquadExportInterruptSmoke"));
	const bool ReconcileExport = FParse::Value(FCommandLine::Get(), TEXT("SquadExportReconcileSmoke="), ReconcileId);
	if ((InterruptExport || ReconcileExport) && GetNetMode() == NM_Standalone)
	{
		AGeneratedCampaignGameMode* Mode = GetWorld()->GetAuthGameMode<AGeneratedCampaignGameMode>();
		if (!Mode || Mode->IsLoading() || Mode->Squad.Num() != 4 || !GetPawn()) { return; }
		ListenSmokePhase = -1; FString Error; FGuid Id;
		if (InterruptExport)
		{
			bool Interrupted = false;
			Mode->ExportAfterRetirementCommitForTest = [&]() { Interrupted = true; return false; };
			Mode->ExportAfterStagingForTest = [&]() { FString LocalError; Mode->RecoverSquadExport(this, Id, LocalError); };
			const bool Exported = Mode->ExportSquadMember(this, 1, Id, Error);
			Mode->ExportAfterStagingForTest = nullptr; Mode->ExportAfterRetirementCommitForTest = nullptr;
			UGeneratedDroidProfile* Profile = nullptr;
			if (Exported || !Interrupted || !FDroidGuestProfileStore::Load(Id, Profile, Error) || !Profile || Profile->Version != 4)
			{ UE_LOG(LogTemp, Error, TEXT("ExportRestart FAIL: could not stage interrupted retirement: %s"), *Error); return; }
			UE_LOG(LogTemp, Display, TEXT("ExportRestart STAGED profile=%s droid=%s"), *Id.ToString(EGuidFormats::Digits), *Profile->Droid.DroidId.ToString(EGuidFormats::Digits));
			return;
		}
		UGeneratedDroidProfile* Profile = nullptr;
		if (!FGuid::Parse(ReconcileId, Id) || !FDroidGuestProfileStore::Load(Id, Profile, Error) || !Profile || Profile->Version != 4 ||
			Mode->Squad[1]->DroidId != Profile->Droid.DroidId ||
			Mode->Squad[1]->Items->Equipment[int32(E_EquipmentSlot::ES_Weapon)].Instance.Identity != Profile->Droid.Equipment[int32(E_EquipmentSlot::ES_Weapon)].Instance.Identity)
		{ UE_LOG(LogTemp, Error, TEXT("ExportRestart FAIL: staged source was not restored: %s"), *Error); return; }
		ToggleSessionPanel();
		if (!SessionPanel) { UE_LOG(LogTemp, Error, TEXT("ExportRestart FAIL: panel unavailable.")); return; }
		SessionPanel->SmokeSet(Id.ToString(), FString(), 2); SessionPanel->SmokeClick(12); SessionPanel->SmokeClick(12);
		Profile = nullptr;
		if (!FDroidGuestProfileStore::Load(Id, Profile, Error) || !Profile || Profile->Version != 5 || !Mode->RecoverSquadExport(this, Id, Error))
		{ UE_LOG(LogTemp, Error, TEXT("ExportRestart FAIL: retirement not durably reconciled: %s"), *Error); return; }
		UE_LOG(LogTemp, Display, TEXT("ExportRestart PASS: source and exact weapon restored; staged profile retired and retry verified."));
		return;
	}
#endif
	FString PreviewPath;
	if (FParse::Value(FCommandLine::Get(), TEXT("SquadUIPreviewSmoke="), PreviewPath) && GetNetMode() == NM_Standalone)
	{
		AGeneratedCampaignGameMode* Mode = GetWorld()->GetAuthGameMode<AGeneratedCampaignGameMode>();
		if (ListenSmokePhase == 0 && Mode && !Mode->IsLoading() && GetPawn())
		{ ToggleSessionPanel(); ListenSmokePhase = 1; ListenSmokeNext = FPlatformTime::Seconds() + 2.0; return; }
		if (ListenSmokePhase == 1 && SessionPanel && SessionPanel->IsInViewport())
		{
			ListenSmokePhase = -1;
			if (IFileManager::Get().FileExists(*PreviewPath)) { UE_LOG(LogTemp, Error, TEXT("ListenUI preview refused to overwrite existing file.")); return; }
			FScreenshotRequest::RequestScreenshot(PreviewPath, true, false);
			UE_LOG(LogTemp, Display, TEXT("ListenUI rendered screenshot requested: %s"), *PreviewPath);
		}
		return;
	}
	FString HostSlot, JoinAddress;
	const bool HostTravel = FParse::Value(FCommandLine::Get(), TEXT("SquadUIHostSmoke="), HostSlot);
	const bool JoinTravel = FParse::Value(FCommandLine::Get(), TEXT("SquadUIJoinSmoke="), JoinAddress);
	if ((HostTravel || JoinTravel) && GetNetMode() == NM_Standalone && ListenSmokePhase == 0)
	{
		AGeneratedCampaignGameMode* Mode = GetWorld()->GetAuthGameMode<AGeneratedCampaignGameMode>();
		if (!Mode || Mode->IsLoading() || !GetPawn()) { return; }
		ToggleSessionPanel();
		if (!SessionPanel || !SessionPanel->IsInViewport()) { ListenSmokePhase = -1; UE_LOG(LogTemp, Error, TEXT("ListenUI FAIL: panel failed to open.")); return; }
		SessionPanel->SmokeSetNetwork(HostSlot, JoinAddress);
		if (JoinTravel && FParse::Param(FCommandLine::Get(), TEXT("SquadUIExportSmoke")))
		{
			UDroidSessionRecovery* Recovery = GetWorld()->GetGameInstance()->GetSubsystem<UDroidSessionRecovery>();
			if (!Recovery || !Mode->Squad.IsValidIndex(1) || !Mode->Squad[1]) { ListenSmokePhase = -1; return; }
			Recovery->SmokeExportDroid = Mode->Squad[1]->DroidId;
			Recovery->SmokeExportWeapon = Mode->Squad[1]->Items->Equipment[int32(E_EquipmentSlot::ES_Weapon)].Instance.Identity;
			Recovery->SmokeExportChip = Mode->Squad[1]->Items->Equipment[int32(E_EquipmentSlot::ES_Accessory)].Instance.Identity;
			SessionPanel->SmokeSet(FString(), FString(), 2); SessionPanel->SmokeClick(11); SessionPanel->SmokeClick(11);
			if (!FGuid::Parse(SessionPanel->SmokeProfile(), Recovery->SmokeExportProfile) || Mode->Squad[1]->DroidId == Recovery->SmokeExportDroid)
			{ ListenSmokePhase = -1; UE_LOG(LogTemp, Error, TEXT("ListenUI FAIL: squad export failed.")); return; }
			UE_LOG(LogTemp, Display, TEXT("ListenUI created profile=%s from squad droid=%s"), *Recovery->SmokeExportProfile.ToString(), *Recovery->SmokeExportDroid.ToString());
		}
		ListenSmokePhase = 1;
		UE_LOG(LogTemp, Display, TEXT("ListenUI panel opened; requesting %s through two button clicks."), HostTravel ? TEXT("host") : TEXT("join"));
		SessionPanel->SmokeClick(HostTravel ? 0 : 1); SessionPanel->SmokeClick(HostTravel ? 0 : 1);
		return;
	}
	if (HasAuthority() || GetNetMode() != NM_Client) { return; }
	if (FParse::Param(FCommandLine::Get(), TEXT("SquadUISmoke")))
	{
		const AGeneratedCampaignWorldState* State = GetWorld()->GetGameState<AGeneratedCampaignWorldState>();
		AGeneratedCampaignPlayer* Droid = Cast<AGeneratedCampaignPlayer>(GetPawn());
		if (ListenSmokePhase == 0 && Droid && LocalWorldEpoch() > 0 && State && State->WorldDescriptor.CampaignId.IsValid())
		{
			ToggleSessionPanel();
			if (!SessionPanel || !SessionPanel->IsInViewport()) { ListenSmokePhase = -1; UE_LOG(LogTemp, Error, TEXT("ListenUI FAIL: guest panel unavailable.")); return; }
			FGuid ProfileId;
			if (FParse::Param(FCommandLine::Get(), TEXT("SquadUIExportSmoke")))
			{
				UDroidSessionRecovery* Recovery = GetWorld()->GetGameInstance()->GetSubsystem<UDroidSessionRecovery>();
				if (!Recovery || !Recovery->SmokeExportProfile.IsValid()) { ListenSmokePhase = -1; return; }
				ProfileId = Recovery->SmokeExportProfile; SessionPanel->SmokeSet(ProfileId.ToString(), FString(), 1);
				FString Error; UGeneratedDroidProfile* Profile = nullptr;
				if (!FDroidGuestProfileStore::Load(ProfileId, Profile, Error) || !Profile || Profile->Droid.DroidId != Recovery->SmokeExportDroid)
				{ ListenSmokePhase = -1; UE_LOG(LogTemp, Error, TEXT("ListenUI FAIL: exported droid identity changed.")); return; }
			}
			else
			{
				SessionPanel->SmokeClick(2); SessionPanel->SmokeClick(2);
				if (!FGuid::Parse(SessionPanel->SmokeProfile(), ProfileId)) { ListenSmokePhase = -1; UE_LOG(LogTemp, Error, TEXT("ListenUI FAIL: profile creation failed.")); return; }
				UE_LOG(LogTemp, Display, TEXT("ListenUI created profile=%s"), *ProfileId.ToString());
			}
			if (FParse::Param(FCommandLine::Get(), TEXT("SquadUIExitSmoke")))
			{
				if (UDroidSessionRecovery* Recovery = GetWorld()->GetGameInstance()->GetSubsystem<UDroidSessionRecovery>()) { Recovery->SmokeExportProfile = ProfileId; }
			}
			SessionPanel->SmokeClick(4);
			SessionPanel->SmokeSet(TEXT("invalid"), FString(), 1); SessionPanel->SmokeClick(4);
			SessionPanel->SmokeSet(ProfileId.ToString(), FString(), 1); SessionPanel->SmokeClick(4);
			FString Error; UGeneratedDroidProfile* Check = nullptr;
			if (!FDroidGuestProfileStore::Load(ProfileId, Check, Error) || !Check || Check->PendingTransfer.IsValid())
			{ ListenSmokePhase = -1; UE_LOG(LogTemp, Error, TEXT("ListenUI FAIL: stale confirmation dispatched an offer.")); return; }
			UE_LOG(LogTemp, Display, TEXT("ListenUI stale confirmation rejected."));
			SessionPanel->SmokeClick(4);
			ListenSmokePhase = 1; return;
		}
		if (!SessionPanel) { return; }
		FGuid ProfileId; FString Error; UGeneratedDroidProfile* Profile = nullptr;
		if (!FGuid::Parse(SessionPanel->SmokeProfile(), ProfileId) || !FDroidGuestProfileStore::Load(ProfileId, Profile, Error) || !Profile) { return; }
		if (ListenSmokePhase == 1 && FParse::Param(FCommandLine::Get(), TEXT("SquadUIRejectSmoke")) && !Profile->PendingTransfer.IsValid())
		{ ListenSmokePhase = -1; UE_LOG(LogTemp, Display, TEXT("ListenUI PASS: host rejected offer and guest profile durably unlocked.")); return; }
		if (ListenSmokePhase == 1 && Droid && Droid->DroidId == Profile->Droid.DroidId && FParse::Param(FCommandLine::Get(), TEXT("SquadUIExitLockedSmoke")))
		{
			ListenSmokePhase = 3;
			SessionPanel->SmokeClick(14); SessionPanel->SmokeClick(14);
			UE_LOG(LogTemp, Display, TEXT("ListenExit requested explicit locked departure.")); return;
		}
		if (ListenSmokePhase == 1 && Droid && Droid->DroidId == Profile->Droid.DroidId)
		{
			ListenSmokePhase = 2; ServerClaimDroid(LocalWorldEpoch(), Droid->DroidId, 2);
			UE_LOG(LogTemp, Display, TEXT("ListenUI approved guest switched away before return.")); return;
		}
		if (ListenSmokePhase == 2 && !Profile->PendingTransfer.IsValid())
		{
			if (FParse::Param(FCommandLine::Get(), TEXT("SquadUIExportSmoke")))
			{
				const UDroidSessionRecovery* Recovery = GetWorld()->GetGameInstance()->GetSubsystem<UDroidSessionRecovery>();
				if (!Recovery || Profile->Droid.DroidId != Recovery->SmokeExportDroid ||
					Profile->Droid.Equipment[int32(E_EquipmentSlot::ES_Weapon)].Instance.Identity != Recovery->SmokeExportWeapon ||
					Profile->Droid.Equipment[int32(E_EquipmentSlot::ES_Accessory)].Instance.Identity != Recovery->SmokeExportChip)
				{ ListenSmokePhase = -1; UE_LOG(LogTemp, Error, TEXT("ListenUI FAIL: export round-trip changed droid or equipment identity.")); return; }
				UE_LOG(LogTemp, Display, TEXT("ListenUI export round-trip retained exact droid, weapon and chip identities."));
			}
			if (FParse::Param(FCommandLine::Get(), TEXT("SquadUIExitSmoke")))
			{
				ListenSmokePhase = 3;
				SessionPanel->SmokeClick(13); SessionPanel->SmokeClick(13);
				UE_LOG(LogTemp, Display, TEXT("ListenExit requested normal departure after profile return."));
			}
			else { ListenSmokePhase = -1; UE_LOG(LogTemp, Display, TEXT("ListenUI PASS: approved guest returned through host panel and local receipt persisted.")); }
		}
		return;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("SquadNetTransitionSmoke")))
	{
		AGeneratedCampaignPlayer* Droid = Cast<AGeneratedCampaignPlayer>(GetPawn());
		if (ListenMovementPhase == 10)
		{
			const AGeneratedCampaignWorldState* State = GetWorld()->GetGameState<AGeneratedCampaignWorldState>();
			UPrimitiveComponent* Base = Droid ? Droid->GetMovementBase() : nullptr;
			if (State && Base && Base->GetOwner() == State->WorldDescriptor.StructuralLevel && MovementBaseUtility::UseRelativeLocation(Base))
			{
				if (IConsoleVariable* CVar = IConsoleManager::Get().FindConsoleVariable(TEXT("p.NetShowCorrections"))) { CVar->Set(1, ECVF_SetByCode); }
				ListenMovementOrigin = Droid->GetActorLocation(); ListenMovementStarted = FPlatformTime::Seconds(); ListenMovementPhase = 1;
				Droid->Forward = 1;
				UE_LOG(LogTemp, Display, TEXT("ListenMovement client walking on shared base."));
			}
			else if (FPlatformTime::Seconds() - ListenMovementStarted > 5.0)
			{ ListenMovementPhase = -1; UE_LOG(LogTemp, Error, TEXT("ListenMovement FAIL: client did not settle on shared structure; base=%s owner=%s."), *GetNameSafe(Base), *GetNameSafe(Base ? Base->GetOwner() : nullptr)); }
		}
		else if (ListenMovementPhase == 1 && FPlatformTime::Seconds() - ListenMovementStarted > .75)
		{
			if (Droid) { Droid->Forward = 0; }
			ListenMovementPhase = 2; ListenMovementStarted = FPlatformTime::Seconds();
		}
		else if (ListenMovementPhase == 2 && FPlatformTime::Seconds() - ListenMovementStarted > 1.0)
		{
			const AGeneratedCampaignWorldState* State = GetWorld()->GetGameState<AGeneratedCampaignWorldState>();
			const double Distance = Droid ? FVector::Dist(Droid->GetActorLocation(), ListenMovementOrigin) : 0;
			if (!Droid || !State || !Droid->GetMovementBase() || Droid->GetMovementBase()->GetOwner() != State->WorldDescriptor.StructuralLevel || Distance < 30)
			{ ListenMovementPhase = -1; UE_LOG(LogTemp, Error, TEXT("ListenMovement FAIL: walking or shared base invalid, distance=%.2f."), Distance); }
			else
			{
				UE_LOG(LogTemp, Display, TEXT("ListenMovement PASS: client walked %.2f units on shared base."), Distance);
				ListenMovementPhase = 4;
			}
		}
		else if (ListenMovementPhase == 5 && FPlatformTime::Seconds() - ListenMovementStarted > .5)
		{
			if (Droid) { Droid->Forward = 0; }
			ListenMovementPhase = 6;
		}
		if (ListenSmokePhase == 1 && Droid && Droid->Health == 50 && Droid->Bag && Droid->Bag->Inventory.IsValidIndex(63) &&
			Droid->Bag->Inventory[63].ID == TEXT("GeneratedSupplies"))
		{
			ListenSmokePhase = 2;
			ServerDroidAction(LocalWorldEpoch(), Droid->DroidId, EDroidRemoteAction::Consume, 63, TEXT("WrongItem"), FGuid());
			UE_LOG(LogTemp, Display, TEXT("ListenTransition stale inventory request sent."));
		}
		else if (ListenSmokePhase == 2 && Droid && Droid->Health == 50 && Droid->Bag && Droid->Bag->Inventory.IsValidIndex(63) &&
			Droid->Bag->Inventory[63].ID == TEXT("GeneratedSupplies"))
		{
			ListenSmokePhase = 3;
			ServerDroidAction(LocalWorldEpoch(), Droid->DroidId, EDroidRemoteAction::Consume, 63, TEXT("GeneratedSupplies"), FGuid());
			UE_LOG(LogTemp, Display, TEXT("ListenTransition valid inventory request sent."));
		}
		else if (ListenSmokePhase == 3 && Droid && Droid->Health == 76)
		{
			ListenSmokePhase = 4;
			ServerDroidAction(LocalWorldEpoch(), Droid->DroidId, EDroidRemoteAction::Use, INDEX_NONE, NAME_None, FGuid());
			UE_LOG(LogTemp, Display, TEXT("ListenTransition use requested."));
		}
		else if (ListenSmokePhase == 4 && Droid && Droid->Health == 77)
		{
			ListenSmokePhase = 5;
			ServerDroidAction(LocalWorldEpoch(), Droid->DroidId, EDroidRemoteAction::Fire, INDEX_NONE, NAME_None, FGuid());
			UE_LOG(LogTemp, Display, TEXT("ListenTransition fire requested."));
		}
		return;
	}
	FString IdText;
	FGuid Id;
	if (!FParse::Value(FCommandLine::Get(), TEXT("SquadNetSmokeProfile="), IdText) || !FGuid::Parse(IdText, Id) || !Id.IsValid()) { return; }
	const bool Cancel = FParse::Param(FCommandLine::Get(), TEXT("SquadCancelSmoke"));
	const bool Create = FParse::Param(FCommandLine::Get(), TEXT("SquadNetSmokeCreate"));
	const bool Resume = FParse::Param(FCommandLine::Get(), TEXT("SquadNetSmokeResume"));
	const AGeneratedCampaignWorldState* State = GetWorld()->GetGameState<AGeneratedCampaignWorldState>();
	if (Create == Resume || LocalWorldEpoch() <= 0 || !State || !State->WorldDescriptor.CampaignId.IsValid()) { return; }
	AGeneratedCampaignPlayer* Droid = Cast<AGeneratedCampaignPlayer>(GetPawn());
	if (ListenSmokePhase == 0)
	{
		if (!Droid || !Droid->DroidId.IsValid()) { return; }
		FString Error; UGeneratedDroidProfile* Profile = nullptr;
		if (!FDroidGuestProfileStore::Load(Id, Profile, Error)) { UE_LOG(LogTemp, Error, TEXT("ListenSmoke client load: %s"), *Error); ListenSmokePhase = -1; return; }
		if (Create)
		{
			if (Profile) { UE_LOG(LogTemp, Error, TEXT("ListenSmoke refusing existing profile.")); ListenSmokePhase = -1; return; }
			Profile = NewObject<UGeneratedDroidProfile>(this);
			UItemCatalog* Catalog = UItemCatalog::CreateDefault(this);
			Profile->ProfileId = Id; Profile->ItemCatalogHash = Catalog->Fingerprint(); Profile->Droid.DroidId = FGuid::NewGuid();
			Profile->Droid.Energy = 0; Profile->Droid.Inventory.SetNum(64); Profile->Droid.Equipment.SetNum(int32(E_EquipmentSlot::ES_TotalCount));
			FDroidProgram Program; Program.Rules.SetNum(16);
			for (int32 Index = 0; Index < 64; ++Index)
			{
				F_InventoryItem& Item = Profile->Droid.Inventory[Index];
				if (!UItemisationLibrary::RollItem(Catalog, TEXT("Internal.0"), 9000000 + Index, 64, E_Quality::Q_Legendary, Item, Error) ||
					!UDroidInstructions::SetProgram(Item, Program, Error))
				{ UE_LOG(LogTemp, Error, TEXT("ListenSmoke item setup: %s"), *Error); ListenSmokePhase = -1; return; }
			}
			FBufferArchive Bytes; FObjectAndNameAsStringProxyArchive Archive(Bytes, false);
			FGeneratedDroidSave::StaticStruct()->SerializeItem(Archive, &Profile->Droid, nullptr);
			UE_LOG(LogTemp, Display, TEXT("ListenSmoke full-bag archive bytes=%lld (not RPC wire size)"), int64(Bytes.Num()));
			if (!Profile->Seal(Error) || !FDroidGuestProfileStore::Write(Profile, 0, FString(), Error))
			{ UE_LOG(LogTemp, Error, TEXT("ListenSmoke profile setup: %s"), *Error); ListenSmokePhase = -1; return; }
			if (Cancel) { UE_LOG(LogTemp, Display, TEXT("ListenCancel original droid fingerprint=%s"), *ListenDroidFingerprint(Profile)); }
		}
		else if (!Profile || !Profile->PendingTransfer.IsValid())
		{ UE_LOG(LogTemp, Error, TEXT("ListenSmoke resume requires the locked test profile.")); ListenSmokePhase = -1; return; }
		ListenSmokePhase = 1;
		GuestOffer(Id.ToString());
		UE_LOG(LogTemp, Display, TEXT("ListenSmoke offer requested profile=%s resume=%d"), *Id.ToString(), Resume);
		return;
	}
	if (Cancel && Resume && ListenSmokePhase == 1)
	{
		FString Error; UGeneratedDroidProfile* Profile = nullptr;
		if (FDroidGuestProfileStore::Load(Id, Profile, Error) && Profile && !Profile->PendingTransfer.IsValid())
		{
			bool Valid = Profile->Droid.Inventory.Num() == 64;
			for (const F_InventoryItem& Item : Profile->Droid.Inventory) { Valid &= Item.ID == TEXT("Internal.0") && Item.Instance.Program.Rules.Num() == 16; }
			ListenSmokePhase = -1;
			UE_LOG(LogTemp, Display, TEXT("ListenCancel recovered droid fingerprint=%s"), *ListenDroidFingerprint(Profile));
			if (Valid) { UE_LOG(LogTemp, Display, TEXT("ListenCancel PASS: durable cancellation unlocked stress profile after host restart.")); }
			else { UE_LOG(LogTemp, Error, TEXT("ListenCancel FAIL: cancellation changed profile contents.")); }
		}
		return;
	}
	if (!Cancel && Resume && ListenSmokePhase == 1 && Droid)
	{
		FString Error; UGeneratedDroidProfile* Profile = nullptr;
		if (FDroidGuestProfileStore::Load(Id, Profile, Error) && Profile && Droid->DroidId == Profile->Droid.DroidId)
		{
			ListenSmokePhase = 2;
			ServerClaimDroid(LocalWorldEpoch(), Droid->DroidId, 2);
			UE_LOG(LogTemp, Display, TEXT("ListenSmoke requested switch away for return."));
		}
	}
	if (Resume && ListenSmokePhase == 2)
	{
		FString Error; UGeneratedDroidProfile* Profile = nullptr;
		if (FDroidGuestProfileStore::Load(Id, Profile, Error) && Profile && !Profile->PendingTransfer.IsValid())
		{
			bool Valid = Profile->Droid.Inventory.Num() == 64;
			for (const F_InventoryItem& Item : Profile->Droid.Inventory)
			{ Valid &= Item.ID == TEXT("Internal.0") && Item.Instance.Program.Rules.Num() == 16; }
			ListenSmokePhase = -1;
			if (Valid) { UE_LOG(LogTemp, Display, TEXT("ListenSmoke PASS: returned profile retains 64 processors and 1024 rules.")); }
			else { UE_LOG(LogTemp, Error, TEXT("ListenSmoke FAIL: returned profile lost stress payload.")); }
		}
	}
}

void AGeneratedCampaignGameMode::TickListenSmoke()
{
	if (!AllowListenTest || GetNetMode() != NM_ListenServer || AwaitingNavigation || Squad.Num() != 4 || FPlatformTime::Seconds() < ListenSmokeNext) { return; }
	ListenSmokeNext = FPlatformTime::Seconds() + 1.0;
	if (FParse::Param(FCommandLine::Get(), TEXT("SquadUISmoke")))
	{
		AGeneratedCampaignController* Host = PlayerController();
		for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
		{
			AGeneratedCampaignController* Guest = Cast<AGeneratedCampaignController>(It->Get());
			if (!Host || !Guest || Guest == Host || !Guest->PlayerState) { continue; }
			if (ListenSmokePhase == 0 && Guest->GuestOfferProfile)
			{
				Host->ToggleSessionPanel();
				if (!Host->SessionPanel || !Host->SessionPanel->IsInViewport()) { ListenSmokePhase = -1; UE_LOG(LogTemp, Error, TEXT("ListenUI FAIL: host panel unavailable.")); return; }
				Host->SessionPanel->SmokeSet(FString(), FString::FromInt(Guest->PlayerState->GetPlayerId()), 4);
				if (FParse::Param(FCommandLine::Get(), TEXT("SquadUIExitSmoke")))
				{
					FString Error;
					if (PrepareSessionLeave(Guest, -1, CampaignId, Guest->GuestOfferProfile->ProfileId, Guest->GuestOfferProfile->PendingTransfer, true, Error) ||
						PrepareSessionLeave(Guest, Guest->GuestOfferEpoch, CampaignId, Guest->GuestOfferProfile->ProfileId, Guest->GuestOfferProfile->PendingTransfer, false, Error))
					{ ListenSmokePhase = -1; UE_LOG(LogTemp, Error, TEXT("ListenExit FAIL: stale or unlocked leave accepted.")); return; }
					const FString OriginalChecksum = SaveChecksum; SaveChecksum = TEXT("invalid-test-generation");
					const bool LeaveOnConflict = PrepareSessionLeave(Guest, Guest->GuestOfferEpoch, CampaignId, Guest->GuestOfferProfile->ProfileId, Guest->GuestOfferProfile->PendingTransfer, true, Error);
					SaveChecksum = OriginalChecksum;
					if (LeaveOnConflict || !Error.Contains(TEXT("Checkpoint changed"))) { ListenSmokePhase = -1; UE_LOG(LogTemp, Error, TEXT("ListenExit FAIL: leave checkpoint conflict not reported: %s"), *Error); return; }
					UE_LOG(LogTemp, Display, TEXT("ListenExit PASS: leave checkpoint conflict rejected."));
					Host->SessionPanel->SmokeClick(15); Host->SessionPanel->SmokeClick(15);
					if (IsSessionEnding()) { ListenSmokePhase = -1; UE_LOG(LogTemp, Error, TEXT("ListenExit FAIL: host ended with an outstanding offer.")); return; }
					UE_LOG(LogTemp, Display, TEXT("ListenExit PASS: stale/unlocked requests and host end with pending offer rejected."));
				}
				Host->SessionPanel->SmokeClick(6);
				const bool RejectOffer = FParse::Param(FCommandLine::Get(), TEXT("SquadUIRejectSmoke"));
				Host->SessionPanel->SmokeClick(RejectOffer ? 8 : 7); Host->SessionPanel->SmokeClick(RejectOffer ? 8 : 7);
				ListenSmokePhase = 1; UE_LOG(LogTemp, Display, TEXT("ListenUI host submitted %s through panel."), RejectOffer ? TEXT("rejection") : TEXT("approval")); return;
			}
			if (ListenSmokePhase == 1 && Guest->AcceptedGuestTransfer.IsValid())
			{
				if (FParse::Param(FCommandLine::Get(), TEXT("SquadUIExitLockedSmoke"))) { continue; }
				const FDroidGuestTransfer* Reservation = GuestTransfers.FindByPredicate([&](const FDroidGuestTransfer& Transfer) { return Transfer.TransferId == Guest->AcceptedGuestTransfer; });
				if (Reservation && Guest->GetPawn() && Guest->GetPawn() != Squad[Reservation->Slot])
				{
					Host->SessionPanel->SmokeClick(9); Host->SessionPanel->SmokeClick(9); ListenSmokePhase = 2;
					UE_LOG(LogTemp, Display, TEXT("ListenUI host submitted return through panel.")); return;
				}
			}
		}
		if (FParse::Param(FCommandLine::Get(), TEXT("SquadUIExitSmoke")) && Host && (ListenSmokePhase == 2 || (ListenSmokePhase == 1 && FParse::Param(FCommandLine::Get(), TEXT("SquadUIExitLockedSmoke")))))
		{
			bool AnyGuest = false;
			for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It) { if (It->Get() && It->Get() != Host) { AnyGuest = true; break; } }
			if (!AnyGuest)
			{
				if (!FParse::Param(FCommandLine::Get(), TEXT("SquadUIExitLockedSmoke")))
				{
					FString Error; const FString OriginalChecksum = SaveChecksum; SaveChecksum = TEXT("invalid-test-generation");
					const bool EndOnConflict = PrepareSessionEnd(Host, Error); SaveChecksum = OriginalChecksum;
					if (EndOnConflict || !Error.Contains(TEXT("Checkpoint changed")) || IsSessionEnding() || UGameplayStatics::IsGamePaused(GetWorld()))
					{ ListenSmokePhase = -1; UE_LOG(LogTemp, Error, TEXT("ListenExit FAIL: host checkpoint conflict not safely recovered: %s"), *Error); return; }
					UE_LOG(LogTemp, Display, TEXT("ListenExit PASS: host checkpoint conflict reported and game unpaused."));
				}
				Host->SessionPanel->SmokeClick(15); Host->SessionPanel->SmokeClick(15);
				if (FParse::Param(FCommandLine::Get(), TEXT("SquadUIExitLockedSmoke")))
				{
					ListenSmokePhase = -1;
					UE_LOG(LogTemp, Display, TEXT("ListenExit %s: disconnected locked reservation blocks host end."), !IsSessionEnding() && !GuestTransfers.IsEmpty() ? TEXT("PASS") : TEXT("FAIL"));
				}
				else
				{
					ListenSmokePhase = -1;
					UE_LOG(LogTemp, Display, TEXT("ListenExit %s: host end initiated after guest left."), IsSessionEnding() ? TEXT("PASS") : TEXT("FAIL"));
				}
			}
		}
		return;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("SquadNetLiftSmoke")))
	{
		TArray<AGeneratedCampaignController*> Guests;
		for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
		{
			AGeneratedCampaignController* PC = Cast<AGeneratedCampaignController>(It->Get());
			if (PC && !PC->IsLocalController() && PC->IsWorldReady() && PC->GetPawn()) { Guests.Add(PC); }
		}
		if (ListenSmokePhase == 0 && Guests.Num() == 2 && Builder && Builder->CurrentLevel)
		{
			for (ALevelMechanism* Mechanism : Builder->CurrentLevel->Mechanisms) { if (Mechanism && Mechanism->bLift) { ListenSmokeLift = Mechanism; break; } }
			if (!ListenSmokeLift.IsValid()) { ListenSmokePhase = -1; UE_LOG(LogTemp, Error, TEXT("ListenLift FAIL: no generated lift.")); return; }
			ALevelMechanism* Lift = ListenSmokeLift.Get(); Lift->Restore(0, 0, false);
			for (AActor* Actor : Builder->CurrentLevel->GameplayActors) { if (AGeneratedLevelEnemy* Enemy = Cast<AGeneratedLevelEnemy>(Actor)) { Enemy->SetActorTickEnabled(false); } }
			for (int32 Index = 0; Index < Guests.Num(); ++Index)
			{
				AGeneratedCampaignPlayer* Droid = CastChecked<AGeneratedCampaignPlayer>(Guests[Index]->GetPawn());
				Droid->ResetMovement(); Droid->SetBase(nullptr);
				Droid->SetActorLocation(Lift->Bottom + FVector(Index ? 80 : -80, 0, 100), false, nullptr, ETeleportType::TeleportPhysics);
			}
			ListenSmokePhase = 1; ListenSmokeNext = FPlatformTime::Seconds() + 5.0;
			UE_LOG(LogTemp, Display, TEXT("ListenLift placed two remote riders on generated lift id=%d"), Lift->StableId);
		}
		else if (ListenSmokePhase == 1 && Guests.Num() == 2 && ListenSmokeLift.IsValid())
		{
			ALevelMechanism* Lift = ListenSmokeLift.Get();
			for (AGeneratedCampaignController* Guest : Guests)
			{
				AGeneratedCampaignPlayer* Droid = CastChecked<AGeneratedCampaignPlayer>(Guest->GetPawn());
				if (Droid->GetMovementBase() != Lift->Mesh) { ListenSmokePhase = -1; UE_LOG(LogTemp, Error, TEXT("ListenLift FAIL: server rider did not board.")); return; }
				ListenMovementOrigins.Add(Guest, Droid->GetActorLocation() - Lift->GetActorLocation());
				Guest->ClientCampaignStatus(TEXT("ListenLift start"));
			}
			ListenSmokePhase = 2; ListenSmokeNext = FPlatformTime::Seconds() + 3.0;
		}
		else if (ListenSmokePhase == 2 && ListenSmokeLift.IsValid())
		{
			FString Error;
			if (!ListenSmokeLift->Use(127, true, Error)) { ListenSmokePhase = -1; UE_LOG(LogTemp, Error, TEXT("ListenLift FAIL: %s"), *Error); return; }
			ListenSmokePhase = 3; ListenSmokeNext = FPlatformTime::Seconds() + 10.0;
		}
		else if (ListenSmokePhase == 3 && Guests.Num() == 2 && ListenSmokeLift.IsValid())
		{
			ALevelMechanism* Lift = ListenSmokeLift.Get();
			if (!FMath::IsNearlyEqual(Lift->Travel, 1.f, .01f)) { ListenSmokePhase = -1; UE_LOG(LogTemp, Error, TEXT("ListenLift FAIL: platform did not arrive travel=%.3f blocked=%d"), Lift->Travel, Lift->bBlocked); return; }
			for (AGeneratedCampaignController* Guest : Guests)
			{
				AGeneratedCampaignPlayer* Droid = CastChecked<AGeneratedCampaignPlayer>(Guest->GetPawn());
				const FVector* Start = ListenMovementOrigins.Find(Guest);
				const float Drift = Start ? FVector::Dist(Droid->GetActorLocation() - Lift->GetActorLocation(), *Start) : -1;
				if (!Start || Droid->GetMovementBase() != Lift->Mesh || Drift > 35) { ListenSmokePhase = -1; UE_LOG(LogTemp, Error, TEXT("ListenLift FAIL: server rider lost base drift=%.2f"), Drift); return; }
				Guest->ClientCampaignStatus(TEXT("ListenLift verify"));
			}
			ListenSmokePhase = 4; UE_LOG(LogTemp, Display, TEXT("ListenLift PASS: two remote riders arrived on authority platform."));
		}
		return;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("SquadNetTransitionSmoke")))
	{
		TArray<AGeneratedCampaignController*> Guests;
		for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
		{
			AGeneratedCampaignController* PC = Cast<AGeneratedCampaignController>(It->Get());
			if (PC && !PC->IsLocalController() && PC->IsWorldReady() && PC->GetPawn()) { Guests.Add(PC); }
		}
		if (ListenSmokePhase == 0 && Guests.Num() == 1 && Builder && Builder->CurrentLevel)
		{
			Builder->CurrentLevel->ProgressFlags |= 8;
			ListenSmokePhase = 1;
			const bool Success = AdvanceBase();
			UE_LOG(LogTemp, Display, TEXT("ListenTransition advance=%d error=%s"), Success, *LastError);
			if (!Success) { ListenSmokePhase = -1; }
		}
		else if (ListenSmokePhase == 1 && Guests.Num() == 2)
		{
			const AGeneratedCampaignWorldState* State = GetWorld()->GetGameState<AGeneratedCampaignWorldState>();
			bool SharedBase = State && IsValid(State->WorldDescriptor.StructuralLevel);
			for (AGeneratedCampaignController* Guest : Guests)
			{
				const AGeneratedCampaignPlayer* Droid = Cast<AGeneratedCampaignPlayer>(Guest->GetPawn());
				SharedBase &= State && Droid && Droid->GetMovementBase() && Droid->GetMovementBase()->GetOwner() == State->WorldDescriptor.StructuralLevel;
			}
			if (!SharedBase) { ListenSmokePhase = -1; UE_LOG(LogTemp, Error, TEXT("ListenMovement FAIL: authority floor base mismatch.")); return; }
			ListenSmokePhase = 7; ListenSmokeNext = FPlatformTime::Seconds() + 10.0;
			for (AGeneratedCampaignController* Guest : Guests)
			{
				ListenMovementOrigins.Add(Guest, Guest->GetPawn()->GetActorLocation());
				Guest->ClientCampaignStatus(TEXT("ListenTransition movement check"));
			}
			UE_LOG(LogTemp, Display, TEXT("ListenMovement authority confirms shared structure for both clients."));
		}
		else if (ListenSmokePhase == 7 && Guests.Num() == 2)
		{
			for (AGeneratedCampaignController* Guest : Guests)
			{
				AGeneratedCampaignPlayer* Droid = CastChecked<AGeneratedCampaignPlayer>(Guest->GetPawn());
				const FVector* Start = ListenMovementOrigins.Find(Guest);
				if (!Start || FVector::Dist(Droid->GetActorLocation(), *Start) < 30)
				{ ListenSmokePhase = -1; UE_LOG(LogTemp, Error, TEXT("ListenMovement FAIL: authority did not observe client walking.")); return; }
			}
			for (AGeneratedCampaignController* Guest : Guests)
			{
				AGeneratedCampaignPlayer* Droid = CastChecked<AGeneratedCampaignPlayer>(Guest->GetPawn());
				Droid->GetCharacterMovement()->GetPredictionData_Server_Character()->bForceClientUpdate = true;
				Droid->GetCharacterMovement()->ForceClientAdjustment();
				Guest->ClientCampaignStatus(TEXT("ListenTransition correction check"));
			}
			UE_LOG(LogTemp, Display, TEXT("ListenMovement PASS: authority observed walking from both clients."));
			ListenSmokePhase = 8; ListenSmokeNext = FPlatformTime::Seconds() + 2.0;
			UE_LOG(LogTemp, Display, TEXT("ListenMovement requested authoritative relative-base correction for both clients."));
		}
		else if (ListenSmokePhase == 8 && Guests.Num() == 2)
		{
			ListenSmokePhase = 6;
			for (AGeneratedCampaignController* Guest : Guests) { Guest->ClientCampaignStatus(TEXT("ListenTransition race start")); }
			UE_LOG(LogTemp, Display, TEXT("ListenTransition synchronized claim signal sent."));
		}
		else if (ListenSmokePhase == 6 && Guests.Num() == 2)
		{
			int32 Owners = 0;
			for (AGeneratedCampaignController* Guest : Guests) { Owners += Guest->GetPawn() == Squad[3] ? 1 : 0; }
			if (Owners == 1)
			{
				ListenSmokePhase = 2;
				for (AGeneratedCampaignController* Guest : Guests)
				{
					AGeneratedCampaignPlayer* Droid = CastChecked<AGeneratedCampaignPlayer>(Guest->GetPawn());
					Droid->Health = 50;
					Droid->Bag->Inventory[63] = GetDefault<AGeneratedLevelLoot>()->InventoryItem;
					Droid->ForceNetUpdate();
				}
				UE_LOG(LogTemp, Display, TEXT("ListenTransition exclusive claim established epoch=2 latejoin=%d exclusive_claims=%d"), Guests.Num(), Owners);
			}
		}
		else if (ListenSmokePhase == 2 && Guests.Num() == 2)
		{
			bool Consumed = true;
			for (AGeneratedCampaignController* Guest : Guests)
			{
				const AGeneratedCampaignPlayer* Droid = CastChecked<AGeneratedCampaignPlayer>(Guest->GetPawn());
				Consumed &= Droid->Health == 75 && Droid->Bag->Inventory[63].ID.IsNone();
			}
			if (Consumed)
			{
				ListenSmokePhase = 3;
				ListenSmokeGuest = Guests[0];
				AGeneratedCampaignPlayer* Droid = CastChecked<AGeneratedCampaignPlayer>(Guests[0]->GetPawn());
				FActorSpawnParameters Params; Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
				ListenSmokeLoot = GetWorld()->SpawnActor<AGeneratedLevelLoot>(Droid->Camera->GetComponentLocation() + Droid->Camera->GetForwardVector() * 320, FRotator::ZeroRotator, Params);
				if (!ListenSmokeLoot.IsValid()) { ListenSmokePhase = -1; UE_LOG(LogTemp, Error, TEXT("ListenTransition cannot spawn use fixture.")); return; }
				Droid->Health = 76; Droid->ForceNetUpdate();
				UE_LOG(LogTemp, Display, TEXT("ListenTransition PASS: both clients consumed exactly one authoritative supply."));
			}
		}
		else if (ListenSmokePhase == 3 && ListenSmokeLoot.IsValid() && ListenSmokeLoot->Consumed && ListenSmokeGuest.IsValid())
		{
			AGeneratedCampaignPlayer* Droid = Cast<AGeneratedCampaignPlayer>(ListenSmokeGuest->GetPawn());
			if (!Droid) { ListenSmokePhase = -1; return; }
			FString Error; F_InventoryItem Weapon;
			if (!UItemisationLibrary::RollItem(ItemCatalog, TEXT("Weapon.Pistol"), 1199844, 6, E_Quality::Q_Common, Weapon, Error))
			{ ListenSmokePhase = -1; UE_LOG(LogTemp, Error, TEXT("ListenTransition weapon setup failed: %s"), *Error); return; }
			Droid->Items->Equipment[int32(E_EquipmentSlot::ES_Weapon)] = Weapon;
			Droid->Items->AttackWait = Droid->Items->ReloadWait = 0;
			FActorSpawnParameters Params; Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			ListenSmokeEnemy = GetWorld()->SpawnActor<AGeneratedLevelEnemy>(Droid->Camera->GetComponentLocation() + Droid->Camera->GetForwardVector() * 450, FRotator::ZeroRotator, Params);
			if (!ListenSmokeEnemy.IsValid()) { ListenSmokePhase = -1; UE_LOG(LogTemp, Error, TEXT("ListenTransition cannot spawn combat fixture.")); return; }
			ListenSmokeEnemy->SetActorTickEnabled(false); ListenSmokeEnemy->Health = 100;
			ListenSmokeEnemy->GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
			ListenSmokePhase = 4; Droid->Health = 77; Droid->ForceNetUpdate();
			UE_LOG(LogTemp, Display, TEXT("ListenTransition PASS: authoritative use collected fixture."));
		}
		else if (ListenSmokePhase == 4 && ListenSmokeEnemy.IsValid() && ListenSmokeEnemy->Health < 100)
		{
			ListenSmokePhase = 5;
			UE_LOG(LogTemp, Display, TEXT("ListenTransition PASS: authoritative fire damaged fixture health=%.2f."), ListenSmokeEnemy->Health);
		}
		return;
	}
	FString IdText; FGuid Id;
	if (!FParse::Value(FCommandLine::Get(), TEXT("SquadNetSmokeHost="), IdText) || !FGuid::Parse(IdText, Id) || !Id.IsValid()) { return; }
	AGeneratedCampaignController* Host = PlayerController();
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		AGeneratedCampaignController* Guest = Cast<AGeneratedCampaignController>(It->Get());
		if (!Guest || Guest == Host) { continue; }
		FString Error;
		if (Guest->GuestOfferProfile && Guest->GuestOfferProfile->ProfileId == Id)
		{
			if (FParse::Param(FCommandLine::Get(), TEXT("SquadCancelSmoke")))
			{
				if (ListenSmokePhase != 0) { continue; }
				const bool CommitOnly = FParse::Param(FCommandLine::Get(), TEXT("SquadCancelCommitOnly"));
				FDroidCancellationReceipt Receipt;
				const bool Success = CommitOnly ? CancelGuestTransfer(Host, *Guest->GuestOfferProfile, Receipt, Error) : CancelGuestOffer(Host, Guest, Error);
				ListenSmokePhase = Success ? 1 : -1;
				UE_LOG(LogTemp, Display, TEXT("ListenCancel %s success=%d campaign=%s error=%s"), CommitOnly ? TEXT("commit-without-delivery") : TEXT("replay-delivery"), Success, *CampaignId.ToString(), *Error);
				continue;
			}
			const bool Success = ApproveGuestOffer(Host, Guest, 3, Error);
			UE_LOG(LogTemp, Display, TEXT("ListenSmoke approve success=%d error=%s"), Success, *Error);
		}
		if (Guest->AcceptedGuestProfile == Id && Guest->AcceptedGuestTransfer.IsValid())
		{
			const FDroidGuestTransfer* Reservation = GuestTransfers.FindByPredicate([&](const FDroidGuestTransfer& Transfer) { return Transfer.TransferId == Guest->AcceptedGuestTransfer; });
			if (Reservation && Guest->GetPawn() && Guest->GetPawn() != Squad[Reservation->Slot])
			{
				const bool Success = DeliverGuestReturn(Host, Guest, Error);
				UE_LOG(LogTemp, Display, TEXT("ListenSmoke return success=%d error=%s"), Success, *Error);
			}
		}
	}
}
#endif
