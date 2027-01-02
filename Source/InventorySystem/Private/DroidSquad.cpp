#include "DroidSquad.h"
#include "GeneratedCampaign.h"
#include "DroidGuestProfile.h"
#include "DroidSessionRecovery.h"
#include "Engine/GameInstance.h"
#include "GeneratedLevel.h"
#include "DroidInstructions.h"
#include "DroidChipWidget.h"
#include "BaseInventoryComponent.h"
#include "LevelBuilder.h"
#include "LevelNavigation.h"
#include "AIController.h"
#include "Navigation/PathFollowingComponent.h"
#include "NavigationData.h"
#include "NavLinkCustomComponent.h"
#include "Net/UnrealNetwork.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace
{
	bool HasPendingLiftPath(const AAIController* Controller, const ALevelLiftLink* Link, FVector* Entry = nullptr)
	{
		const UPathFollowingComponent* Path = Controller ? Controller->GetPathFollowingComponent() : nullptr;
		if (!Path || Path->GetStatus() != EPathFollowingStatus::Moving || !Link || !Link->GetSmartLinkComp()) { return false; }
		const FNavPathSharedPtr Route = Path->GetPath();
		if (!Route.IsValid() || !Route->IsValid()) { return false; }
		const TArray<FNavPathPoint>& Points = Route->GetPathPoints();
		for (int32 Index = int32(Path->GetCurrentPathIndex()); Points.IsValidIndex(Index); ++Index)
		{
			if (Points[Index].CustomNavLinkId == Link->GetSmartLinkComp()->GetId())
			{
				if (Entry) { *Entry = Points[Index].Location; }
				return true;
			}
		}
		return false;
	}
}

bool FGeneratedWorldDescriptor::Validate(const ULevelModuleCatalog& Catalog, const FString& ExpectedItems, FLevelLayout& Layout, FString& Error) const
{
	if (Protocol != 3 || Epoch <= 0 || LayoutHash.Len() != 40 || ItemCatalogHash.Len() != 40 ||
		ExpectedItems.Len() != 40 || ItemCatalogHash != ExpectedItems)
	{ Error = TEXT("Unsupported world protocol, epoch or item catalog."); return false; }
	FLevelLayout Candidate;
	if (!FLevelArchitect::Generate(Recipe, Catalog, Candidate, Error)) { return false; }
	if (Candidate.Hash != LayoutHash) { Error = TEXT("Authoritative world layout hash does not match local reconstruction."); return false; }
	Layout = MoveTemp(Candidate);
	Error.Empty(); return true;
}

AGeneratedCampaignWorldState::AGeneratedCampaignWorldState()
{
	PrimaryActorTick.bCanEverTick = true;
}

void AGeneratedCampaignWorldState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AGeneratedCampaignWorldState, WorldDescriptor);
	DOREPLIFETIME(AGeneratedCampaignWorldState, Roster);
}

bool AGeneratedCampaignWorldState::PublishWorld(AGeneratedLevel* Level, const FString& ItemCatalogHash, FString& Error)
{
	if (!HasAuthority() || !IsValid(Level) || !Level->bReady || !Level->GetIsReplicated() || !Level->bAlwaysRelevant ||
		WorldDescriptor.Epoch < 0 || WorldDescriptor.Epoch == MAX_int32 || Level->Layout.Hash.Len() != 40 || ItemCatalogHash.Len() != 40)
	{ Error = TEXT("Cannot publish invalid structural level, world identity or overflow world epoch."); return false; }
	if (!FLevelArchitect::Validate(Level->Layout, Error)) { return false; }
	FGeneratedWorldDescriptor Next;
	Next.Epoch = WorldDescriptor.Epoch + 1; Next.Recipe = Level->Layout.Recipe;
	Next.LayoutHash = Level->Layout.Hash; Next.ItemCatalogHash = ItemCatalogHash; Next.StructuralLevel = Level;
	WorldDescriptor = MoveTemp(Next);
	Level->ForceNetUpdate(); ForceNetUpdate(); Error.Empty();
	UE_LOG(LogTemp, Display, TEXT("CampaignWorld published epoch=%d hash=%s"), WorldDescriptor.Epoch, *WorldDescriptor.LayoutHash);
	return true;
}

void AGeneratedCampaignWorldState::OnRep_WorldDescriptor()
{
	// Construction runs on the next tick, when the world and local controller are available.
}

int32 AGeneratedCampaignWorldState::GetLocalReadyEpoch() const
{
	return LocalReadyEpoch == WorldDescriptor.Epoch && IsValid(WorldDescriptor.StructuralLevel) && WorldDescriptor.StructuralLevel->bReady ? LocalReadyEpoch : 0;
}

void AGeneratedCampaignWorldState::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (GetNetMode() != NM_Client || WorldDescriptor.Epoch <= 0) { return; }
	if (WorldDescriptor.Epoch > LastAttemptedEpoch)
	{
		if (!IsValid(WorldDescriptor.StructuralLevel)) { LocalReadyEpoch = 0; return; }
		LastAttemptedEpoch = WorldDescriptor.Epoch;
		LocalReadyEpoch = 0;
		FString Error;
		UStaticMesh* Floor = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/StarterBundle/ModularScifiHallways/Meshes/SM_Hall_Floor_Main.SM_Hall_Floor_Main"));
		ULevelModuleCatalog* LocalCatalog = Floor ? ULevelModuleCatalog::CreateSciFi(this, Floor) : nullptr;
		UItemCatalog* LocalItems = UItemCatalog::CreateDefault(this);
		FLevelLayout Layout;
		if (!LocalCatalog || !LocalItems || !WorldDescriptor.Validate(*LocalCatalog, LocalItems->Fingerprint(), Layout, Error))
		{
			if (Error.IsEmpty()) { Error = TEXT("Required local catalog assets are unavailable."); }
			UE_LOG(LogTemp, Error, TEXT("CampaignWorld rejected epoch=%d: %s"), WorldDescriptor.Epoch, *Error);
			return;
		}
		AGeneratedLevel* Level = WorldDescriptor.StructuralLevel;
		if (!Level->Build(Layout, *LocalCatalog, Error, true))
		{ UE_LOG(LogTemp, Error, TEXT("CampaignWorld geometry build failed: %s"), *Error); return; }
		LocalReadyEpoch = WorldDescriptor.Epoch;
		UE_LOG(LogTemp, Display, TEXT("CampaignWorld built epoch=%d hash=%s"), LocalReadyEpoch, *WorldDescriptor.LayoutHash);
	}
	if (GetLocalReadyEpoch() != 0 && AcknowledgedEpoch != LocalReadyEpoch)
	{
		if (AGeneratedCampaignController* PC = Cast<AGeneratedCampaignController>(GetWorld()->GetFirstPlayerController()))
		{
			PC->ServerAcknowledgeWorld(LocalReadyEpoch, WorldDescriptor.LayoutHash);
			AcknowledgedEpoch = LocalReadyEpoch;
		}
	}
}

bool AGeneratedCampaignController::IsWorldReady() const
{
	const AGeneratedCampaignWorldState* State = GetWorld() ? GetWorld()->GetGameState<AGeneratedCampaignWorldState>() : nullptr;
	return HasAuthority() && State && State->WorldDescriptor.Epoch > 0 &&
		(IsLocalController() || ReadyWorldEpoch == State->WorldDescriptor.Epoch);
}

bool AGeneratedCampaignController::IsWorldReadyFor(int32 Epoch) const
{
	const AGeneratedCampaignWorldState* State = GetWorld() ? GetWorld()->GetGameState<AGeneratedCampaignWorldState>() : nullptr;
	return IsWorldReady() && State && Epoch > 0 && State->WorldDescriptor.Epoch == Epoch;
}

