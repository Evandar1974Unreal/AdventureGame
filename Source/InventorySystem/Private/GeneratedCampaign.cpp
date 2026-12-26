#include "GeneratedCampaign.h"
#include "GeneratedLevel.h"
#include "LevelBuilder.h"
#include "LevelMechanism.h"
#include "BaseInventoryComponent.h"
#include "NavigationSystem.h"
#include "LevelNavigation.h"
#include "Components/StaticMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "JsonObjectConverter.h"
#include "UObject/TextProperty.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	FString SaveDigest(UGeneratedCampaignSave& Save, FString& Error)
	{
		const FString Previous = Save.Checksum;
		Save.Checksum.Empty();
		FString Canonical;
		const FJsonObjectConverter::CustomExportCallback ExportState = FJsonObjectConverter::CustomExportCallback::CreateLambda(
			[](FProperty* Property, const void* Value) -> TSharedPtr<FJsonValue>
			{
				if (const FNumericProperty* Number = CastField<FNumericProperty>(Property); Number && Number->IsFloatingPoint())
				{
					const double Numeric = Number->GetFloatingPointPropertyValue(Value);
					// Unreal omits signed-zero defaults when saving.
					return MakeShared<FJsonValueNumber>(Numeric == 0 ? 0.0 : Numeric);
				}
				if (const FTextProperty* Text = CastField<FTextProperty>(Property))
				{
					return MakeShared<FJsonValueString>(Text->GetPropertyValue(Value).BuildSourceString());
				}
				return nullptr;
			});
		const bool Success = FJsonObjectConverter::UStructToJsonObjectString(Save.GetClass(), &Save, Canonical, 0, 0, 0, &ExportState, false);
		Save.Checksum = Previous;
		if (!Success) { Error = TEXT("Cannot serialize campaign save."); return FString(); }
		return FLevelArchitect::Digest(Canonical);
	}
}

bool UGeneratedCampaignSave::Seal(FString& Error)
{
	Checksum = SaveDigest(*this, Error);
	return !Checksum.IsEmpty();
}

bool UGeneratedCampaignSave::Validate(FString& Error)
{
	int32 Seed = 0;
	if (Schema != 1 || Sequence < 1 || Flags < 0 || Flags > 127 || !Recipe.GetSeed(Seed, Error) ||
		LayoutHash.Len() != 40 || !PlayerTransform.IsValid() || ViewRotation.ContainsNaN() ||
		!FMath::IsFinite(Health) || Health <= 0 || Health > 100 || Inventory.Num() != 64)
	{
		Error = TEXT("Unsupported or invalid campaign save schema/state.");
		return false;
	}
	TSet<int32> Ids;
	for (const FGeneratedEntitySave& Entity : Entities)
	{
		const int32 Id = Entity.Type * 10000 + Entity.Id;
		if (Entity.Type < 0 || Entity.Type > 3 || Entity.Id < 0 || Entity.Id >= 10000 || Ids.Contains(Id) ||
			!Entity.Transform.IsValid() || !FMath::IsFinite(Entity.Health) || Entity.Health < 0 || Entity.Health > 100 ||
			!FMath::IsFinite(Entity.Travel) || Entity.Travel < 0 || Entity.Travel > 1 ||
			!FMath::IsFinite(Entity.Target) || Entity.Target < 0 || Entity.Target > 1)
		{
			Error = TEXT("Invalid or duplicate saved entity.");
			return false;
		}
		Ids.Add(Id);
	}
	for (const F_InventoryItem& Item : Inventory)
	{
		if (!Item.ID.IsNone() && (!Item.Icon || Item.Amount < 1 || Item.Amount > Item.MaxStackSize))
		{
			Error = TEXT("Saved inventory metadata is missing or invalid.");
			return false;
		}
	}
	const FString Digest = SaveDigest(*this, Error);
	if (Digest.IsEmpty() || Checksum != Digest)
	{
		Error = TEXT("Campaign save checksum failed. The previous save has not been overwritten.");
		return false;
	}
	return true;
}

