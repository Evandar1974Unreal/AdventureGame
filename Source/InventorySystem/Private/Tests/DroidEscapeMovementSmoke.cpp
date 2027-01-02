#include "GeneratedCampaign.h"

#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
#include "BaseInventoryComponent.h"
#include "GeneratedLevel.h"
#include "GeneratedShop.h"
#include "LevelBuilder.h"
#include "LevelMechanism.h"
#include "LevelNavigation.h"
#include "AI/Navigation/NavigationBounds.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HAL/PlatformTime.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "NavigationSystem.h"
#include "Navigation/PathFollowingComponent.h"
#include "NavMesh/RecastNavMesh.h"

void AGeneratedCampaignGameMode::TickDemolitionPlantSmoke()
{
	FString EvacuationPhase;
	const bool EvacuationSmoke = FParse::Value(FCommandLine::Get(), TEXT("EvacuationCommitSmoke="), EvacuationPhase);
	if ((!FParse::Param(FCommandLine::Get(), TEXT("DemolitionPlantSmoke")) && !EvacuationSmoke) || DemolitionPlantSmokePhase < 0) { return; }
	const bool CheckExpiry = FParse::Param(FCommandLine::Get(), TEXT("DemolitionPlantExpirySmoke"));
	auto Finish = [this, CheckExpiry, EvacuationSmoke, EvacuationPhase](const FString& Error)
	{
		if (EvacuationSmoke)
		{
			if (Error.IsEmpty()) { UE_LOG(LogTemp, Display, TEXT("EvacuationCommitSmoke %s PASS."), *EvacuationPhase); }
			else { UE_LOG(LogTemp, Error, TEXT("EvacuationCommitSmoke FAIL: %s"), *Error); }
		}
		else if (Error.IsEmpty()) { UE_LOG(LogTemp, Display, TEXT("DemolitionPlantSmoke PASS: exact charge planted and countdown %s over real frames."), CheckExpiry ? TEXT("expired with a validated entrance snapshot") : TEXT("advanced")); }
		else { UE_LOG(LogTemp, Error, TEXT("DemolitionPlantSmoke FAIL: %s"), *Error); }
		DemolitionPlantSmokePhase = -1;
		FPlatformMisc::RequestExit(false);
	};
	if (DemolitionPlantSmokeStarted == 0) { DemolitionPlantSmokeStarted = FPlatformTime::Seconds(); }
	if (FPlatformTime::Seconds() - DemolitionPlantSmokeStarted > 90) { Finish(TEXT("Timed out waiting for planting, navigation or countdown.")); return; }
	if (GetNetMode() != NM_Standalone || !SaveSlot.StartsWith(TEXT("DemPlantSmoke")) || (!FreshCampaignRequested && (!EvacuationSmoke || EvacuationPhase != TEXT("restore"))))
	{ Finish(TEXT("Smoke requires standalone gameplay and an isolated DemPlantSmoke test slot.")); return; }
	if (AwaitingNavigation || !Builder || !Builder->CurrentLevel || Squad.Num() != 4 || !CampaignId.IsValid()) { return; }
	AGeneratedCampaignController* PC = PlayerController();
	AGeneratedCampaignPlayer* Droid = PC ? Cast<AGeneratedCampaignPlayer>(PC->GetPawn()) : nullptr;
	AGeneratedLevel* Level = Builder->CurrentLevel;
	if (!Droid || !Droid->Bag) { Finish(TEXT("Controlled droid or bag unavailable.")); return; }
	if (EvacuationSmoke && (EvacuationPhase == TEXT("restore") || DemolitionPlantSmokePhase == 2))
	{
		const FString Slot = SaveSlot + (SaveSequence % 2 ? TEXT(".A") : TEXT(".B"));
		UGeneratedCampaignSave* Saved = Cast<UGeneratedCampaignSave>(UGameplayStatics::LoadGameFromSlot(Slot, 0));
		FString Error;
		if (!Saved || !Saved->Validate(Error) || Level->Layout.Recipe.Base != 2 || Saved->Recipe.Base != 2 || Saved->Squad.Num() != Squad.Num() ||
			Saved->Squad[Saved->ControlledSlot].DroidId != Droid->DroidId || !EscapeCountdown.CanSave() || PlantedDemolitionActor.IsValid() ||
			UGameplayStatics::DoesSaveGameExist(SaveSlot + TEXT(".EvacuationPending"), 0))
		{ Finish(Error.IsEmpty() ? TEXT("Evacuation checkpoint, marker or controlled droid is invalid.") : Error); return; }
		for (int32 Index = 0; Index < Squad.Num(); ++Index)
		{
			if (!IsValid(Squad[Index]) || Squad[Index]->DroidId != Saved->Squad[Index].DroidId || !Squad[Index]->Bag ||
				Squad[Index]->Bag->Inventory.Num() != Saved->Squad[Index].Inventory.Num())
			{ Finish(TEXT("Restored squad identity or bag is invalid.")); return; }
			for (int32 Item = 0; Item < Squad[Index]->Bag->Inventory.Num(); ++Item)
			{ if (!UItemisationLibrary::SameItem(Squad[Index]->Bag->Inventory[Item], Saved->Squad[Index].Inventory[Item])) { Finish(TEXT("Restored bag item differs from checkpoint.")); return; } }
		}
		const int32 DisabledIndex = (Saved->ControlledSlot + 1) % Squad.Num();
		if (Saved->Squad[DisabledIndex].Health != 0 || Squad[DisabledIndex]->Health != 0)
		{ Finish(TEXT("Evacuation did not preserve the disabled squadmate.")); return; }
		Finish(FString()); return;
	}
	if (DemolitionPlantSmokePhase == 0)
	{
		const int32 RoomIndex = Level->Layout.Rooms.IndexOfByPredicate([](const FLevelRoom& Room) { return Room.Role == ELevelRoomRole::Generator; });
		if (RoomIndex == INDEX_NONE || Level->Layout.Recipe.GeneratorVersion < 2) { Finish(TEXT("Smoke requires the generator-room prototype.")); return; }
		for (AActor* Actor : Level->GameplayActors)
		{ if (AGeneratedLevelEnemy* Enemy = Cast<AGeneratedLevelEnemy>(Actor)) { Enemy->RestoreHealth(0); } }
		FString Error; F_InventoryItem Charge; int32 Slot = INDEX_NONE; bool Found = false;
		Droid->Bag->GetEmptyInventorySpace(Slot, Found);
		if (!Found || !FGeneratedEconomy::DemolitionCharge(Level->Layout.Recipe, TEXT("shop"), 0, Charge, Error) || !Droid->Bag->SetInventoryItem(Slot, Charge))
		{ Finish(Error.IsEmpty() ? TEXT("Cannot prepare exact charge fixture.") : Error); return; }
		Droid->SetActorLocation(Level->GetActorTransform().TransformPosition(FVector(Level->Layout.Rooms[RoomIndex].Center) + FVector(0, 0, 90)), false, nullptr, ETeleportType::TeleportPhysics);
		if (!PlantDemolitionCharge(PC, Droid->DroidId, Slot, Charge.Instance.Identity, 30, Error) ||
			!Droid->Bag->Inventory[Slot].ID.IsNone() || !UItemisationLibrary::SameItem(PlantedDemolitionCharge, Charge) ||
			!PlantedDemolitionActor.IsValid() || PlantedDemolitionActor->GetOwner() != Level)
		{ Finish(Error.IsEmpty() ? TEXT("Planting transaction did not preserve the exact charge and actor.") : Error); return; }
		DemolitionPlantSmokePhase = 1;
		return;
	}
	if (EvacuationSmoke && (EvacuationPhase == TEXT("write") || EvacuationPhase == TEXT("pending")))
	{
		Level->ProgressFlags |= 8;
		for (int32 Index = 0; Index < Squad.Num(); ++Index)
		{ Squad[Index]->SetActorLocation(Level->GetActorTransform().TransformPosition(FVector(Level->Layout.Rooms[0].Center) + FVector(Index * 100, 0, 90)), false, nullptr, ETeleportType::TeleportPhysics); }
		const int32 ControlledIndex = Squad.IndexOfByKey(Droid);
		if (ControlledIndex == INDEX_NONE) { Finish(TEXT("Controlled droid is not in the squad.")); return; }
		Squad[(ControlledIndex + 1) % Squad.Num()]->Health = 0;
		const int32 BeforeSequence = SaveSequence;
		FString Error;
		const bool Committed = CompleteLossFreeEvacuation(Error);
		if (EvacuationPhase == TEXT("pending"))
		{
			FEvacuationRecoveryInspection Inspection; FString InspectionError;
			if (Committed || !Error.Contains(TEXT("recovery")) || Builder->CurrentLevel != Level || !IsEscapeArmed() ||
				SaveSequence != BeforeSequence || !PlantedDemolitionActor.IsValid() || !InspectPendingEvacuation(SaveSlot, Inspection, InspectionError) ||
				!Inspection.PreviousMatches || !Inspection.DestinationPresent || !Inspection.DestinationMatches)
			{ Finish(TEXT("Interrupted evacuation did not retain the expected intent and live state: ") + Error + TEXT(" ") + InspectionError); return; }
			if (!CheckPendingEvacuationCandidate(false, InspectionError) || !CheckPendingEvacuationCandidate(true, InspectionError) ||
				Builder->CurrentLevel != Level || !IsEscapeArmed() || SaveSequence != BeforeSequence || !PlantedDemolitionActor.IsValid())
			{ Finish(TEXT("Cannot stage pending checkpoint candidates without changing live state: ") + InspectionError); return; }
			Finish(FString()); return;
		}
		if (!Committed) { Finish(Error); return; }
		DemolitionPlantSmokePhase = 2;
		return;
	}
	if (CheckExpiry && EscapeCountdown.GetState() == EBaseEscapeCountdownState::Detonated)
	{
		if (!HasDetonationPresence || ControlledDroidAtDetonation != Droid->DroidId || ControlledHealthAtDetonation != Droid->Health ||
			EntrancePresenceAtDetonation.Contains(Droid->DroidId) || !PlantedDemolitionActor.IsValid() || EscapeCountdown.CanSave())
		{ Finish(TEXT("Detonation did not freeze the controlled droid and generator-room location.")); return; }
		if (SquadAtDetonation.Num() != Squad.Num()) { Finish(TEXT("Detonation did not freeze the full squad roster.")); return; }
		for (int32 Index = 0; Index < Squad.Num(); ++Index)
		{ if (SquadAtDetonation[Index] != Squad[Index]->DroidId) { Finish(TEXT("Detonation changed a squad identity or slot.")); return; } }
		if (!DetonationAssessment.ControlledRequiresRestore || !DetonationAssessment.OutsideEntrance.Contains(Droid->DroidId))
		{ Finish(TEXT("Controlled droid caught at detonation was not marked for restore.")); return; }
		if (DemolitionCountdownText() != TEXT("DETONATED - RESTORE CHECKPOINT (PROTOTYPE)"))
		{ Finish(TEXT("Detonated countdown text is incorrect.")); return; }
		Finish(FString()); return;
	}
	if (!IsEscapeArmed() || !PlantedDemolitionActor.IsValid() || EscapeCountdown.CanSave())
	{ Finish(TEXT("Planted charge or save lock did not survive real frames.")); return; }
	if (!DemolitionCountdownText().StartsWith(TEXT("DETONATION IN ")))
	{ Finish(TEXT("Armed countdown text is missing.")); return; }
	if (!CheckExpiry && EscapeCountdown.GetRemaining() <= 29.5) { Finish(FString()); }
}