bool AGeneratedCampaignController::ControlsDroid(const FGuid& DroidId) const
{
	const AGeneratedCampaignPlayer* Droid = Cast<AGeneratedCampaignPlayer>(GetPawn());
	return DroidId.IsValid() && Droid && Droid->DroidId == DroidId && Droid->GetController() == this;
}

int32 AGeneratedCampaignController::LocalWorldEpoch() const
{
	const AGeneratedCampaignWorldState* State = GetWorld() ? GetWorld()->GetGameState<AGeneratedCampaignWorldState>() : nullptr;
	return State ? (HasAuthority() ? State->WorldDescriptor.Epoch : State->GetLocalReadyEpoch()) : 0;
}

void AGeneratedCampaignController::GuestOffer(const FString& ProfileGuid)
{
	FGuid ProfileId;
	AGeneratedCampaignPlayer* Droid = Cast<AGeneratedCampaignPlayer>(GetPawn());
	if (!IsLocalController() || HasAuthority() || LocalWorldEpoch() <= 0 || (Droid && (Droid->Health <= 0 || !Droid->DroidId.IsValid())) ||
		ProfileGuid.Len() > 40 || !FGuid::Parse(ProfileGuid, ProfileId) || !ProfileId.IsValid() || LocalOfferedTransfer.IsValid())
	{ Message(TEXT("Guest offer requires a ready remote controller and no other outstanding offer.")); return; }
	FString Error; UGeneratedDroidProfile* Profile = nullptr;
	if (!FDroidGuestProfileStore::Load(ProfileId, Profile, Error) || !Profile)
	{ Message(Error.IsEmpty() ? TEXT("Guest profile does not exist.") : Error); return; }
	if (Profile->Version >= 4) { Message(TEXT("Local squad export is staged or retired and cannot be offered.")); return; }
	const bool NewDispatch = !Profile->PendingTransfer.IsValid() || (Profile->Version == 2 && !Profile->DispatchPrepared);
	const AGeneratedCampaignWorldState* State = GetWorld()->GetGameState<AGeneratedCampaignWorldState>();
	const FGuid CurrentCampaign = State ? State->WorldDescriptor.CampaignId : FGuid();
	if (!CurrentCampaign.IsValid() || (Profile->Version == 3 && Profile->PendingTransfer.IsValid() && Profile->BoundCampaignId != CurrentCampaign))
	{ Message(TEXT("Campaign identity is unavailable or does not match the locked profile.")); return; }
	if (NewDispatch && !Droid) { Message(TEXT("An initial import requires a controlled droid.")); return; }
	FGuid TransferId = Profile->PendingTransfer;
	if (!TransferId.IsValid())
	{
		const int32 Sequence = Profile->Sequence; const FString Checksum = Profile->Checksum;
		TransferId = FGuid::NewGuid();
		if (!Profile->LockForTransfer(TransferId, Error) || !FDroidGuestProfileStore::Write(Profile, Sequence, Checksum, Error))
		{ Message(Error); return; }
	}
	if (NewDispatch)
	{
		const int32 Sequence = Profile->Sequence; const FString Checksum = Profile->Checksum;
		if (!Profile->PrepareBoundDispatch(CurrentCampaign, Error) || !FDroidGuestProfileStore::Write(Profile, Sequence, Checksum, Error))
		{ Message(Error); return; }
	}
	const bool ResumeOnly = !NewDispatch;
	LocalOfferedProfile = ProfileId; LocalOfferedTransfer = TransferId;
	ServerOfferGuest(LocalWorldEpoch(), Droid ? Droid->DroidId : FGuid(), ProfileId, TransferId, ResumeOnly, Profile->BoundCampaignId, Profile->ItemCatalogHash, Profile->Droid);
	Message(ResumeOnly ? TEXT("Locked profile offered for host-approved recovery only.") : TEXT("Guest profile locked and offered; it remains locked if the outcome is uncertain."));
}

void AGeneratedCampaignController::GuestCancelUnsent(const FString& ProfileGuid)
{
	FGuid ProfileId;
	if (!IsLocalController() || ProfileGuid.Len() > 40 || !FGuid::Parse(ProfileGuid, ProfileId) || !ProfileId.IsValid() || LocalOfferedTransfer.IsValid())
	{ Message(TEXT("Cannot cancel while an offer is outstanding or the profile identity is invalid.")); return; }
	FString Error; UGeneratedDroidProfile* Profile = nullptr;
	if (!FDroidGuestProfileStore::Load(ProfileId, Profile, Error) || !Profile)
	{ Message(Error.IsEmpty() ? TEXT("Guest profile does not exist.") : Error); return; }
	const int32 Sequence = Profile->Sequence; const FString Checksum = Profile->Checksum;
	if (!Profile->CancelRejectedTransfer(Profile->PendingTransfer, Error) || !FDroidGuestProfileStore::Write(Profile, Sequence, Checksum, Error))
	{ Message(Error); return; }
	Message(TEXT("Unsent transfer cancelled and local profile saved."));
}

void AGeneratedCampaignController::ServerOfferGuest_Implementation(int32 Epoch, FGuid ControlledDroidId, FGuid ProfileId, FGuid TransferId, bool ResumeOnly, FGuid BoundCampaignId, const FString& CatalogHash, const FGeneratedDroidSave& Droid)
{
	AGeneratedCampaignGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<AGeneratedCampaignGameMode>() : nullptr;
	const AGeneratedCampaignPlayer* Current = Cast<AGeneratedCampaignPlayer>(GetPawn());
	const bool ValidPossession = Current && Current->Health > 0 && ControlsDroid(ControlledDroidId) && Mode && Mode->Squad.Contains(Current);
	const bool WaitingReconnect = ResumeOnly && !GetPawn() && !ControlledDroidId.IsValid();
	if (!Mode || LeaveApproved || Mode->IsSessionEnding() || !IsWorldReadyFor(Epoch) || Mode->IsLoading() || (!ValidPossession && !WaitingReconnect) || !ProfileId.IsValid() || !TransferId.IsValid() ||
		CatalogHash.Len() != 40 || Droid.Inventory.Num() != UItemisationLibrary::BagCapacity(Droid.Equipment) || Droid.Equipment.Num() != int32(E_EquipmentSlot::ES_TotalCount) ||
		GuestOfferProfile || AcceptedGuestTransfer.IsValid())
	{ ClientCampaignStatus(TEXT("Guest offer rejected; profile remains locked.")); return; }
	if (!Mode->CampaignId.IsValid() || (BoundCampaignId.IsValid() && BoundCampaignId != Mode->CampaignId) || (!BoundCampaignId.IsValid() && !ResumeOnly))
	{ ClientCampaignStatus(TEXT("Offer is not bound to this committed campaign.")); return; }
	if (ResumeOnly && !BoundCampaignId.IsValid() && !Mode->GuestTransfers.ContainsByPredicate([&](const FDroidGuestTransfer& Entry) { return Entry.TransferId == TransferId && Entry.ProfileId == ProfileId && Entry.GuestDroidId == Droid.DroidId; }) &&
		!Mode->GuestReceipts.ContainsByPredicate([&](const FDroidReturnReceipt& Entry) { return Entry.TransferId == TransferId && Entry.ProfileId == ProfileId && Entry.Returned.DroidId == Droid.DroidId; }))
	{ ClientCampaignStatus(TEXT("Unbound legacy lock requires a matching reservation or receipt.")); return; }
	UGeneratedDroidProfile* Candidate = NewObject<UGeneratedDroidProfile>(this);
	Candidate->Version = BoundCampaignId.IsValid() ? 3 : 2; Candidate->BoundCampaignId = BoundCampaignId; Candidate->DispatchPrepared = true;
	Candidate->ProfileId = ProfileId; Candidate->PendingTransfer = TransferId; Candidate->ItemCatalogHash = CatalogHash; Candidate->Droid = Droid;
	FString Error;
	if (!Candidate->Seal(Error) || !Candidate->Validate(Error) || Candidate->Droid.Health <= 0)
	{ ClientCampaignStatus(TEXT("Invalid guest profile; profile remains locked.")); return; }
	GuestOfferProfile = Candidate; GuestOfferControlledDroid = ControlledDroidId; GuestOfferEpoch = Epoch; GuestOfferResumeOnly = ResumeOnly;
	ClientCampaignStatus(TEXT("Guest offer received; awaiting host approval."));
	if (AGeneratedCampaignController* Host = Cast<AGeneratedCampaignController>(GetWorld()->GetFirstPlayerController()))
	{
		const int32 Id = PlayerState ? PlayerState->GetPlayerId() : INDEX_NONE;
		Host->Message(FString::Printf(TEXT("Guest %s from player %d, profile %s, transfer %s; use GuestApprove %d <slot 1-4>."),
			ResumeOnly ? TEXT("recovery") : TEXT("offer"), Id, *ProfileId.ToString(), *TransferId.ToString(), Id));
	}
}