AGeneratedCampaignGameMode::AGeneratedCampaignGameMode()
{
	PrimaryActorTick.bCanEverTick = true;
	DefaultPawnClass = AGeneratedCampaignPlayer::StaticClass();
	PlayerControllerClass = AGeneratedCampaignController::StaticClass();
	HUDClass = AGeneratedCampaignHUD::StaticClass();
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Floor(TEXT("/Game/StarterBundle/ModularScifiHallways/Meshes/SM_Hall_Floor_Main.SM_Hall_Floor_Main"));
	DefaultFloor = Floor.Object;
}

AGeneratedCampaignController* AGeneratedCampaignGameMode::PlayerController() const
{
	return Cast<AGeneratedCampaignController>(UGameplayStatics::GetPlayerController(this, 0));
}

void AGeneratedCampaignGameMode::Report(const FString& Error)
{
	LastError = Error;
	if (AGeneratedCampaignController* PC = PlayerController()) { PC->Message(Error, true); }
	else { UE_LOG(LogTemp, Error, TEXT("Generated campaign: %s"), *Error); }
}

FTransform AGeneratedCampaignGameMode::Entrance(const AGeneratedLevel& Level) const
{
	return FTransform(FRotator::ZeroRotator, Level.GetActorTransform().TransformPosition(FVector(Level.Layout.Rooms[0].Center) + FVector(0, 0, 90)));
}

void AGeneratedCampaignGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);
	const FString Slot = UGameplayStatics::ParseOption(Options, TEXT("CampaignSlot"));
	if (!Slot.IsEmpty()) { SaveSlot = Slot; }
	bool ValidSlot = !SaveSlot.IsEmpty() && SaveSlot.Len() <= 80;
	for (TCHAR C : SaveSlot) { ValidSlot &= FChar::IsAlnum(C) || C == TEXT('_'); }
	if (!ValidSlot)
	{
		ErrorMessage = TEXT("CampaignSlot must contain 1-80 letters, digits, or underscores.");
	}
}

void AGeneratedCampaignGameMode::StartPlay()
{
	Super::StartPlay();
	if (GetNetMode() != NM_Standalone)
	{
		Report(TEXT("Generated campaign is standalone-first. Multiplayer gameplay is not implemented."));
		return;
	}
	FActorSpawnParameters Parameters;
	Parameters.Owner = this;
	Builder = GetWorld()->SpawnActor<ALevelBuilder>(Parameters);
	if (!Builder) { Report(TEXT("Cannot create level builder.")); return; }
	if (!Catalog) { Catalog = ULevelModuleCatalog::CreateSciFi(this, DefaultFloor); }
	if (!Catalog) { Report(TEXT("The calibrated sci-fi floor kit is missing or incompatible.")); return; }
	Builder->Catalog = Catalog;
	Builder->Settings = Settings;
	if (UGameplayStatics::DoesSaveGameExist(SaveSlot + TEXT(".A"), 0) || UGameplayStatics::DoesSaveGameExist(SaveSlot + TEXT(".B"), 0))
	{
		LoadCampaign();
		return;
	}
	if (!FLevelArchitect::ApproveMission(1, Settings, *Catalog, Approved, LastError)) { Report(LastError); return; }
	AGeneratedLevel* Level = Builder->BuildCandidate(Approved[0]);
	if (!Level) { Report(Builder->LastError); return; }
	if (!Populate(Level)) { Level->Destroy(); Report(LastError); return; }
	Builder->Commit(Level);
	AwaitingNavigation = true;
}

void AGeneratedCampaignGameMode::RestartPlayer(AController* Controller)
{
	if (!Builder || !Builder->CurrentLevel || AwaitingNavigation) { return; }
	RestartPlayerAtTransform(Controller, Entrance(*Builder->CurrentLevel));
}

void AGeneratedCampaignGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!AwaitingNavigation || !Builder || !Builder->CurrentLevel) { return; }
	NavigationWait += DeltaSeconds;
	UNavigationSystemV1* Navigation = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	if (!Navigation || !Navigation->GetDefaultNavDataInstance(FNavigationSystem::DontCreate) || Navigation->IsNavigationBuildInProgress())
	{
		if (NavigationWait > 60)
		{
			AwaitingNavigation = false;
			Report(TEXT("Navigation initialization timed out. Use the generated navigation system in World Settings."));
		}
		return;
	}
	AwaitingNavigation = false;
	NavigationWait = 0;
	AGeneratedCampaignController* PC = PlayerController();
	if (!PC) { Report(TEXT("No campaign player controller.")); return; }
	if (!PC->GetPawn()) { RestartPlayer(PC); }
	AGeneratedCampaignPlayer* Pawn = Cast<AGeneratedCampaignPlayer>(PC->GetPawn());
	if (!Pawn) { Report(TEXT("Cannot create campaign pawn.")); return; }
	if (PendingRestore)
	{
		Pawn->SetActorTransform(PendingRestore->PlayerTransform, false, nullptr, ETeleportType::TeleportPhysics);
		Pawn->Health = PendingRestore->Health;
		Pawn->ResetMovement();
		PC->SetControlRotation(PendingRestore->ViewRotation);
		PC->Inventory->Inventory = PendingRestore->Inventory;
		Pawn->EnableInput(PC);
		PC->Message(TEXT("Campaign restored."));
		PendingRestore = nullptr;
	}
	else
	{
		if (!SaveCampaign()) { return; }
		PC->Message(TEXT("Base ready. Find the keycard, then the switch, power control, objective and exit."));
	}
}

bool AGeneratedCampaignGameMode::Populate(AGeneratedLevel* Level)
{
	FActorSpawnParameters Parameters;
	Parameters.Owner = Level;
	Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	auto Control = [&](const FVector& Location, ALevelMechanism* Mechanism, bool Upper) -> AGeneratedLevelControl*
	{
		AGeneratedLevelControl* Actor = GetWorld()->SpawnActor<AGeneratedLevelControl>(Location, FRotator::ZeroRotator, Parameters);
		if (Actor)
		{
			Actor->Level = Level; Actor->Mechanism = Mechanism; Actor->UpperCall = Upper;
			Actor->ActorName = Mechanism && Mechanism->bLift ? TEXT("Lift terminal") : TEXT("Door terminal");
			Level->GameplayActors.Add(Actor);
		}
		return Actor;
	};
	for (const FLevelPlacement& P : Level->Layout.Placements)
	{
		if (P.Kind == ELevelFeature::Enemy)
		{
			AGeneratedLevelEnemy* Enemy = GetWorld()->SpawnActor<AGeneratedLevelEnemy>(Level->PlacementLocation(P), FRotator::ZeroRotator, Parameters);
			if (!Enemy) { LastError = TEXT("Cannot spawn encounter."); return false; }
			Enemy->StableId = P.Id; Enemy->Health = 30 + P.Variant * 10; Enemy->Home = Enemy->GetActorLocation();
			Level->GameplayActors.Add(Enemy);
		}
		else if (P.Kind == ELevelFeature::Loot)
		{
			AGeneratedLevelLoot* Loot = GetWorld()->SpawnActor<AGeneratedLevelLoot>(Level->PlacementLocation(P), FRotator::ZeroRotator, Parameters);
			if (!Loot) { LastError = TEXT("Cannot spawn pickup."); return false; }
			Loot->StableId = P.Id; Loot->Configure(P.Variant);
			Level->GameplayActors.Add(Loot);
		}
		else
		{
			AGeneratedLevelControl* Actor = Control(Level->PlacementLocation(P), nullptr, false);
			if (!Actor) { LastError = TEXT("Cannot spawn puzzle/objective control."); return false; }
			Actor->Placement = P;
			switch (P.Kind)
			{
			case ELevelFeature::Keycard: Actor->ActorName = TEXT("Keycard"); break;
			case ELevelFeature::Switch: Actor->ActorName = TEXT("Security switch"); break;
			case ELevelFeature::Power:
				Actor->ActorName = P.Variant == 0 ? TEXT("Route source to relay") : P.Variant == 1 ? TEXT("Route relay to security") : TEXT("Route security to lifts");
				break;
			case ELevelFeature::Objective: Actor->ActorName = TEXT("Base objective"); break;
			case ELevelFeature::Exit: Actor->ActorName = TEXT("Exit"); break;
			default: break;
			}
		}
	}
	for (ALevelMechanism* Mechanism : Level->Mechanisms)
	{
		const FLevelLink& Link = Level->Layout.Links[Mechanism->StableId];
		const FVector A = Level->GetActorTransform().TransformPosition(FVector(Link.Start));
		const FVector B = Level->GetActorTransform().TransformPosition(FVector(Link.End));
		const FVector D = FVector(B.X - A.X, B.Y - A.Y, 0).GetSafeNormal();
		const FVector Side(-D.Y, D.X, 0);
		if (!Mechanism->bLift)
		{
			if (!Control(A - D * 100 + Side * 240 + FVector(0, 0, 60), Mechanism, false) ||
				!Control(A + D * 140 + Side * 140 + FVector(0, 0, 60), Mechanism, false))
			{
				LastError = TEXT("Cannot spawn door terminals."); return false;
			}
		}
		else
		{
			const double Walk = (FVector::Dist2D(A, B) - 400) * 0.5;
			if (!Control(A + D * (Walk - 100) + Side * 140 + FVector(0, 0, 60), Mechanism, false) ||
				!Control(B - D * (Walk - 100) + Side * 140 + FVector(0, 0, 60), Mechanism, true))
			{
				LastError = TEXT("Cannot spawn lift landing terminals."); return false;
			}
			AGeneratedLevelControl* Platform = Control(Mechanism->Bottom + Side * 150 + FVector(0, 0, 70), Mechanism, true);
			if (!Platform) { LastError = TEXT("Cannot spawn platform terminal."); return false; }
			Platform->AttachToActor(Mechanism, FAttachmentTransformRules::KeepWorldTransform);
			Platform->SetActorScale3D(FVector(0.5));
			Platform->TravelControl = true;
		}
	}
	return true;
}