void AGeneratedCampaignGameMode::TickEscapeMovementSmoke()
{
	if (!FParse::Param(FCommandLine::Get(), TEXT("EscapeMovementSmoke")) || EscapeMovementSmokePhase < 0) { return; }
	auto Finish = [this](const FString& Error)
	{
		if (Error.IsEmpty()) { UE_LOG(LogTemp, Display, TEXT("EscapeMovementSmoke PASS: follower crossed a corridor%s%s toward the leader over real frames."), EscapeMovementSawLiftRide ? TEXT(" and rode a lift") : TEXT(""), EscapeMovementSawLiftQueue ? TEXT("; three followers staged or queued and rode") : TEXT("")); }
		else { UE_LOG(LogTemp, Error, TEXT("EscapeMovementSmoke FAIL: %s"), *Error); }
		EscapeMovementSmokePhase = -1;
		FPlatformMisc::RequestExit(false);
	};
	if (EscapeMovementSmokeStarted == 0) { EscapeMovementSmokeStarted = FPlatformTime::Seconds(); }
	if (FPlatformTime::Seconds() - EscapeMovementSmokeStarted > (EscapeMovementSmokePhase == 5 ? 80 : 30))
	{
		UNavigationSystemV1* Navigation = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
		const ARecastNavMesh* Mesh = Navigation ? Cast<ARecastNavMesh>(Navigation->GetDefaultNavDataInstance(FNavigationSystem::DontCreate)) : nullptr;
		const AGeneratedCampaignPlayer* Droid = Squad.IsValidIndex(1) ? Squad[1].Get() : nullptr;
		if (Navigation) { for (const FNavigationBounds& Bounds : Navigation->GetNavigationBounds()) { UE_LOG(LogTemp, Display, TEXT("Smoke bounds %s agents %u"), *Bounds.AreaBox.ToString(), Bounds.SupportedAgents.GetAgentBits()); } }
		const UInstancedStaticMeshComponent* Structure = Builder && Builder->CurrentLevel ? Builder->CurrentLevel->FindComponentByClass<UInstancedStaticMeshComponent>() : nullptr;
		UE_LOG(LogTemp, Display, TEXT("Smoke structure %s instances %d navrelevant %d bounds %s"), *GetNameSafe(Structure), Structure ? Structure->GetInstanceCount() : -1,
			Structure && Structure->IsNavigationRelevant(), Structure ? *Structure->Bounds.GetBox().ToString() : TEXT("none"));
		Finish(FString::Printf(TEXT("Readiness timed out: phase=%d loading=%d squad=%d nav=%s mesh=%s tileSlots=%d bounds=%d building=%d runtime=%d registered=%d droid=%s"), EscapeMovementSmokePhase,
			AwaitingNavigation, Squad.Num(), *GetNameSafe(Navigation), *GetNameSafe(Mesh), Mesh ? Mesh->GetNavMeshTilesCount() : -1,
			Navigation ? Navigation->GetNavigationBounds().Num() : -1, Navigation && Navigation->IsNavigationBuildInProgress(),
			Mesh && Mesh->SupportsRuntimeGeneration(), Mesh && Mesh->IsRegistered(), Droid ? *Droid->GetActorLocation().ToString() : TEXT("none"))); return;
	}
	if (GetNetMode() != NM_Standalone) { Finish(TEXT("Smoke requires standalone gameplay.")); return; }
	if (AwaitingNavigation || !Builder || !Builder->CurrentLevel || Squad.Num() != 4 || !CampaignId.IsValid()) { return; }
	AGeneratedCampaignController* PC = PlayerController();
	AGeneratedCampaignPlayer* Leader = PC ? Cast<AGeneratedCampaignPlayer>(PC->GetPawn()) : nullptr;
	AGeneratedCampaignPlayer* Follower = Squad[1];
	if (!Leader || !IsValid(Follower) || Leader == Follower) { Finish(TEXT("Expected a leader and AI follower.")); return; }
	if (EscapeMovementSmokePhase == 0)
	{
		AGeneratedLevel* Level = Builder->CurrentLevel;
		if (Level->Layout.Rooms.IsEmpty()) { Finish(TEXT("Entrance room missing.")); return; }
		const FVector Center = Level->GetActorTransform().TransformPosition(FVector(Level->Layout.Rooms[0].Center) + FVector(0, 0, 90));
		for (AActor* Actor : Level->GameplayActors)
		{ if (AGeneratedLevelEnemy* Enemy = Cast<AGeneratedLevelEnemy>(Actor)) { Enemy->RestoreHealth(0); } }
		for (int32 Index : {2, 3})
		{
			Squad[Index]->HoldPosition = true;
			Squad[Index]->SetActorLocation(Center + FVector(0, Index == 2 ? 350 : -350, 0), false, nullptr, ETeleportType::TeleportPhysics);
		}
		Leader->SetActorLocation(Center + FVector(350, 0, 0), false, nullptr, ETeleportType::TeleportPhysics);
		Follower->SetActorLocation(Center + FVector(-350, 0, 0), false, nullptr, ETeleportType::TeleportPhysics);
		Follower->ResetMovement(); Follower->HoldPosition = true;
		EscapeMovementSmokePhase = 1;
		return;
	}
	if (EscapeMovementSmokePhase == 1)
	{
		UNavigationSystemV1* Navigation = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
		FNavLocation FollowerNav, LeaderNav;
		if (!Navigation || !Navigation->ProjectPointToNavigation(Follower->GetActorLocation(), FollowerNav, FVector(100, 100, 200)) ||
			!Navigation->ProjectPointToNavigation(Leader->GetActorLocation(), LeaderNav, FVector(100, 100, 200))) { return; }
		FString Error;
		if (!EscapeCountdown.Arm(60, Error)) { Finish(Error); return; }
		EscapeMovementInitialDistance = FVector::Dist2D(Follower->GetActorLocation(), Leader->GetActorLocation());
		EscapeMovementSmokeStarted = FPlatformTime::Seconds(); EscapeMovementSmokePhase = 2;
		return;
	}
	const double Distance = FVector::Dist2D(Follower->GetActorLocation(), Leader->GetActorLocation());
	if (EscapeMovementSmokePhase == 2 && Distance < EscapeMovementInitialDistance - 150 && Follower->HoldPosition && Follower->InstructionStatus.StartsWith(TEXT("Evacuating:")))
	{
		AGeneratedLevel* Level = Builder->CurrentLevel;
		const FLevelLink* Link = Level->Layout.Links.FindByPredicate([](const FLevelLink& Candidate)
		{ return Candidate.Kind == ELevelConnection::Corridor && Candidate.RequiredFlags == 0; });
		if (!Link || !Level->Layout.Rooms.IsValidIndex(Link->A) || !Level->Layout.Rooms.IsValidIndex(Link->B))
		{ Finish(TEXT("No ungated corridor available for the crossing test.")); return; }
		const FVector Direction = (FVector(Link->End) - FVector(Link->Start)).GetSafeNormal2D();
		const FVector Start = Level->GetActorTransform().TransformPosition(FVector(Link->Start) - Direction * 200 + FVector(0, 0, 90));
		const FVector End = Level->GetActorTransform().TransformPosition(FVector(Link->End) + Direction * 450 + FVector(0, 0, 90));
		for (int32 Index : {2, 3}) { Squad[Index]->ResetMovement(); Squad[Index]->SetActorTickEnabled(false); }
		Leader->ResetMovement(); Follower->ResetMovement();
		Leader->SetActorLocation(End, false, nullptr, ETeleportType::TeleportPhysics);
		Follower->SetActorLocation(Start, false, nullptr, ETeleportType::TeleportPhysics);
		if (!Level->ContainsUprightCapsule(Link->A, Follower->GetActorLocation(), 34, 88) ||
			!Level->ContainsUprightCapsule(Link->B, Leader->GetActorLocation(), 34, 88) ||
			Level->ContainsUprightCapsule(Link->B, Follower->GetActorLocation(), 34, 88))
		{ Finish(TEXT("Corridor test endpoints are not in distinct rooms.")); return; }
		EscapeMovementDestinationRoom = Link->B;
		EscapeMovementInitialDistance = FVector::Dist2D(Follower->GetActorLocation(), Leader->GetActorLocation());
		EscapeMovementSmokeStarted = FPlatformTime::Seconds(); EscapeMovementSmokePhase = 3;
		return;
	}
	if ((EscapeMovementSmokePhase == 3 || EscapeMovementSmokePhase == 4) && Distance < EscapeMovementInitialDistance - 150 && Follower->HoldPosition && Follower->InstructionStatus.StartsWith(TEXT("Evacuating:")) &&
		Builder->CurrentLevel->ContainsUprightCapsule(EscapeMovementDestinationRoom, Follower->GetActorLocation(), 34, 88))
	{
		if (EscapeMovementSmokePhase == 4)
		{
			if (!EscapeMovementSawLiftRide || !EscapeMovementTestedOrders) { Finish(TEXT("Follower reached the destination without a verified lift ride and squad-order check.")); return; }
			if (!FParse::Param(FCommandLine::Get(), TEXT("EscapeLiftQueueSmoke"))) { Finish(FString()); return; }
			AGeneratedLevel* Level = Builder->CurrentLevel;
			const FLevelLink* Lift = Level->Layout.Links.FindByPredicate([](const FLevelLink& Candidate) { return Candidate.Kind == ELevelConnection::Lift; });
			if (!Lift) { Finish(TEXT("No lift available for the queue test.")); return; }
			const FVector Direction = (FVector(Lift->End) - FVector(Lift->Start)).GetSafeNormal2D();
			const FVector Side(-Direction.Y, Direction.X, 0);
			for (int32 Index = 1; Index < 4; ++Index)
			{
				AGeneratedCampaignPlayer* Droid = Squad[Index];
				Droid->ResetMovement();
				const FVector Offset = Index == 1 ? -Direction * 200 : -Direction * 350 + Side * (Index == 2 ? 100 : -100);
				Droid->SetActorLocation(Level->GetActorTransform().TransformPosition(FVector(Lift->Start) + Offset + FVector(0, 0, 90)), false, nullptr, ETeleportType::TeleportPhysics);
				Droid->SetActorTickEnabled(true);
				if (!Level->ContainsUprightCapsule(Lift->A, Droid->GetActorLocation(), 34, 88))
				{ Finish(TEXT("Queue test followers are not in the boarding room.")); return; }
			}
			EscapeMovementSmokeStarted = FPlatformTime::Seconds(); EscapeMovementSmokePhase = 5; return;
		}
		if (!FParse::Param(FCommandLine::Get(), TEXT("EscapeLiftSmoke"))) { Finish(FString()); return; }
		AGeneratedLevel* Level = Builder->CurrentLevel;
		const FLevelLink* Link = Level->Layout.Links.FindByPredicate([](const FLevelLink& Candidate) { return Candidate.Kind == ELevelConnection::Lift; });
		if (!Link || !Level->Layout.Rooms.IsValidIndex(Link->A) || !Level->Layout.Rooms.IsValidIndex(Link->B))
		{ Finish(TEXT("No lift available for the crossing test.")); return; }
		Level->ProgressFlags = 127;
		const FVector Direction = (FVector(Link->End) - FVector(Link->Start)).GetSafeNormal2D();
		const FVector Start = Level->GetActorTransform().TransformPosition(FVector(Link->Start) - Direction * 200 + FVector(0, 0, 90));
		const FVector End = Level->GetActorTransform().TransformPosition(FVector(Link->End) + Direction * 450 + FVector(0, 0, 90));
		Leader->ResetMovement(); Follower->ResetMovement();
		Leader->SetActorLocation(End, false, nullptr, ETeleportType::TeleportPhysics);
		Follower->SetActorLocation(Start, false, nullptr, ETeleportType::TeleportPhysics);
		if (!Level->ContainsUprightCapsule(Link->A, Follower->GetActorLocation(), 34, 88) ||
			!Level->ContainsUprightCapsule(Link->B, Leader->GetActorLocation(), 34, 88))
		{ Finish(TEXT("Lift test endpoints are not in their respective rooms.")); return; }
		EscapeMovementDestinationRoom = Link->B;
		EscapeMovementInitialDistance = FVector::Dist2D(Follower->GetActorLocation(), Leader->GetActorLocation());
		EscapeMovementSmokeStarted = FPlatformTime::Seconds(); EscapeMovementSmokePhase = 4;
		return;
	}
	if (EscapeMovementSmokePhase == 4)
	{
		for (AActor* Actor : Builder->CurrentLevel->GameplayActors)
		{
			const ALevelLiftLink* Link = Cast<ALevelLiftLink>(Actor);
			if (!Link || Link->Passenger != Follower || Link->Phase != 2 || !Link->Lift) { continue; }
			if (Follower->GetCharacterMovement()->GetMovementBase() != Link->Lift->Mesh || !Link->PassengerPath.IsValid() ||
				Link->PassengerPath->GetStatus() != EPathFollowingStatus::Paused)
			{
				Finish(FString::Printf(TEXT("Lift rider lost its physical base or paused path: base=%s platform=%s path=%s status=%d request=%u travel=%.3f."),
					*GetNameSafe(Follower->GetCharacterMovement()->GetMovementBase()), *GetNameSafe(Link->Lift->Mesh), *GetNameSafe(Link->PassengerPath.Get()),
					Link->PassengerPath.IsValid() ? int32(Link->PassengerPath->GetStatus()) : -1, Link->PassengerRequest.GetID(), Link->Lift->Travel)); return;
			}
			if (Link->Lift->Travel > 0.05f && Link->Lift->Travel < 0.95f)
			{
				EscapeMovementSawLiftRide = true;
				if (!EscapeMovementTestedOrders)
				{
					const bool Rally = Follower->Rallying;
					const FAIRequestID Request = Link->PassengerRequest;
					Follower->HoldPosition = false;
					Leader->ToggleSquadHold();
					if (Follower->HoldPosition || Follower->Rallying != Rally || Link->Passenger != Follower ||
						!Link->PassengerPath.IsValid() || Link->PassengerRequest.GetID() != Request.GetID() || Link->PassengerPath->GetStatus() != EPathFollowingStatus::Paused)
					{ Finish(TEXT("Hold command interrupted an evacuation lift ride or changed the follower's orders.")); return; }
					Follower->HoldPosition = true;
					Leader->RallySquad();
					if (!Follower->HoldPosition || Follower->Rallying != Rally || Link->Passenger != Follower ||
						!Link->PassengerPath.IsValid() || Link->PassengerRequest.GetID() != Request.GetID() || Link->PassengerPath->GetStatus() != EPathFollowingStatus::Paused)
					{ Finish(TEXT("Rally command interrupted an evacuation lift ride or changed the follower's orders.")); return; }
					EscapeMovementTestedOrders = true;
				}
			}
		}
	}
	if (EscapeMovementSmokePhase == 5)
	{
		for (int32 Index = 1; Index < 4; ++Index)
		{ if (Squad[Index]->InstructionStatus == TEXT("Evacuating: waiting for lift approach")) { EscapeMovementSawLiftQueue = true; } }
		for (AActor* Actor : Builder->CurrentLevel->GameplayActors)
		{
			const ALevelLiftLink* Link = Cast<ALevelLiftLink>(Actor);
			if (!Link || !Link->Lift) { continue; }
			if (!Link->Waiting.IsEmpty()) { EscapeMovementSawLiftQueue = true; }
			if (Link->Phase == 2)
			{
				const int32 Index = Squad.IndexOfByKey(Cast<AGeneratedCampaignPlayer>(Link->Passenger));
				if (Index < 1 || Index > 3) { continue; }
				const AGeneratedCampaignPlayer* Rider = Squad[Index];
				if (Rider->GetCharacterMovement()->GetMovementBase() != Link->Lift->Mesh || !Link->PassengerPath.IsValid() || Link->PassengerPath->GetStatus() != EPathFollowingStatus::Paused)
				{ Finish(TEXT("Queued lift rider lost its physical base or paused path.")); return; }
				if (Link->Lift->Travel > 0.05f && Link->Lift->Travel < 0.95f) { EscapeMovementQueueRideMask |= 1 << (Index - 1); }
			}
		}
		bool AllArrived = true;
		for (int32 Index = 1; Index < 4; ++Index)
		{ AllArrived &= Builder->CurrentLevel->ContainsUprightCapsule(EscapeMovementDestinationRoom, Squad[Index]->GetActorLocation(), 34, 88); }
		if (AllArrived)
		{ Finish(EscapeMovementSawLiftQueue && EscapeMovementQueueRideMask == 7 ? FString() : FString::Printf(TEXT("All followers arrived but queue=%d and ride mask=%d."), EscapeMovementSawLiftQueue, EscapeMovementQueueRideMask)); return; }
	}
	if (FPlatformTime::Seconds() - EscapeMovementSmokeStarted > (EscapeMovementSmokePhase == 5 ? 75 : 25))
	{
		if (EscapeMovementSmokePhase == 5)
		{
			for (int32 Index = 1; Index < 4; ++Index)
			{ UE_LOG(LogTemp, Display, TEXT("Queue smoke droid %d position=%s status=%s"), Index, *Squad[Index]->GetActorLocation().ToString(), *Squad[Index]->InstructionStatus); }
			for (AActor* Actor : Builder->CurrentLevel->GameplayActors)
			{
				const ALevelLiftLink* Link = Cast<ALevelLiftLink>(Actor);
				if (Link && Link->Lift) { UE_LOG(LogTemp, Display, TEXT("Queue smoke lift passenger=%s waiting=%d phase=%d travel=%.3f queue=%d rides=%d"), *GetNameSafe(Link->Passenger), Link->Waiting.Num(), Link->Phase, Link->Lift->Travel, EscapeMovementSawLiftQueue, EscapeMovementQueueRideMask); }
			}
		}
		Finish(FString::Printf(TEXT("Follower did not reach phase %d goal: %.1f -> %.1f; follower=%s leader=%s movement=%d; %s"), EscapeMovementSmokePhase, EscapeMovementInitialDistance, Distance,
			*Follower->GetActorLocation().ToString(), *Leader->GetActorLocation().ToString(), int32(Follower->GetCharacterMovement()->MovementMode), *Follower->InstructionStatus));
	}
}
#endif