void AGeneratedCampaignController::GuestApprove(int32 PlayerId, int32 Slot)
{
	AGeneratedCampaignGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<AGeneratedCampaignGameMode>() : nullptr;
	if (!IsLocalController() || !Mode) { Message(TEXT("Only the host can approve guest offers.")); return; }
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		AGeneratedCampaignController* Guest = Cast<AGeneratedCampaignController>(It->Get());
		if (Guest && Guest->PlayerState && Guest->PlayerState->GetPlayerId() == PlayerId)
		{
			FString Error;
			if (!Mode->ApproveGuestOffer(this, Guest, Slot - 1, Error)) { Message(Error); }
			else { Message(TEXT("Guest offer approved.")); }
			return;
		}
	}
	Message(TEXT("Guest player is not connected."));
}

void AGeneratedCampaignController::GuestReturn(int32 PlayerId)
{
	AGeneratedCampaignGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<AGeneratedCampaignGameMode>() : nullptr;
	if (!IsLocalController() || !Mode) { Message(TEXT("Only the host can return guest profiles.")); return; }
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		AGeneratedCampaignController* Guest = Cast<AGeneratedCampaignController>(It->Get());
		if (Guest && Guest->PlayerState && Guest->PlayerState->GetPlayerId() == PlayerId)
		{
			FString Error;
			if (!Mode->DeliverGuestReturn(this, Guest, Error)) { Message(Error); }
			else { Message(TEXT("Guest receipt sent; profile write confirmation is not available.")); }
			return;
		}
	}
	Message(TEXT("Guest player is not connected; reservation remains locked."));
}

void AGeneratedCampaignController::GuestCancel(int32 PlayerId)
{
	AGeneratedCampaignGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<AGeneratedCampaignGameMode>() : nullptr;
	if (!IsLocalController() || !Mode) { Message(TEXT("Only the host can cancel guest offers.")); return; }
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		AGeneratedCampaignController* Guest = Cast<AGeneratedCampaignController>(It->Get());
		if (Guest && Guest->PlayerState && Guest->PlayerState->GetPlayerId() == PlayerId)
		{
			FString Error;
			if (!Mode->CancelGuestOffer(this, Guest, Error)) { Message(Error); }
			else { Message(TEXT("Cancellation checkpoint verified and receipt sent.")); }
			return;
		}
	}
	Message(TEXT("Guest player is not connected."));
}

void AGeneratedCampaignController::ClientGuestCancellation_Implementation(const FDroidCancellationReceipt& Receipt)
{
	if (!IsLocalController() || Receipt.ProfileId != LocalOfferedProfile || Receipt.TransferId != LocalOfferedTransfer)
	{ Message(TEXT("Unexpected guest cancellation receipt rejected.")); return; }
	FString Error; UGeneratedDroidProfile* Profile = nullptr;
	if (!FDroidGuestProfileStore::Load(Receipt.ProfileId, Profile, Error) || !Profile)
	{ Message(Error.IsEmpty() ? TEXT("Cannot load guest profile for cancellation.") : Error); return; }
	const int32 Sequence = Profile->Sequence; const FString Checksum = Profile->Checksum;
	if (!Profile->ApplyCancellation(Receipt, Error) || (Profile->Sequence != Sequence && !FDroidGuestProfileStore::Write(Profile, Sequence, Checksum, Error)))
	{ Message(Error); return; }
	ServerAcknowledgeCancellation(Receipt.CampaignId, Receipt.ProfileId, Receipt.TransferId);
	LocalOfferedProfile.Invalidate(); LocalOfferedTransfer.Invalidate();
	Message(TEXT("Cancellation verified and local profile saved."));
}

void AGeneratedCampaignController::ServerAcknowledgeCancellation_Implementation(FGuid CampaignId, FGuid ProfileId, FGuid TransferId)
{
	const AGeneratedCampaignGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<AGeneratedCampaignGameMode>() : nullptr;
	if (!Mode || !GuestOfferProfile || GuestOfferProfile->ProfileId != ProfileId || GuestOfferProfile->PendingTransfer != TransferId ||
		!Mode->GuestCancellations.ContainsByPredicate([&](const FDroidCancellationReceipt& Entry)
		{ return Entry.CampaignId == CampaignId && Entry.ProfileId == ProfileId && Entry.TransferId == TransferId; })) { return; }
	GuestOfferProfile = nullptr; GuestOfferControlledDroid.Invalidate(); GuestOfferEpoch = 0; GuestOfferResumeOnly = false;
}

void AGeneratedCampaignController::ClientGuestReceipt_Implementation(const FDroidReturnReceipt& Receipt)
{
	if (!IsLocalController() || !LocalOfferedProfile.IsValid() || Receipt.ProfileId != LocalOfferedProfile || Receipt.TransferId != LocalOfferedTransfer)
	{ Message(TEXT("Unexpected guest receipt rejected.")); return; }
	FString Error; UGeneratedDroidProfile* Profile = nullptr;
	if (!FDroidGuestProfileStore::Load(Receipt.ProfileId, Profile, Error) || !Profile)
	{ Message(Error.IsEmpty() ? TEXT("Cannot load guest profile for return.") : Error); return; }
	const int32 Sequence = Profile->Sequence; const FString Checksum = Profile->Checksum;
	if (!Profile->ApplyReturn(Receipt, Error) || (Profile->Sequence != Sequence && !FDroidGuestProfileStore::Write(Profile, Sequence, Checksum, Error)))
	{ Message(Error); return; }
	ServerAcknowledgeReturn(Receipt.CampaignId, Receipt.ProfileId, Receipt.TransferId);
	LocalOfferedProfile.Invalidate(); LocalOfferedTransfer.Invalidate();
	Message(TEXT("Guest receipt verified and local profile saved."));
}