UGeneratedCampaignSave* AGeneratedCampaignGameMode::Snapshot(AGeneratedLevel* Level, bool AtEntrance)
{
	AGeneratedCampaignController* PC = PlayerController();
	AGeneratedCampaignPlayer* Pawn = PC ? Cast<AGeneratedCampaignPlayer>(PC->GetPawn()) : nullptr;
	if (!PC || !Pawn || Pawn->Health <= 0)
	{
		LastError = TEXT("Cannot checkpoint without a living campaign pawn.");
		return nullptr;
	}
	UGeneratedCampaignSave* Save = NewObject<UGeneratedCampaignSave>(this);
	Save->Recipe = Level->Layout.Recipe; Save->LayoutHash = Level->Layout.Hash; Save->Flags = Level->ProgressFlags;
	Save->Inventory = PC->Inventory->Inventory; Save->Health = Pawn->Health;
	Save->PlayerTransform = AtEntrance ? Entrance(*Level) : Pawn->GetActorTransform();
	Save->ViewRotation = AtEntrance ? FRotator::ZeroRotator : PC->GetControlRotation();
	bool Safe = false;
	const FVector Local = Level->GetActorTransform().InverseTransformPosition(Save->PlayerTransform.GetLocation());
	for (const FLevelRoom& Room : Level->Layout.Rooms)
	{
		Safe |= FMath::Abs(Local.X - Room.Center.X) < Room.HalfSize.X - 100 &&
			FMath::Abs(Local.Y - Room.Center.Y) < Room.HalfSize.Y - 100 &&
			FMath::Abs(Local.Z - Room.Center.Z - 90) < 10 &&
			(Level->ProgressFlags & Room.RequiredFlags) == Room.RequiredFlags;
	}
	if (!Safe) { LastError = TEXT("Checkpoint inside a room, standing on its floor, away from doorways and lifts."); return nullptr; }
	for (AActor* Actor : Level->GameplayActors)
	{
		FGeneratedEntitySave Entity;
		Entity.Transform = Actor->GetActorTransform();
		if (AGeneratedLevelControl* Control = Cast<AGeneratedLevelControl>(Actor))
		{
			if (Control->Mechanism) { continue; }
			Entity.Type = 0; Entity.Id = Control->Placement.Id; Entity.Used = Control->bWasUsed;
		}
		else if (AGeneratedLevelLoot* Loot = Cast<AGeneratedLevelLoot>(Actor))
		{
			Entity.Type = 1; Entity.Id = Loot->StableId; Entity.Used = Loot->bWasUsed;
		}
		else if (AGeneratedLevelEnemy* Enemy = Cast<AGeneratedLevelEnemy>(Actor))
		{
			Entity.Type = 2; Entity.Id = Enemy->StableId; Entity.Health = Enemy->Health;
		}
		else { continue; }
		Save->Entities.Add(Entity);
	}
	for (ALevelMechanism* Mechanism : Level->Mechanisms)
	{
		FGeneratedEntitySave Entity;
		Entity.Type = 3; Entity.Id = Mechanism->StableId; Entity.Used = Mechanism->bOpen;
		Entity.Travel = Mechanism->Travel; Entity.Target = Mechanism->Target; Entity.Transform = Mechanism->GetActorTransform();
		Save->Entities.Add(Entity);
	}
	return Save;
}

