#include "GeneratedCampaign.h"
#include "GeneratedLevel.h"
#include "LevelBuilder.h"
#include "LevelMechanism.h"
#include "LevelNavigation.h"
#include "BaseInventoryComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/OverlapResult.h"
#include "NavigationSystem.h"
#include "NavLinkCustomComponent.h"
#include "Navigation/PathFollowingComponent.h"
#include "AI/NavigationSystemConfig.h"
#include "GameFramework/WorldSettings.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "HAL/PlatformProcess.h"

#if WITH_DEV_AUTOMATION_TESTS
namespace
{
	struct FGeneratedTestWorld
	{
		UWorld* World;
		FGeneratedTestWorld()
		{
			UWorld::InitializationValues Settings;
			Settings.CreateNavigation(false);
			World = UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr, true, ERHIFeatureLevel::Num, &Settings);
			GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
			UNavigationSystemConfig* Config = NewObject<UNavigationSystemConfig>(World->GetWorldSettings());
			Config->NavigationSystemClass = FSoftClassPath(ULevelNavigationSystem::StaticClass());
			Config->DefaultAgentName = TEXT("GeneratedDroid");
			FNavigationSystem::AddNavigationSystemToWorld(*World, FNavigationSystemRunMode::GameMode, Config);
			World->InitializeActorsForPlay(FURL());
			World->BeginPlay();
			World->GetWorldSettings()->NotifyBeginPlay();
			World->GetWorldSettings()->NotifyMatchStarted();
		}
		~FGeneratedTestWorld()
		{
			World->DestroyWorld(false);
			GEngine->DestroyWorldContext(World);
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGeneratedGeometryTest, "Adventure.LevelGenerator.RuntimeGeometry",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FGeneratedGeometryTest::RunTest(const FString& Parameters)
{
	FGeneratedTestWorld Context;
	ULevelModuleCatalog* Catalog = ULevelModuleCatalog::CreatePrototype(Context.World);
	FString Error;
	TArray<FLevelLayout> Mission;
	if (!TestTrue(TEXT("Approve fixture"), FLevelArchitect::ApproveMission(1, FLevelSettings(), *Catalog, Mission, Error))) { AddError(Error); return false; }
	ALevelBuilder* Builder = Context.World->SpawnActor<ALevelBuilder>();
	Builder->Catalog = Catalog;
	AGeneratedLevel* Level = Builder->BuildCandidate(Mission[0]);
	if (!TestNotNull(TEXT("Runtime geometry built"), Level)) { AddError(Builder->LastError); return false; }
	Builder->Commit(Level);
	for (const FLevelRoom& Room : Level->Layout.Rooms)
	{
		FHitResult Floor;
		const FVector Center(Room.Center);
		TestTrue(TEXT("Every room has physical floor"), Context.World->LineTraceSingleByChannel(Floor,
			Center + FVector(0, 0, 100), Center - FVector(0, 0, 50), ECC_Visibility));
		TestTrue(TEXT("Floor at declared elevation"), FMath::IsNearlyEqual(Floor.ImpactPoint.Z, double(Room.Center.Z), 0.1));
		FHitResult Ceiling;
		TestTrue(TEXT("Every room has physical ceiling"), Context.World->LineTraceSingleByChannel(Ceiling,
			Center + FVector(0, 0, 200), Center + FVector(0, 0, 350), ECC_Visibility));
	}
	for (const FLevelLink& Link : Level->Layout.Links)
	{
		if (Link.Kind != ELevelConnection::Stairs) { continue; }
		for (int32 I = 0; I < 16; ++I)
		{
			FVector Point = FMath::Lerp(FVector(Link.Start), FVector(Link.End), (I + 0.5) / 16.0);
			Point.Z = Link.Start.Z + (Link.End.Z - Link.Start.Z) * (I + 1) / 16.0;
			FHitResult Floor;
			TestTrue(TEXT("Physical stair tread exists"), Context.World->LineTraceSingleByChannel(Floor,
				Point + FVector(0, 0, 50), Point - FVector(0, 0, 50), ECC_Visibility));
			TestTrue(TEXT("Tread follows deterministic elevation"), FMath::IsNearlyEqual(Floor.ImpactPoint.Z, Point.Z, 0.1));
			TArray<FOverlapResult> Overlaps;
			TestFalse(TEXT("Pawn clearance above tread"), Context.World->OverlapMultiByChannel(Overlaps,
				Point + FVector(0, 0, 90), FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(34, 88)));
		}
	}
	for (ALevelMechanism* Mechanism : Level->Mechanisms)
	{
		TestFalse(TEXT("Mechanism refuses missing prerequisite"), Mechanism->Use(0, true, Error));
		TestTrue(TEXT("Mechanism accepts completed prerequisites"), Mechanism->Use(127, true, Error));
		if (Mechanism->bLift)
		{
			for (int32 I = 0; I < 300; ++I) { Mechanism->Tick(1.0f / 30); }
			if (Mechanism->bBlocked)
			{
				FHitResult Hit;
				FCollisionQueryParams Query(SCENE_QUERY_STAT(LiftClearanceTest), false, Mechanism);
				Context.World->SweepSingleByChannel(Hit, Mechanism->Bottom, Mechanism->Top, Mechanism->GetActorQuat(),
					ECC_WorldDynamic, FCollisionShape::MakeBox(FVector(190, 190, 10)), Query);
				if (UInstancedStaticMeshComponent* Structure = Cast<UInstancedStaticMeshComponent>(Hit.GetComponent()))
				{
					FTransform Instance;
					Structure->GetInstanceTransform(Hit.Item, Instance, true);
					AddInfo(FString::Printf(TEXT("Lift obstruction: item %d at %s, instance %s, bottom %s, top %s"),
						Hit.Item, *Hit.ImpactPoint.ToString(), *Instance.ToString(), *Mechanism->Bottom.ToString(), *Mechanism->Top.ToString()));
				}
			}
			TestTrue(TEXT("Physical platform reaches upper landing"), Mechanism->GetActorLocation().Equals(Mechanism->Top, 0.1));
			TestTrue(TEXT("Return call accepted"), Mechanism->Use(127, false, Error));
			for (int32 I = 0; I < 300; ++I) { Mechanism->Tick(1.0f / 30); }
			TestTrue(TEXT("Physical platform returns to lower landing"), Mechanism->GetActorLocation().Equals(Mechanism->Bottom, 0.1));
		}
		else
		{
			TestTrue(TEXT("Door opens"), Mechanism->bOpen);
			TestEqual(TEXT("Open door has no collision"), Mechanism->Mesh->GetCollisionEnabled(), ECollisionEnabled::NoCollision);
		}
	}
	const FLevelLayout Invalid = [&]() { FLevelLayout Copy = Mission[1]; Copy.Hash = TEXT("bad"); return Copy; }();
	AddExpectedError(TEXT("Layout checksum mismatch"), EAutomationExpectedErrorFlags::Contains, 1);
	TestNull(TEXT("Invalid replacement rejected"), Builder->BuildCandidate(Invalid));
	TestEqual(TEXT("Failed replacement preserves playable level"), Builder->CurrentLevel.Get(), Level);
	const TSharedRef<FGeneratedTestWorld> Traversal = MakeShared<FGeneratedTestWorld>();
	ALevelBuilder* TraversalBuilder = Traversal->World->SpawnActor<ALevelBuilder>();
	TraversalBuilder->Catalog = ULevelModuleCatalog::CreatePrototype(Traversal->World);
	AGeneratedLevel* TraversalLevel = TraversalBuilder->BuildCandidate(Mission[0]);
	if (!TestNotNull(TEXT("Traversal geometry"), TraversalLevel)) { return false; }
	TraversalBuilder->Commit(TraversalLevel);
	TraversalLevel->ProgressFlags = 127;
	ALevelMechanism* Lift = nullptr;
	for (ALevelMechanism* Mechanism : TraversalLevel->Mechanisms)
	{
		if (Mechanism->bLift) { Lift = Mechanism; }
		else { TestTrue(TEXT("Open traversal door"), Mechanism->Use(127, true, Error)); }
	}
	ALevelLiftLink* SmartLink = nullptr;
	for (AActor* Actor : TraversalLevel->GameplayActors) { if (ALevelLiftLink* Link = Cast<ALevelLiftLink>(Actor)) { SmartLink = Link; break; } }
	const FLevelLink* Stair = TraversalLevel->Layout.Links.FindByPredicate([](const FLevelLink& Link) { return Link.Kind == ELevelConnection::Stairs; });
	if (!TestNotNull(TEXT("Rideable lift"), Lift) || !TestNotNull(TEXT("Lift navigation link"), SmartLink) || !TestNotNull(TEXT("Traversal stairs"), Stair)) { return false; }
	AGeneratedCampaignController* PC = Traversal->World->SpawnActor<AGeneratedCampaignController>();
	AGeneratedCampaignPlayer* Rider = Traversal->World->SpawnActor<AGeneratedCampaignPlayer>();
	if (!TestNotNull(TEXT("Traversal controller"), PC) || !TestNotNull(TEXT("Traversal pawn"), Rider)) { return false; }
	PC->SetAsLocalPlayerController();
	PC->Possess(Rider);
	const FVector StairDirection = (FVector(Stair->End) - FVector(Stair->Start)).GetSafeNormal2D();
	Rider->SetActorLocation(FVector(Stair->Start) - StairDirection * 100 + FVector(0, 0, 90), false, nullptr, ETeleportType::TeleportPhysics);
	const FVector StairGoal = FVector(Stair->End) + StairDirection * 100 + FVector(0, 0, 90);
	const FLevelLink& LiftRecord = TraversalLevel->Layout.Links[Lift->StableId];
	const FVector Direction = (FVector(LiftRecord.End) - FVector(LiftRecord.Start)).GetSafeNormal2D();
	const FVector Exit = FVector(LiftRecord.End) + Direction * 100 + FVector(0, 0, 90);
	const FVector Lower = Lift->Bottom - Direction * 300 + FVector(0, 0, 100);
	const FVector Upper = Lift->Top + Direction * 300 + FVector(0, 0, 100);
	struct FTraversalState
	{
		int32 Phase = 0, Ticks = 0;
		AGeneratedLevelEnemy* First = nullptr;
		AGeneratedLevelEnemy* Second = nullptr;
	};
	const auto State = MakeShared<FTraversalState>();
	// Actor ticks require successive engine frames, not repeated ticks in one frame.
	FAutomationTestFramework::Get().EnqueueLatentCommand(MakeShared<FFunctionLatentCommand>([this, Traversal, State, PC, Rider, Lift, SmartLink, StairGoal, Exit, Direction, Lower, Upper]() -> bool
	{
		if (State->Phase == 0 || State->Phase == 3)
		{
			const FVector Goal = State->Phase == 0 ? StairGoal : Exit;
			Rider->AddMovementInput((Goal - Rider->GetActorLocation()).GetSafeNormal2D());
		}
		if (State->Phase == 5)
		{
			const double Progress = FVector::DotProduct(State->First->GetActorLocation() - Lift->Top, Direction);
			if (Progress >= 250 && Progress < 800 && State->First->GetActorLocation().Z > Lift->Top.Z + 75) { State->First->AddMovementInput(Direction); }
		}
		Traversal->World->Tick(LEVELTICK_All, 1.0f / 60);
		++State->Ticks;
		FString Error;
		if (State->Phase == 0 || State->Phase == 3)
		{
			const FVector Goal = State->Phase == 0 ? StairGoal : Exit;
			if (FVector::DistSquared2D(Rider->GetActorLocation(), Goal) > 900)
			{
				if (State->Ticks < 600) { return false; }
				AddError(FString::Printf(TEXT("Character traversal timed out: %s -> %s"), *Rider->GetActorLocation().ToString(), *Goal.ToString()));
				return true;
			}
			if (!TestTrue(TEXT("Character reaches declared upper floor"), FMath::IsNearlyEqual(Rider->GetActorLocation().Z, Goal.Z, 3.0))) { return true; }
			Rider->ResetMovement();
			if (State->Phase == 0)
			{
				Rider->SetBase(nullptr);
				Rider->SetActorLocation(Lift->Bottom + FVector(0, 0, 100), false, nullptr, ETeleportType::TeleportPhysics);
			}
			else if (!TestTrue(TEXT("Unoccupied lift returns safely"), Lift->Use(127, false, Error))) { return true; }
			++State->Phase; State->Ticks = 0;
		}
		else if (State->Phase == 1 && State->Ticks >= 30)
		{
			if (!TestTrue(TEXT("Character boards physical platform"), Rider->GetCharacterMovement()->GetMovementBase() == Lift->Mesh) ||
				!TestTrue(TEXT("Occupied lift accepts upper call"), Lift->Use(127, true, Error))) { return true; }
			++State->Phase; State->Ticks = 0;
		}
		else if (State->Phase == 2 && State->Ticks >= 300)
		{
			if (!TestTrue(TEXT("Character rides to upper landing"), FMath::IsNearlyEqual(Rider->GetActorLocation().Z, Lift->Top.Z + 100, 3.0))) { return true; }
			++State->Phase; State->Ticks = 0;
		}
		else if (State->Phase == 4 && State->Ticks >= 300)
		{
			if (!TestTrue(TEXT("Passenger remains on upper landing"), FMath::IsNearlyEqual(Rider->GetActorLocation().Z, Exit.Z, 3.0))) { return true; }
			Rider->Destroy(); PC->Destroy();
			State->First = Traversal->World->SpawnActor<AGeneratedLevelEnemy>(Lower, FRotator::ZeroRotator);
			State->Second = Traversal->World->SpawnActor<AGeneratedLevelEnemy>(Lower - Direction * 120, FRotator::ZeroRotator);
			if (!TestNotNull(TEXT("First lift agent"), State->First) || !TestNotNull(TEXT("Queued lift agent"), State->Second)) { return true; }
			State->First->SetActorTickEnabled(false); State->Second->SetActorTickEnabled(false);
			UPathFollowingComponent* FirstPath = State->First->GetController() ? State->First->GetController()->FindComponentByClass<UPathFollowingComponent>() : nullptr;
			UPathFollowingComponent* SecondPath = State->Second->GetController() ? State->Second->GetController()->FindComponentByClass<UPathFollowingComponent>() : nullptr;
			if (!TestNotNull(TEXT("First agent path following"), FirstPath) || !TestNotNull(TEXT("Second agent path following"), SecondPath)) { return true; }
			TestTrue(TEXT("First agent boarding accepted"), SmartLink->GetSmartLinkComp()->OnLinkMoveStarted(FirstPath, Upper - FVector(0, 0, 90)));
			TestTrue(TEXT("Concurrent agent queued"), SmartLink->GetSmartLinkComp()->OnLinkMoveStarted(SecondPath, Upper - FVector(0, 0, 90)));
			++State->Phase; State->Ticks = 0;
		}
		else if (State->Phase == 5 && (State->Ticks >= 1800 ||
			(FVector::DistSquared2D(State->Second->GetActorLocation(), Upper) < 2500 &&
				FMath::IsNearlyEqual(State->Second->GetActorLocation().Z, Upper.Z, 3.0) && SmartLink->IsSmartLinkEnabled())))
		{
			if (State->Ticks >= 1800)
			{
				AddInfo(FString::Printf(TEXT("Lift traversal: first %s, second %s, target %s, travel %f"),
					*State->First->GetActorLocation().ToString(), *State->Second->GetActorLocation().ToString(), *Upper.ToString(), Lift->Travel));
			}
			TestTrue(TEXT("First agent rides and exits"), State->First->GetActorLocation().Z > Lift->Top.Z + 75);
			TestTrue(TEXT("Queued agent rides rather than crossing empty shaft"), FVector::DistSquared2D(State->Second->GetActorLocation(), Upper) < 2500 &&
				FMath::IsNearlyEqual(State->Second->GetActorLocation().Z, Upper.Z, 3.0));
			TestTrue(TEXT("Lift link available after both passengers"), SmartLink->IsSmartLinkEnabled());
			return true;
		}
		return false;
	}));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGeneratedGameplayTest, "Adventure.LevelGenerator.RuntimeGameplay",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FGeneratedGameplayTest::RunTest(const FString& Parameters)
{
	FGeneratedTestWorld Context;
	AGeneratedCampaignGameMode* Mode = Context.World->SpawnActor<AGeneratedCampaignGameMode>();
	Mode->SaveSlot = TEXT("GenerationAutomation_") + FGuid::NewGuid().ToString(EGuidFormats::Digits);
	ON_SCOPE_EXIT
	{
		UGameplayStatics::DeleteGameInSlot(Mode->SaveSlot + TEXT(".A"), 0);
		UGameplayStatics::DeleteGameInSlot(Mode->SaveSlot + TEXT(".B"), 0);
	};
	Mode->Catalog = ULevelModuleCatalog::CreatePrototype(Mode);
	Mode->Builder = Context.World->SpawnActor<ALevelBuilder>();
	Mode->Builder->Catalog = Mode->Catalog;
	FString Error;
	if (!TestTrue(TEXT("Approve campaign fixture"), FLevelArchitect::ApproveMission(1, Mode->Settings, *Mode->Catalog, Mode->Approved, Error))) { AddError(Error); return false; }
	AGeneratedLevel* Level = Mode->Builder->BuildCandidate(Mode->Approved[0]);
	if (!TestNotNull(TEXT("Construct base"), Level)) { return false; }
	if (!TestTrue(TEXT("Population wired"), Mode->Populate(Level))) { AddError(Mode->LastError); return false; }
	Mode->Builder->Commit(Level);
	AGeneratedCampaignController* PC = Context.World->SpawnActor<AGeneratedCampaignController>();
	AGeneratedCampaignPlayer* Pawn = Context.World->SpawnActor<AGeneratedCampaignPlayer>(FVector(0, 0, 90), FRotator::ZeroRotator);
	if (!TestNotNull(TEXT("Playable pawn spawned"), Pawn)) { return false; }
	PC->SetAsLocalPlayerController();
	PC->Possess(Pawn);
	PC->Inventory->InitInventory(64);
	AGeneratedLevelControl* Keycard = nullptr;
	for (AActor* Actor : Level->GameplayActors)
	{
		AGeneratedLevelControl* Control = Cast<AGeneratedLevelControl>(Actor);
		if (Control && !Control->Mechanism && Control->Placement.Kind == ELevelFeature::Keycard) { Keycard = Control; break; }
	}
	if (!TestNotNull(TEXT("Usable keycard"), Keycard)) { return false; }
	const FVector RoomCenter(Level->Layout.Rooms[Keycard->Placement.Room].Center);
	Pawn->SetActorLocation(RoomCenter + (Keycard->GetActorLocation() - RoomCenter).GetSafeNormal2D() * 100 + FVector(0, 0, 90), false, nullptr, ETeleportType::TeleportPhysics);
	const FRotator Aim = (Keycard->GetActorLocation() - Pawn->Camera->GetComponentLocation()).Rotation();
	PC->SetControlRotation(Aim); Pawn->Camera->SetWorldRotation(Aim);
	UInputComponent* Input = NewObject<UInputComponent>(Pawn);
	Pawn->SetupPlayerInputComponent(Input);
	FInputKeyBinding* Use = Input->KeyBindings.FindByPredicate([](const FInputKeyBinding& Binding) { return Binding.Chord.Key == EKeys::E && Binding.KeyEvent == IE_Pressed; });
	if (!TestNotNull(TEXT("Use input binding"), Use)) { return false; }
	Use->KeyDelegate.Execute(EKeys::E);
	TestTrue(TEXT("Bound use action traces and collects keycard"), Keycard->bWasUsed && (Level->ProgressFlags & 1) != 0);
	Pawn->SetActorLocation(FVector(0, 0, 90), false, nullptr, ETeleportType::TeleportPhysics);
	PC->SetControlRotation(FRotator::ZeroRotator);
	for (AActor* Actor : Level->GameplayActors)
	{
		AGeneratedLevelControl* Control = Cast<AGeneratedLevelControl>(Actor);
		if (!Control || Control->Mechanism || Control->bWasUsed || Control->Placement.Kind == ELevelFeature::Exit) { continue; }
		TestTrue(TEXT("Validated puzzle can be activated"), Control->OnActorUsed_Implementation(PC));
	}
	TestEqual(TEXT("All puzzle circuit and objective states reached"), Level->ProgressFlags, 127);
	AGeneratedLevelLoot* Loot = nullptr;
	AGeneratedLevelEnemy* Enemy = nullptr;
	for (AActor* Actor : Level->GameplayActors)
	{
		if (!Loot) { Loot = Cast<AGeneratedLevelLoot>(Actor); }
		if (!Enemy) { Enemy = Cast<AGeneratedLevelEnemy>(Actor); }
	}
	if (!TestNotNull(TEXT("Loot archetype present"), Loot) || !TestNotNull(TEXT("Enemy archetype present"), Enemy)) { return false; }
	TestTrue(TEXT("Inventory pickup succeeds"), Loot->OnActorUsed_Implementation(PC));
	TestFalse(TEXT("Duplicate pickup rejected"), Loot->OnActorUsed_Implementation(PC));
	TestEqual(TEXT("One inventory reward"), PC->Inventory->GetInventoryItemCount(), 1);
	const float InitialHealth = Enemy->Health;
	UGameplayStatics::ApplyDamage(Enemy, 10, PC, Pawn, nullptr);
	TestEqual(TEXT("Enemy damage applied"), Enemy->Health, InitialHealth - 10);
	UGameplayStatics::ApplyDamage(Enemy, 100, PC, Pawn, nullptr);
	TestEqual(TEXT("Enemy dies"), Enemy->Health, 0.0f);
	TestFalse(TEXT("Dead enemy cannot obstruct progression"), Enemy->GetActorEnableCollision());
	Pawn->Health = 73;
	TestTrue(TEXT("Checkpoint persisted and verified"), Mode->SaveCampaign());
	PC->Inventory->InitInventory(64);
	Pawn->Health = 19;
	TestTrue(TEXT("Restore accepted"), Mode->LoadCampaign());
	AGeneratedLevel* Restored = Mode->Builder->CurrentLevel;
	TestEqual(TEXT("Same base hash after restoring"), Restored->Layout.Hash, Mode->Approved[0].Hash);
	TestEqual(TEXT("Puzzle states restored"), Restored->ProgressFlags, 127);
	int32 Collected = 0, Dead = 0;
	for (AActor* Actor : Restored->GameplayActors)
	{
		if (const AGeneratedLevelLoot* Item = Cast<AGeneratedLevelLoot>(Actor)) { Collected += Item->bWasUsed; }
		if (const AGeneratedLevelEnemy* Target = Cast<AGeneratedLevelEnemy>(Actor)) { Dead += Target->Health == 0; }
	}
	TestEqual(TEXT("Collected pickup stays consumed"), Collected, 1);
	TestEqual(TEXT("Dead enemy stays dead"), Dead, 1);
	auto FinishLoading = [&]()
	{
		for (int32 I = 0; I < 3000 && Mode->IsLoading(); ++I)
		{
			Context.World->Tick(LEVELTICK_All, 1.0f / 60);
			Mode->Tick(1.0f / 60);
			FPlatformProcess::SleepNoStats(0.001f);
		}
		return TestFalse(TEXT("Navigation and player restore complete"), Mode->IsLoading());
	};
	if (!FinishLoading()) { return false; }
	TestEqual(TEXT("Player inventory restored after readiness"), PC->Inventory->GetInventoryItemCount(), 1);
	TestEqual(TEXT("Player health restored after readiness"), Pawn->Health, 73.0f);
	for (int32 Base = 1; Base <= 11; ++Base)
	{
		for (AActor* Actor : Mode->Builder->CurrentLevel->GameplayActors)
		{
			AGeneratedLevelControl* Control = Cast<AGeneratedLevelControl>(Actor);
			if (Control && !Control->Mechanism && !Control->bWasUsed && Control->Placement.Kind != ELevelFeature::Exit)
			{
				TestTrue(TEXT("Campaign prerequisites remain playable"), Control->OnActorUsed_Implementation(PC));
			}
		}
		if (!TestTrue(TEXT("Completed base advances with verified checkpoint"), Mode->AdvanceBase())) { AddError(Mode->LastError); return false; }
		if (!FinishLoading()) { return false; }
		TestEqual(TEXT("Base numbering advances correctly"), Mode->Builder->CurrentLevel->Layout.Recipe.Base, Base == 11 ? 1 : Base + 1);
		TestEqual(TEXT("Mission advances only after base eleven"), Mode->Builder->CurrentLevel->Layout.Recipe.Mission, Base == 11 ? 2 : 1);
		TestEqual(TEXT("Inventory carried across each base"), PC->Inventory->GetInventoryItemCount(), 1);
		TestEqual(TEXT("Player health carried across each base"), Pawn->Health, 73.0f);
		TestEqual(TEXT("New-base puzzle state resets"), Mode->Builder->CurrentLevel->ProgressFlags, 0);
	}
	return true;
}
#endif