void AGeneratedCampaignController::ServerAcknowledgeReturn_Implementation(FGuid CampaignId, FGuid ProfileId, FGuid TransferId)
{
	const AGeneratedCampaignGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<AGeneratedCampaignGameMode>() : nullptr;
	if (!Mode || AcceptedGuestProfile != ProfileId || AcceptedGuestTransfer != TransferId ||
		!Mode->GuestReceipts.ContainsByPredicate([&](const FDroidReturnReceipt& Entry)
		{ return Entry.CampaignId == CampaignId && Entry.ProfileId == ProfileId && Entry.TransferId == TransferId; })) { return; }
	AcceptedGuestProfile.Invalidate(); AcceptedGuestTransfer.Invalidate();
	if (AGeneratedCampaignController* Host = Mode->PlayerController())
	{ Host->Message(TEXT("Guest reports the return receipt was saved locally.")); }
}

void AGeneratedCampaignController::ServerRequestSessionLeave_Implementation(FGuid RequestId, int32 Epoch, FGuid ExpectedCampaign, FGuid ProfileId, FGuid TransferId, bool RetainLock)
{
	AGeneratedCampaignGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<AGeneratedCampaignGameMode>() : nullptr;
	FString Error;
	const bool Success = RequestId.IsValid() && Mode && Mode->PrepareSessionLeave(this, Epoch, ExpectedCampaign, ProfileId, TransferId, RetainLock, Error);
	if (Success)
	{
		LeaveApproved = true;
		if (AGeneratedCampaignPlayer* Droid = Cast<AGeneratedCampaignPlayer>(GetPawn()))
		{
			Droid->StopFire();
			Droid->GetCharacterMovement()->DisableMovement();
		}
	}
	ClientSessionLeaveResult(RequestId, Success, Success ? (RetainLock ? TEXT("Host checkpoint verified. Returned to your source campaign; the guest profile remains locked for recovery with this host.") : TEXT("Host checkpoint verified. Returned to your source campaign.")) : (Error.IsEmpty() ? TEXT("Host could not checkpoint your departure; remain connected.") : Error));
}

void AGeneratedCampaignController::ClientSessionLeaveResult_Implementation(FGuid RequestId, bool Success, const FString& Result)
{
	if (!IsLocalController() || !LeaveRequestPending || !RequestId.IsValid() || RequestId != LeaveRequestId) { return; }
	LeaveRequestPending = false; LeaveRequestId.Invalidate();
	if (!Success) { Message(Result); return; }
	UDroidSessionRecovery* Recovery = GetWorld() && GetWorld()->GetGameInstance() ? GetWorld()->GetGameInstance()->GetSubsystem<UDroidSessionRecovery>() : nullptr;
	FString Error;
	if (!Recovery || !Recovery->RequestReturn(GetWorld(), Result, Error)) { Message(Error.IsEmpty() ? TEXT("Cannot return to the source campaign; remain connected.") : Error); return; }
	CloseSessionPanel();
}

void AGeneratedCampaignController::ServerAcknowledgeWorld_Implementation(int32 Epoch, const FString& LayoutHash)
{
	const AGeneratedCampaignWorldState* State = GetWorld() ? GetWorld()->GetGameState<AGeneratedCampaignWorldState>() : nullptr;
	if (!State || Epoch <= 0 || Epoch != State->WorldDescriptor.Epoch || LayoutHash.Len() != 40 || LayoutHash != State->WorldDescriptor.LayoutHash)
	{
		UE_LOG(LogTemp, Warning, TEXT("CampaignWorld rejected stale or incompatible readiness acknowledgment."));
		return;
	}
	ReadyWorldEpoch = Epoch;
	UE_LOG(LogTemp, Display, TEXT("CampaignWorld acknowledged epoch=%d hash=%s"), Epoch, *LayoutHash);
}

void AGeneratedCampaignController::ServerClaimDroid_Implementation(int32 Epoch, FGuid ControlledDroidId, int32 Slot)
{
	AGeneratedCampaignGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<AGeneratedCampaignGameMode>() : nullptr;
	if (!Mode || LeaveApproved || Mode->IsSessionEnding() || !ControlsDroid(ControlledDroidId) || !IsWorldReadyFor(Epoch) || Mode->IsLoading() || Slot < 0 || Slot >= 4 || !Mode->SwitchDroid(this, Slot))
	{ ClientCampaignStatus(TEXT("Droid claim rejected: unavailable, disabled, occupied or world not ready.")); }
}

void AGeneratedCampaignController::ClientCampaignStatus_Implementation(const FString& Result)
{
	Message(Result);
#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
	OnListenSmokeSignal(Result);
#endif
}

void AGeneratedCampaignController::ServerDroidAction_Implementation(int32 Epoch, FGuid ControlledDroidId, EDroidRemoteAction Action, int32 Index, FName ItemId, FGuid InstanceId)
{
	AGeneratedCampaignGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<AGeneratedCampaignGameMode>() : nullptr;
	AGeneratedCampaignPlayer* Droid = Cast<AGeneratedCampaignPlayer>(GetPawn());
	if (!Mode || LeaveApproved || Mode->IsSessionEnding() || !ControlsDroid(ControlledDroidId) || !Mode->Squad.Contains(Droid)) { return; }
	if (Action == EDroidRemoteAction::StopFire) { Droid->StopFire(); return; }
	if (!IsWorldReadyFor(Epoch) || Mode->IsLoading() || Droid->Health <= 0 || uint8(Action) > uint8(EDroidRemoteAction::Rally)) { return; }
	const double Now = GetWorld()->GetTimeSeconds();
	if (Now < NextRemoteAction) { return; }
	NextRemoteAction = Now + .05;
	if (Action == EDroidRemoteAction::Equip || Action == EDroidRemoteAction::Consume || Action == EDroidRemoteAction::Drop)
	{
		const TArray<F_InventoryItem>& BagItems = Droid->Bag->Inventory;
		const TArray<F_InventoryItem>& Gear = Droid->Items->Equipment;
		const int32 BagSize = BagItems.Num();
		const F_InventoryItem* Item = BagItems.IsValidIndex(Index) ? &BagItems[Index] :
			Index >= BagSize && Gear.IsValidIndex(Index - BagSize) ? &Gear[Index - BagSize] : nullptr;
		if (!Item || ItemId.IsNone() || Item->ID != ItemId || Item->Instance.Identity != InstanceId)
		{ ClientCampaignStatus(TEXT("Inventory selection changed; action rejected.")); return; }
		const bool PreviousShow = Droid->ShowInventory;
		const int32 PreviousIndex = Droid->SelectedItem;
		Droid->ShowInventory = true; Droid->SelectedItem = Index;
		if (Action == EDroidRemoteAction::Equip) { Droid->EquipSelected(); }
		else if (Action == EDroidRemoteAction::Consume) { Droid->ConsumeSelected(); }
		else { Droid->DropSelected(); }
		Droid->ShowInventory = PreviousShow; Droid->SelectedItem = PreviousIndex;
		return;
	}
	switch (Action)
	{
	case EDroidRemoteAction::Use: Droid->Use(); break;
	case EDroidRemoteAction::Fire: Droid->Fire(); break;
	case EDroidRemoteAction::Reload: Droid->ReloadWeapon(); break;
	case EDroidRemoteAction::Hold: Droid->ToggleSquadHold(); break;
	case EDroidRemoteAction::Rally: Droid->RallySquad(); break;
	default: break;
	}
}