bool AGeneratedCampaignGameMode::WriteSave(UGeneratedCampaignSave* Save)
{
	if (!Save || SaveSequence == MAX_int32) { LastError = TEXT("Invalid checkpoint or save sequence overflow."); return false; }
	Save->Sequence = SaveSequence + 1;
	if (!Save->Seal(LastError) || !Save->Validate(LastError)) { return false; }
	const FString Slot = SaveSlot + (Save->Sequence % 2 ? TEXT(".A") : TEXT(".B"));
	if (UGameplayStatics::DoesSaveGameExist(Slot, 0))
	{
		UGeneratedCampaignSave* Existing = Cast<UGeneratedCampaignSave>(UGameplayStatics::LoadGameFromSlot(Slot, 0));
		if (!Existing || !Existing->Validate(LastError) || Existing->Sequence > SaveSequence)
		{
			LastError = TEXT("Checkpoint changed externally or is incompatible; refusing to overwrite it.");
			return false;
		}
	}
	if (!UGameplayStatics::SaveGameToSlot(Save, Slot, 0)) { LastError = TEXT("Checkpoint write failed; the previous slot is retained."); return false; }
	UGeneratedCampaignSave* ReadBack = Cast<UGeneratedCampaignSave>(UGameplayStatics::LoadGameFromSlot(Slot, 0));
	if (!ReadBack || !ReadBack->Validate(LastError) || ReadBack->Checksum != Save->Checksum)
	{
		LastError = TEXT("Checkpoint verification failed; the previous slot is retained.");
		return false;
	}
	SaveSequence = Save->Sequence;
	return true;
}

bool AGeneratedCampaignGameMode::SaveCampaign()
{
	if (!Builder || !Builder->CurrentLevel || AwaitingNavigation) { Report(TEXT("Level is not ready for checkpointing.")); return false; }
	UGeneratedCampaignSave* Save = Snapshot(Builder->CurrentLevel, false);
	if (!Save || !WriteSave(Save)) { Report(LastError); return false; }
	if (AGeneratedCampaignController* PC = PlayerController()) { PC->Message(TEXT("Checkpoint saved and verified.")); }
	LastError.Empty();
	return true;
}

bool AGeneratedCampaignGameMode::RestoreEntities(AGeneratedLevel* Level, const UGeneratedCampaignSave& Save)
{
	int32 Expected = Level->Layout.Placements.Num() + Level->Mechanisms.Num();
	if (Save.Entities.Num() != Expected) { LastError = TEXT("Saved entity inventory does not match generated level."); return false; }
	int32 Flags = 0;
	for (AActor* Actor : Level->GameplayActors)
	{
		int32 Type, Id;
		if (AGeneratedLevelControl* Control = Cast<AGeneratedLevelControl>(Actor))
		{
			if (Control->Mechanism) { continue; }
			Type = 0; Id = Control->Placement.Id;
		}
		else if (AGeneratedLevelLoot* Loot = Cast<AGeneratedLevelLoot>(Actor)) { Type = 1; Id = Loot->StableId; }
		else if (AGeneratedLevelEnemy* Enemy = Cast<AGeneratedLevelEnemy>(Actor)) { Type = 2; Id = Enemy->StableId; }
		else { continue; }
		const FGeneratedEntitySave* Entity = Save.Entities.FindByPredicate([Type, Id](const FGeneratedEntitySave& E) { return E.Type == Type && E.Id == Id; });
		if (!Entity) { LastError = TEXT("Missing saved entity ID."); return false; }
		if (AGeneratedLevelControl* Control = Cast<AGeneratedLevelControl>(Actor))
		{
			if (Entity->Used && (Save.Flags & Control->Placement.RequiredFlags) != Control->Placement.RequiredFlags)
			{
				LastError = TEXT("Saved puzzle control violates its prerequisites."); return false;
			}
			Control->bWasUsed = Entity->Used;
			if (Entity->Used) { Flags |= Control->Placement.GrantsFlags; }
			if (Entity->Used && Control->Placement.Kind == ELevelFeature::Keycard)
			{
				Control->SetActorHiddenInGame(true); Control->SetActorEnableCollision(false);
			}
		}
		else if (AGeneratedLevelLoot* Loot = Cast<AGeneratedLevelLoot>(Actor))
		{
			Loot->bWasUsed = Entity->Used; Loot->SetActorHiddenInGame(Entity->Used); Loot->SetActorEnableCollision(!Entity->Used);
		}
		else if (AGeneratedLevelEnemy* Enemy = Cast<AGeneratedLevelEnemy>(Actor))
		{
			Enemy->SetActorTransform(Entity->Transform, false, nullptr, ETeleportType::TeleportPhysics);
			Enemy->RestoreHealth(Entity->Health);
		}
	}
	if ((Flags & 112) == 112) { Flags |= 4; }
	if (Flags != Save.Flags) { LastError = TEXT("Saved puzzle flags do not match control states."); return false; }
	for (ALevelMechanism* Mechanism : Level->Mechanisms)
	{
		const FGeneratedEntitySave* Entity = Save.Entities.FindByPredicate([Mechanism](const FGeneratedEntitySave& E) { return E.Type == 3 && E.Id == Mechanism->StableId; });
		if (!Entity) { LastError = TEXT("Missing saved mechanism ID."); return false; }
		if ((Entity->Used || Entity->Travel > 0) && (Save.Flags & Mechanism->RequiredFlags) != Mechanism->RequiredFlags)
		{
			LastError = TEXT("Saved mechanism violates its lock or power prerequisites."); return false;
		}
		Mechanism->Restore(Entity->Travel, Entity->Target, Entity->Used);
	}
	Level->ProgressFlags = Save.Flags;
	const FVector P = Level->GetActorTransform().InverseTransformPosition(Save.PlayerTransform.GetLocation());
	const bool Safe = Level->Layout.Rooms.ContainsByPredicate([&](const FLevelRoom& R)
	{
		return FMath::Abs(P.X - R.Center.X) < R.HalfSize.X - 100 && FMath::Abs(P.Y - R.Center.Y) < R.HalfSize.Y - 100 &&
			FMath::Abs(P.Z - R.Center.Z - 90) < 10 && (Save.Flags & R.RequiredFlags) == R.RequiredFlags;
	});
	if (!Safe) { LastError = TEXT("Saved player position is not a safe, reachable room checkpoint."); return false; }
	return true;
}