void AGeneratedCampaignController::ServerCommitProgram_Implementation(int32 Epoch, FGuid ControlledDroidId, FGuid ChipId, const FDroidProgram& Program)
{
	AGeneratedCampaignGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<AGeneratedCampaignGameMode>() : nullptr;
	AGeneratedCampaignPlayer* Droid = Cast<AGeneratedCampaignPlayer>(GetPawn());
	FString Error;
	if (!Mode || LeaveApproved || Mode->IsSessionEnding() || !IsWorldReadyFor(Epoch) || Mode->IsLoading() || !ControlsDroid(ControlledDroidId) || !Mode->Squad.Contains(Droid) ||
		!ChipId.IsValid() || Droid->GetProcessorChip().Instance.Identity != ChipId || Program.Rules.Num() > 16)
	{ Error = TEXT("Program rejected: world, controlled droid or exact processor changed."); }
	else if (Droid->CommitProcessorProgram(Program, Error))
	{ ClientProgramResult(true, TEXT("Program saved on chip.")); return; }
	ClientProgramResult(false, Error);
}

void AGeneratedCampaignController::ClientProgramResult_Implementation(bool Success, const FString& Result)
{
	if (ProgramEditor) { ProgramEditor->ShowResult(Result); }
	else { Message(Result, !Success); }
}

bool AGeneratedCampaignGameMode::EnsureSquad(AGeneratedCampaignPlayer* Leader, const AGeneratedLevel& Level)
{
	if (Squad.Num() == 4) { return true; }
	if (!Leader || !Squad.IsEmpty() || Level.Layout.Rooms.IsEmpty()) { LastError = TEXT("Cannot initialize the campaign squad."); return false; }
	if (!DefaultPawnClass || !DefaultPawnClass->IsChildOf(AGeneratedCampaignPlayer::StaticClass())) { LastError = TEXT("Campaign droid class is invalid."); return false; }
	UItemCatalog* CatalogForItems = ItemCatalog ? ItemCatalog.Get() : UItemCatalog::CreateDefault(this);
	TArray<AGeneratedCampaignPlayer*> Created;
	const FLevelRoom& Room = Level.Layout.Rooms[0];
	FActorSpawnParameters Parameters;
	Parameters.Owner = this;
	Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::DontSpawnIfColliding;
	for (int32 Slot = 1; Slot < 4; ++Slot)
	{
		AGeneratedCampaignPlayer* Droid = nullptr;
		for (int32 Y = -2; Y <= 2 && !Droid; ++Y)
		{
			for (int32 X = -2; X <= 2 && !Droid; ++X)
			{
				const FVector Local = FVector(Room.Center) + FVector(X * 140, Y * 140, 90);
				if (FMath::Abs(Local.X - Room.Center.X) >= Room.HalfSize.X - 100 || FMath::Abs(Local.Y - Room.Center.Y) >= Room.HalfSize.Y - 100) { continue; }
				Droid = GetWorld()->SpawnActor<AGeneratedCampaignPlayer>(DefaultPawnClass, Level.GetActorTransform().TransformPosition(Local), FRotator::ZeroRotator, Parameters);
			}
		}
		if (!Droid)
		{
			for (AGeneratedCampaignPlayer* Actor : Created) { Actor->Destroy(); }
			LastError = TEXT("Cannot safely place all squad members in the entrance room."); return false;
		}
		Created.Add(Droid);
		Droid->DroidId = FGuid::NewGuid(); Droid->SquadSlot = Slot;
		const int64 Seed = int64((uint64(Droid->DroidId.A) << 31 | Droid->DroidId.B) & uint64(MAX_int64));
		const TCHAR* Weapons[] = {TEXT("Weapon.Knuckle-Duster"), TEXT("Weapon.Battle-Glove"), TEXT("Weapon.War-Blade"), TEXT("Weapon.Pistol")};
		const int32 Tiers[] = {1, 2, 3, 6};
		F_InventoryItem Weapon, Chip;
		if (!UItemisationLibrary::RollItem(CatalogForItems, Weapons[Slot], Seed, Tiers[Slot], E_Quality::Q_Common, Weapon, LastError) ||
			!UItemisationLibrary::RollItem(CatalogForItems, TEXT("Internal.0"), Seed, 1, E_Quality::Q_Common, Chip, LastError) ||
			!UDroidInstructions::SetProgram(Chip, UDroidInstructions::StarterProgram(), LastError))
		{
			for (AGeneratedCampaignPlayer* Actor : Created) { Actor->Destroy(); }
			return false;
		}
		Droid->Items->Equipment[int32(E_EquipmentSlot::ES_Weapon)] = Weapon;
		Droid->Items->Equipment[int32(E_EquipmentSlot::ES_Accessory)] = Chip;
	}
	Leader->DroidId = FGuid::NewGuid(); Leader->SquadSlot = 0;
	F_InventoryItem Chip;
	const int64 Seed = int64((uint64(Leader->DroidId.A) << 31 | Leader->DroidId.B) & uint64(MAX_int64));
	if (!UItemisationLibrary::RollItem(CatalogForItems, TEXT("Internal.0"), Seed, 1, E_Quality::Q_Common, Chip, LastError) ||
		!UDroidInstructions::SetProgram(Chip, UDroidInstructions::StarterProgram(), LastError))
	{
		for (AGeneratedCampaignPlayer* Actor : Created) { Actor->Destroy(); }
		Leader->DroidId.Invalidate(); Leader->SquadSlot = INDEX_NONE;
		return false;
	}
	Leader->Items->Equipment[int32(E_EquipmentSlot::ES_Accessory)] = Chip;
	Squad.Add(Leader);
	for (AGeneratedCampaignPlayer* Droid : Created) { Squad.Add(Droid); Droid->SpawnDefaultController(); }
	return true;
}

void AGeneratedCampaignGameMode::CancelDroidLift(AGeneratedCampaignPlayer* Droid)
{
	if (!Droid || !Builder || !Builder->CurrentLevel) { return; }
	for (AActor* Actor : Builder->CurrentLevel->GameplayActors)
	{
		if (ALevelLiftLink* Link = Cast<ALevelLiftLink>(Actor)) { Link->CancelPassenger(Droid); }
	}
}

bool AGeneratedCampaignGameMode::SwitchDroid(AGeneratedCampaignController* PC, int32 Slot)
{
	if (!PC || !HasAuthority() || AwaitingNavigation || !Squad.IsValidIndex(Slot) || !IsValid(Squad[Slot])) { return false; }
	if (const FDroidGuestTransfer* Reservation = GuestTransfers.FindByPredicate([Slot](const FDroidGuestTransfer& Transfer) { return Transfer.Slot == Slot; }))
	{
		if (PC->AcceptedGuestTransfer != Reservation->TransferId || PC->AcceptedGuestProfile != Reservation->ProfileId ||
			Squad[Slot]->DroidId != Reservation->GuestDroidId || !PC->IsWorldReady())
		{ PC->Message(TEXT("That droid is reserved for its host-approved guest.")); return false; }
	}
	AGeneratedCampaignPlayer* Target = Squad[Slot];
	AGeneratedCampaignPlayer* Previous = Cast<AGeneratedCampaignPlayer>(PC->GetPawn());
	if ((PC->GetPawn() && !Previous) || (Previous && !Squad.Contains(Previous)) ||
		(!Previous && !PC->IsWorldReady())) { return false; }
	if (Target->Health <= 0) { PC->Message(TEXT("That droid is disabled.")); return false; }
	if (Target == Previous) { return true; }
	if (Target->GetController() && !Target->GetController()->IsA<AAIController>())
	{ PC->Message(TEXT("That droid is already controlled.")); return false; }
	AAIController* TargetAI = Cast<AAIController>(Target->GetController());
	CancelDroidLift(Target);
	if (TargetAI) { TargetAI->StopMovement(); TargetAI->UnPossess(); }
	if (Previous) { Previous->ResetMovement(); Previous->ShowInventory = false; Previous->SelectedItem = 0; }
	PC->Possess(Target);
	if (PC->GetPawn() != Target)
	{
		if (Previous) { PC->Possess(Previous); }
		if (TargetAI) { TargetAI->Possess(Target); }
		PC->Message(TEXT("Droid switch failed; previous control retained."), true); return false;
	}
	if (TargetAI) { TargetAI->Destroy(); }
	if (Previous) { Previous->SpawnDefaultController(); }
	Target->ResetMovement(); Target->ShowInventory = false; Target->SelectedItem = 0;
	PC->Message(FString::Printf(TEXT("Controlling droid %d."), Slot + 1));
	return true;
}

F_InventoryItem AGeneratedCampaignPlayer::GetProcessorChip() const
{
	const int32 Slot = int32(E_EquipmentSlot::ES_Accessory);
	return Items && Items->Equipment.IsValidIndex(Slot) ? Items->Equipment[Slot] : F_InventoryItem();
}

bool AGeneratedCampaignPlayer::CommitProcessorProgram(const FDroidProgram& Program, FString& Error)
{
	if (!HasAuthority() || Health <= 0 || !Controller || !Controller->IsPlayerController())
	{ Error = TEXT("Only the controller of a living droid can edit its chip."); return false; }
	return UDroidInstructions::SetProgram(Items->Equipment[int32(E_EquipmentSlot::ES_Accessory)], Program, Error);
}

void AGeneratedCampaignPlayer::SwitchOne() { if (auto* PC = Cast<AGeneratedCampaignController>(Controller)) { if (HasAuthority()) { if (auto* M = GetWorld()->GetAuthGameMode<AGeneratedCampaignGameMode>()) { M->SwitchDroid(PC, 0); } } else { PC->ServerClaimDroid(PC->LocalWorldEpoch(), DroidId, 0); } } }
void AGeneratedCampaignPlayer::SwitchTwo() { if (auto* PC = Cast<AGeneratedCampaignController>(Controller)) { if (HasAuthority()) { if (auto* M = GetWorld()->GetAuthGameMode<AGeneratedCampaignGameMode>()) { M->SwitchDroid(PC, 1); } } else { PC->ServerClaimDroid(PC->LocalWorldEpoch(), DroidId, 1); } } }
void AGeneratedCampaignPlayer::SwitchThree() { if (auto* PC = Cast<AGeneratedCampaignController>(Controller)) { if (HasAuthority()) { if (auto* M = GetWorld()->GetAuthGameMode<AGeneratedCampaignGameMode>()) { M->SwitchDroid(PC, 2); } } else { PC->ServerClaimDroid(PC->LocalWorldEpoch(), DroidId, 2); } } }
void AGeneratedCampaignPlayer::SwitchFour() { if (auto* PC = Cast<AGeneratedCampaignController>(Controller)) { if (HasAuthority()) { if (auto* M = GetWorld()->GetAuthGameMode<AGeneratedCampaignGameMode>()) { M->SwitchDroid(PC, 3); } } else { PC->ServerClaimDroid(PC->LocalWorldEpoch(), DroidId, 3); } } }
void AGeneratedCampaignPlayer::ProgramChip() { if (auto* PC = Cast<AGeneratedCampaignController>(Controller)) { StopFire(); ResetMovement(); PC->ToggleProgramEditor(); } }

void AGeneratedCampaignPlayer::ToggleSquadHold()
{
	if (!HasAuthority()) { if (auto* PC = Cast<AGeneratedCampaignController>(Controller)) { PC->ServerDroidAction(PC->LocalWorldEpoch(), DroidId, EDroidRemoteAction::Hold, INDEX_NONE, NAME_None, FGuid()); } return; }
	AGeneratedCampaignGameMode* Mode = GetWorld()->GetAuthGameMode<AGeneratedCampaignGameMode>();
	AGeneratedCampaignController* Requester = Cast<AGeneratedCampaignController>(Controller);
	if (!Mode || !Requester || (GetNetMode() != NM_Standalone && !Requester->IsLocalController())) { return; }
	if (GetNetMode() == NM_Standalone && Mode->IsEscapeArmed()) { Requester->Message(TEXT("Squad orders are suspended during evacuation.")); return; }
	bool Hold = false;
	for (AGeneratedCampaignPlayer* Droid : Mode->Squad) { if (Droid && Droid != this && (!Droid->Controller || Droid->Controller->IsA<AAIController>()) && !Droid->HoldPosition) { Hold = true; break; } }
	for (AGeneratedCampaignPlayer* Droid : Mode->Squad)
	{
		if (!Droid || Droid == this || (Droid->Controller && !Droid->Controller->IsA<AAIController>())) { continue; }
		Droid->HoldPosition = Hold; Droid->Rallying = false;
		if (Hold)
		{
			Mode->CancelDroidLift(Droid);
			if (AAIController* AI = Cast<AAIController>(Droid->Controller)) { AI->StopMovement(); }
		}
	}
	if (AGeneratedCampaignController* PC = Cast<AGeneratedCampaignController>(Controller)) { PC->Message(Hold ? TEXT("Squad holding position.") : TEXT("Squad following instructions.")); }
}

void AGeneratedCampaignPlayer::RallySquad()
{
	if (!HasAuthority()) { if (auto* PC = Cast<AGeneratedCampaignController>(Controller)) { PC->ServerDroidAction(PC->LocalWorldEpoch(), DroidId, EDroidRemoteAction::Rally, INDEX_NONE, NAME_None, FGuid()); } return; }
	AGeneratedCampaignGameMode* Mode = GetWorld()->GetAuthGameMode<AGeneratedCampaignGameMode>();
	AGeneratedCampaignController* Requester = Cast<AGeneratedCampaignController>(Controller);
	if (!Mode || !Requester || (GetNetMode() != NM_Standalone && !Requester->IsLocalController())) { return; }
	if (GetNetMode() == NM_Standalone && Mode->IsEscapeArmed()) { Requester->Message(TEXT("Squad orders are suspended during evacuation.")); return; }
	for (AGeneratedCampaignPlayer* Droid : Mode->Squad) { if (Droid && Droid != this && (!Droid->Controller || Droid->Controller->IsA<AAIController>())) { Droid->HoldPosition = false; Droid->Rallying = true; } }
	if (AGeneratedCampaignController* PC = Cast<AGeneratedCampaignController>(Controller)) { PC->Message(TEXT("Squad rallying to leader.")); }
}

void AGeneratedCampaignController::CloseProgramEditor()
{
	if (!ProgramEditor) { return; }
	ProgramEditor->RemoveFromParent(); ProgramEditor = nullptr; EditingChipId.Invalidate();
	bShowMouseCursor = false; SetInputMode(FInputModeGameOnly());
}

void AGeneratedCampaignController::ToggleProgramEditor()
{
	if (ProgramEditor) { CloseProgramEditor(); return; }
	AGeneratedCampaignPlayer* Droid = Cast<AGeneratedCampaignPlayer>(GetPawn());
	if (!Droid || Droid->Health <= 0) { Message(TEXT("No living droid is controlled.")); return; }
	const F_InventoryItem Chip = Droid->GetProcessorChip();
	if (!UDroidInstructions::IsChip(Chip)) { Message(TEXT("Install a processor chip before programming.")); return; }
	ProgramEditor = CreateWidget<UDroidChipWidget>(this, UDroidChipWidget::StaticClass());
	if (!ProgramEditor) { Message(TEXT("Cannot create chip editor."), true); return; }
	EditingChipId = Chip.Instance.Identity; Droid->ShowInventory = false;
	ProgramEditor->OnProgramSubmitted.AddDynamic(this, &AGeneratedCampaignController::HandleProgramSubmitted);
	ProgramEditor->OnCloseRequested.AddDynamic(this, &AGeneratedCampaignController::CloseProgramEditor);
	ProgramEditor->AddToViewport(); ProgramEditor->SetChip(Chip);
	FInputModeGameAndUI Mode; Mode.SetWidgetToFocus(ProgramEditor->TakeWidget()); SetInputMode(Mode); bShowMouseCursor = true;
}