bool AGeneratedCampaignGameMode::LoadCampaign()
{
	if (!Builder || AwaitingNavigation) { Report(TEXT("Campaign is not ready to restore.")); return false; }
	UGeneratedCampaignSave* Latest = nullptr;
	bool Found = false;
	for (const TCHAR* Suffix : { TEXT(".A"), TEXT(".B") })
	{
		const FString Slot = SaveSlot + Suffix;
		if (!UGameplayStatics::DoesSaveGameExist(Slot, 0)) { continue; }
		Found = true;
		UGeneratedCampaignSave* Save = Cast<UGeneratedCampaignSave>(UGameplayStatics::LoadGameFromSlot(Slot, 0));
		if (!Save || !Save->Validate(LastError))
		{
			if (!Save) { LastError = TEXT("Checkpoint is unreadable or belongs to an unsupported class."); }
			Report(LastError);
			return false;
		}
		if (!Latest || Save->Sequence > Latest->Sequence) { Latest = Save; }
	}
	if (!Found || !Latest) { Report(TEXT("No campaign checkpoint exists.")); return false; }
	FLevelLayout Layout;
	if (!FLevelArchitect::Generate(Latest->Recipe, *Catalog, Layout, LastError) || Layout.Hash != Latest->LayoutHash)
	{
		if (LastError.IsEmpty()) { LastError = TEXT("Saved layout hash is incompatible with installed content."); }
		Report(LastError); return false;
	}
	TArray<FLevelLayout> Mission;
	if (!FLevelArchitect::ApproveMission(Latest->Recipe.Mission, Latest->Recipe.Settings, *Catalog, Mission, LastError) ||
		Mission[Latest->Recipe.Base - 1].Hash != Layout.Hash)
	{
		if (LastError.IsEmpty()) { LastError = TEXT("Saved recipe is not the approved recipe for this number."); }
		Report(LastError); return false;
	}
	AGeneratedLevel* Candidate = Builder->BuildCandidate(Layout);
	if (!Candidate) { Report(Builder->LastError); return false; }
	if (!Populate(Candidate) || !RestoreEntities(Candidate, *Latest))
	{
		Candidate->Destroy(); Report(LastError); return false;
	}
	Builder->Commit(Candidate);
	Approved = MoveTemp(Mission); Settings = Latest->Recipe.Settings; Builder->Settings = Settings;
	SaveSequence = Latest->Sequence; PendingRestore = Latest; AwaitingNavigation = true;
	if (AGeneratedCampaignController* PC = PlayerController())
	{
		if (AGeneratedCampaignPlayer* Pawn = Cast<AGeneratedCampaignPlayer>(PC->GetPawn())) { Pawn->ResetMovement(); Pawn->DisableInput(PC); }
	}
	return true;
}

bool AGeneratedCampaignGameMode::AdvanceBase()
{
	if (!Builder || !Builder->CurrentLevel || AwaitingNavigation || !(Builder->CurrentLevel->ProgressFlags & 8))
	{
		Report(TEXT("Complete the objective before leaving this base.")); return false;
	}
	const FLevelRecipe& Current = Builder->CurrentLevel->Layout.Recipe;
	int32 Base = Current.Base + 1;
	TArray<FLevelLayout> NextMission = Approved;
	if (Base > 11)
	{
		Base = 1;
		if (Current.Mission == MAX_int32 || !FLevelArchitect::ApproveMission(Current.Mission + 1, Settings, *Catalog, NextMission, LastError))
		{
			if (Current.Mission == MAX_int32) { LastError = TEXT("Mission numbering overflow."); }
			Report(LastError); return false;
		}
	}
	AGeneratedLevel* Candidate = Builder->BuildCandidate(NextMission[Base - 1]);
	if (!Candidate) { Report(Builder->LastError); return false; }
	if (!Populate(Candidate)) { Candidate->Destroy(); Report(LastError); return false; }
	UGeneratedCampaignSave* Checkpoint = Snapshot(Candidate, true);
	if (!Checkpoint || !WriteSave(Checkpoint))
	{
		Candidate->Destroy(); Report(LastError); return false;
	}
	Builder->Commit(Candidate);
	Approved = MoveTemp(NextMission); PendingRestore = Checkpoint; AwaitingNavigation = true;
	if (AGeneratedCampaignController* PC = PlayerController())
	{
		if (AGeneratedCampaignPlayer* Pawn = Cast<AGeneratedCampaignPlayer>(PC->GetPawn())) { Pawn->ResetMovement(); Pawn->DisableInput(PC); }
	}
	return true;
}