void AGeneratedCampaignController::HandleProgramSubmitted(const FDroidProgram& Program)
{
	AGeneratedCampaignPlayer* Droid = Cast<AGeneratedCampaignPlayer>(GetPawn());
	FString Error;
	if (!ProgramEditor || !Droid || Droid->GetProcessorChip().Instance.Identity != EditingChipId)
	{ Error = TEXT("The edited processor is no longer equipped."); }
	else if (!HasAuthority())
	{
		if (Program.Rules.Num() > 16) { ProgramEditor->ShowResult(TEXT("Program exceeds maximum capacity.")); return; }
		ServerCommitProgram(LocalWorldEpoch(), Droid->DroidId, EditingChipId, Program);
		ProgramEditor->ShowResult(TEXT("Waiting for server validation.")); return;
	}
	else if (Droid->CommitProcessorProgram(Program, Error))
	{
		ProgramEditor->SetChip(Droid->GetProcessorChip()); ProgramEditor->ShowResult(TEXT("Program saved on chip.")); return;
	}
	if (ProgramEditor) { ProgramEditor->ShowResult(Error); }
}

void AGeneratedCampaignPlayer::EvaluateInstructions()
{
	AAIController* AI = Cast<AAIController>(Controller);
	AGeneratedCampaignGameMode* Mode = GetWorld()->GetAuthGameMode<AGeneratedCampaignGameMode>();
	if (!HasAuthority() || !AI || !Mode || Health <= 0) { return; }
	if (Mode->IsLoading()) { AI->StopMovement(); AIPathGoal.Reset(); return; }
	if (Mode->Builder && Mode->Builder->CurrentLevel)
	{
		for (const AActor* Actor : Mode->Builder->CurrentLevel->GameplayActors)
		{
			const ALevelLiftLink* Link = Cast<ALevelLiftLink>(Actor);
			if (IsValid(Link) && (Link->Passenger == this || Link->Waiting.ContainsByPredicate([this](const FLevelLiftTicket& Ticket) { return Ticket.Character == this; })))
			{
				InstructionStatus = Mode->IsEscapeArmed() ? TEXT("Evacuating: using lift") : TEXT("Using lift");
				return;
			}
		}
	}
	AGeneratedCampaignPlayer* Leader = Cast<AGeneratedCampaignPlayer>(GetWorld()->GetFirstPlayerController() ? GetWorld()->GetFirstPlayerController()->GetPawn() : nullptr);
	if (Leader && (Leader == this || Leader->Health <= 0)) { Leader = nullptr; }
	auto Stop = [&]() { if (AIPathGoal.IsValid()) { AI->StopMovement(); AIPathGoal.Reset(); } };
	auto Move = [&](AActor* Goal, float Distance)
	{
		if (!Goal) { Stop(); return; }
		const double Now = GetWorld()->GetTimeSeconds();
		if ((AIPathGoal.Get() != Goal || AI->GetMoveStatus() != EPathFollowingStatus::Moving) && Now >= NextAIMove)
		{
			AIPathGoal = Goal; NextAIMove = Now + 1;
			if (AI->MoveToActor(Goal, Distance) == EPathFollowingRequestResult::Failed)
			{ FailedGoal = Goal; FailedGoalUntil = Now + 3; InstructionStatus = Mode->IsEscapeArmed() && Mode->Squad.Contains(this) ? TEXT("Evacuating: navigation failed; retry pending") : TEXT("Navigation failed; retry pending"); }
			else if (Mode->IsEscapeArmed() && FailedGoal.Get() == Goal) { FailedGoal.Reset(); FailedGoalUntil = 0; }
		}
	};
	if (GetNetMode() == NM_Standalone && Mode->IsEscapeArmed() && Mode->Squad.Contains(this))
	{
		if (!Leader || !Mode->Squad.Contains(Leader))
		{
			EscapeApproachWaiting.Reset(); EscapeApproachGoal.Reset();
			InstructionStatus = TEXT("Evacuating: no living leader");
			AI->StopMovement(); AIPathGoal.Reset(); NextAIMove = 0;
			return;
		}
		auto LiftBusy = [this, Mode](ALevelLiftLink* Link)
		{
			const TWeakObjectPtr<ALevelLiftLink> Key(Link);
			TWeakObjectPtr<AGeneratedCampaignPlayer>* Reservation = Mode->EscapeLiftApproaches.Find(Key);
			AGeneratedCampaignPlayer* Owner = Reservation ? Reservation->Get() : nullptr;
			const bool Riding = Owner && (Link->Passenger == Owner || Link->Waiting.ContainsByPredicate([Owner](const FLevelLiftTicket& Ticket) { return Ticket.Character == Owner; }));
			if (!Owner || !Mode->Squad.Contains(Owner) || Owner->Health <= 0 || (!Riding && !HasPendingLiftPath(Cast<AAIController>(Owner->GetController()), Link)))
			{ Mode->EscapeLiftApproaches.Remove(Key); Owner = nullptr; }
			return (Owner && Owner != this) || (IsValid(Link->Passenger) && Link->Passenger != this) ||
				Link->Waiting.ContainsByPredicate([this](const FLevelLiftTicket& Ticket) { return IsValid(Ticket.Character) && Ticket.Character != this; });
		};
		if (ALevelLiftLink* Waiting = EscapeApproachWaiting.Get())
		{
			if (Mode->Builder && Mode->Builder->CurrentLevel && Mode->Builder->CurrentLevel->GameplayActors.Contains(Waiting) &&
				EscapeApproachGoal.Get() == Leader && FVector::DistSquared(Leader->GetActorLocation(), EscapeApproachLeaderPoint) < FMath::Square(250.0) &&
				FVector::DistSquared(GetActorLocation(), Leader->GetActorLocation()) > FMath::Square(250.0) &&
				FVector::DistSquared(GetActorLocation(), EscapeApproachPoint) < FMath::Square(700.0) && LiftBusy(Waiting))
			{ InstructionStatus = TEXT("Evacuating: waiting for lift approach"); return; }
			EscapeApproachWaiting.Reset(); EscapeApproachGoal.Reset(); NextAIMove = 0;
		}
		InstructionStatus = FailedGoal.Get() == Leader && GetWorld()->GetTimeSeconds() < FailedGoalUntil ?
			TEXT("Evacuating: navigation failed; retry pending") : TEXT("Evacuating: following leader");
		if (FVector::DistSquared(GetActorLocation(), Leader->GetActorLocation()) > FMath::Square(250.0))
		{
			if (AIPathGoal.Get() != Leader) { AI->StopMovement(); AIPathGoal.Reset(); NextAIMove = 0; }
			Move(Leader, 200);
			if (Mode->Builder && Mode->Builder->CurrentLevel)
			{
				// Reserve only a lift on this path, before multiple droids converge on its entrance.
				for (AActor* Actor : Mode->Builder->CurrentLevel->GameplayActors)
				{
					ALevelLiftLink* Link = Cast<ALevelLiftLink>(Actor); FVector Entry;
					if (!IsValid(Link) || !HasPendingLiftPath(AI, Link, &Entry) || FVector::DistSquared(GetActorLocation(), Entry) >= FMath::Square(600.0)) { continue; }
					if (LiftBusy(Link))
					{
						AI->StopMovement(); AIPathGoal.Reset(); EscapeApproachWaiting = Link; EscapeApproachGoal = Leader; EscapeApproachPoint = Entry;
						EscapeApproachLeaderPoint = Leader->GetActorLocation();
						InstructionStatus = TEXT("Evacuating: waiting for lift approach");
					}
					else { Mode->EscapeLiftApproaches.Add(Link, this); }
					break;
				}
			}
		}
		else { Stop(); InstructionStatus = TEXT("Evacuating: following leader"); }
		return;
	}
	EscapeApproachWaiting.Reset(); EscapeApproachGoal.Reset();
	if (HoldPosition) { InstructionStatus = TEXT("Holding"); AI->StopMovement(); AIPathGoal.Reset(); return; }
	AGeneratedCampaignPlayer* Ally = nullptr;
	double AllyDistance = TNumericLimits<double>::Max();
	for (AGeneratedCampaignPlayer* Candidate : Mode->Squad)
	{
		if (!Candidate || Candidate == this || Candidate->Health <= 0) { continue; }
		const double Distance = FVector::DistSquared(GetActorLocation(), Candidate->GetActorLocation());
		if (Distance < AllyDistance || (Distance == AllyDistance && Ally && Candidate->SquadSlot < Ally->SquadSlot)) { Ally = Candidate; AllyDistance = Distance; }
	}
	AGeneratedLevelEnemy* Enemy = nullptr; AGeneratedLevelEnemy* Threat = nullptr;
	double EnemyDistance = FMath::Square(4000.0), ThreatDistance = EnemyDistance;
	for (TActorIterator<AGeneratedLevelEnemy> It(GetWorld()); It; ++It)
	{
		AGeneratedLevelEnemy* Candidate = *It;
		if (Candidate->Health <= 0 || !AI->LineOfSightTo(Candidate)) { continue; }
		const double Distance = FVector::DistSquared(GetActorLocation(), Candidate->GetActorLocation());
		if (Distance < EnemyDistance || (Distance == EnemyDistance && Enemy && Candidate->StableId < Enemy->StableId)) { Enemy = Candidate; EnemyDistance = Distance; }
		if (Leader && Candidate->TargetDroid == Leader && (Distance < ThreatDistance || (Distance == ThreatDistance && Threat && Candidate->StableId < Threat->StableId))) { Threat = Candidate; ThreatDistance = Distance; }
	}
	const F_InventoryItem Chip = GetProcessorChip();
	const F_InventoryItem& Weapon = Items->Equipment[int32(E_EquipmentSlot::ES_Weapon)];
	const float Range = Weapon.Instance.Version ? Weapon.Instance.Range : 160;
	FString Error;
	const bool WeaponReady = (Weapon.ID.IsNone() || UItemisationLibrary::CanEquip(Weapon, int32(E_EquipmentSlot::ES_Weapon), Items->Equipment, Error)) &&
		Weapon.Instance.EnergyCost <= Items->Energy && (Weapon.Instance.MagazineSize == 0 || Weapon.Instance.Ammo > 0);
	int32 SupplyIndex = INDEX_NONE;
	for (int32 Index = 0; Index < Bag->Inventory.Num(); ++Index)
	{
		const F_InventoryItem& Item = Bag->Inventory[Index];
		if (!Item.Instance.Version && Item.ID.ToString().StartsWith(TEXT("GeneratedSupplies")) && Item.Icon) { SupplyIndex = Index; break; }
	}
	FDroidRuleContext Context;
	Context.EnemyVisible = Enemy != nullptr; Context.EnemyInRange = Enemy && EnemyDistance <= FMath::Square(double(Range));
	Context.LeaderThreat = Threat != nullptr; Context.LeaderAvailable = Leader != nullptr; Context.AllyAvailable = Ally != nullptr;
	const bool InRange = Context.EnemyInRange || (Threat && ThreatDistance <= FMath::Square(double(Range)));
	const bool PathBlocked = Enemy && FailedGoal.Get() == Enemy && GetWorld()->GetTimeSeconds() < FailedGoalUntil;
	Context.CanAttack = WeaponReady && InRange && Items->AttackWait <= 0 && Items->ReloadWait <= 0;
	Context.MagazineEmpty = Weapon.Instance.MagazineSize > 0 && Weapon.Instance.Ammo == 0;
	Context.CanPursue = WeaponReady && (InRange || !PathBlocked);
	Context.CanReload = Weapon.Instance.MagazineSize > 0 && Weapon.Instance.Ammo < Weapon.Instance.MagazineSize && Weapon.Instance.Reserve > 0 && Items->AttackWait <= 0 && Items->ReloadWait <= 0;
	Context.CanSupply = SupplyIndex != INDEX_NONE && (Health < 100 || Items->Energy < Items->Stats().Capacity || (Weapon.Instance.MagazineSize > 0 && Weapon.Instance.Reserve < 10000));
	Context.HealthPercent = Health; Context.EnergyPercent = 100 * Items->Energy / Items->Stats().Capacity;
	Context.LeaderDistance = Leader ? FVector::Dist(GetActorLocation(), Leader->GetActorLocation()) : 0;
	const int32 RuleIndex = UDroidInstructions::IsChip(Chip) ? UDroidInstructions::SelectRule(Chip.Instance.Program, Context) : INDEX_NONE;
	if (Rallying)
	{
		InstructionStatus = Leader ? TEXT("Rallying") : TEXT("Rally: no leader");
		if (!Leader) { Stop(); return; }
		if (Context.LeaderDistance > 250) { Move(Leader, 200); return; }
		Rallying = false; Stop(); return;
	}
	if (RuleIndex == INDEX_NONE)
	{
		if (UDroidInstructions::IsChip(Chip)) { InstructionStatus = TEXT("No executable rule; holding"); Stop(); }
		else { InstructionStatus = TEXT("No chip; following"); if (Leader && Context.LeaderDistance > 250) { Move(Leader, 200); } else { Stop(); } }
		return;
	}
	const FDroidInstruction& Rule = Chip.Instance.Program.Rules[RuleIndex];
	InstructionStatus = FString::Printf(TEXT("Rule %d: %s"), RuleIndex + 1, *UDroidInstructions::DescribeRule(Rule));
	switch (Rule.Action)
	{
	case EDroidAction::Attack:
	{
		AGeneratedLevelEnemy* Target = Rule.Target == EDroidTarget::LeaderThreat ? Threat : Enemy;
		if (!Target) { break; }
		if (FVector::DistSquared(GetActorLocation(), Target->GetActorLocation()) > FMath::Square(double(Range * .9f))) { Move(Target, Range * .75f); }
		else { Stop(); if (Context.CanAttack) { const FVector Origin = GetActorLocation() + FVector(0, 0, 45); Items->Attack(Origin, Target->GetActorLocation() - Origin, AI); } }
		break;
	}
	case EDroidAction::Reload: Stop(); Items->Reload(); break;
	case EDroidAction::Supply: Stop(); if (SupplyIndex != INDEX_NONE) { Items->Supply(); Health = FMath::Min(100.f, Health + 25); Bag->ClearInventoryItem(SupplyIndex); } break;
	case EDroidAction::Follow: Move(Rule.Target == EDroidTarget::Leader ? static_cast<AActor*>(Leader) : static_cast<AActor*>(Ally), 200); break;
	case EDroidAction::Hold: Stop(); break;
	}
}
