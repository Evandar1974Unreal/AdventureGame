#include "GeneratedCampaign.h"
#include "CampaignItemPresentation.h"
#include "GeneratedLevel.h"
#include "GeneratedChest.h"
#include "BaseInventoryComponent.h"
#include "LevelMechanism.h"
#include "AIController.h"
#include "Animation/AnimInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/TextRenderComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Navigation/PathFollowingComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/DataTable.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"

AGeneratedLevelControl::AGeneratedLevelControl()
{
	bReplicates = true;
	bAlwaysRelevant = true;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	StaticMesh->SetStaticMesh(Cube.Object);
	StaticMesh->SetCollisionProfileName(TEXT("BlockAll"));
	StaticMesh->SetRelativeScale3D(FVector(0.8));
}

void AGeneratedLevelControl::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ABaseUsableActor, ActorName);
	DOREPLIFETIME(AGeneratedLevelControl, Consumed);
}

void AGeneratedLevelControl::OnRep_Consumed()
{
	SetActorHiddenInGame(Consumed);
	SetActorEnableCollision(!Consumed);
}

bool AGeneratedLevelControl::OnActorUsed_Implementation(APlayerController* Controller)
{
	if (!HasAuthority()) { return false; }
	AGeneratedCampaignController* PC = Cast<AGeneratedCampaignController>(Controller);
	if (!PC || !IsValid(Level)) { UE_LOG(LogTemp, Error, TEXT("Generated control has no campaign controller/level.")); return false; }
	if (Mechanism)
	{
		FString Error;
		if (!Mechanism->Use(Level->ProgressFlags, UpperCall, Error, TravelControl)) { PC->Message(Error); return false; }
		PC->Message(Mechanism->bLift ? TEXT("Lift called. Board the platform and use the platform control to travel.") : TEXT("Door state changed."));
		return true;
	}
	if (bWasUsed) { PC->Message(TEXT("Already activated.")); return false; }
	if ((Level->ProgressFlags & Placement.RequiredFlags) != Placement.RequiredFlags)
	{
		PC->Message(TEXT("Prerequisite missing: find the card, switch, or power control."));
		return false;
	}
	if (Placement.Kind == ELevelFeature::Exit)
	{
		if (GetNetMode() != NM_Standalone && !PC->IsLocalController())
		{ PC->ClientCampaignStatus(TEXT("Only the host can advance the campaign.")); return false; }
		bool HasStoredItems = false;
		for (const AActor* Actor : Level->GameplayActors)
		{
			const AGeneratedChest* Chest = Cast<AGeneratedChest>(Actor);
			if (Chest && Chest->ContainerInventoryComponent && Chest->ContainerInventoryComponent->Inventory.ContainsByPredicate([](const F_InventoryItem& Item) { return !Item.ID.IsNone(); }))
			{ HasStoredItems = true; break; }
		}
		if (HasStoredItems && (ExitConfirmationController.Get() != PC || GetWorld()->GetTimeSeconds() > ExitConfirmationUntil))
		{
			ExitConfirmationController = PC; ExitConfirmationUntil = GetWorld()->GetTimeSeconds() + 10.0;
			PC->Message(TEXT("Items remain in this base's chests and will not follow. Use the exit again within 10 seconds to leave them behind."));
			return false;
		}
		ExitConfirmationController.Reset(); ExitConfirmationUntil = 0;
		AGeneratedCampaignGameMode* Mode = GetWorld()->GetAuthGameMode<AGeneratedCampaignGameMode>();
		return Mode && Mode->AdvanceBase();
	}
	Level->ProgressFlags |= Placement.GrantsFlags;
	if ((Level->ProgressFlags & 112) == 112) { Level->ProgressFlags |= 4; }
	bWasUsed = true;
	PC->Message(FString::Printf(TEXT("%s activated."), *ActorName.ToString()));
	if (Placement.Kind == ELevelFeature::Keycard)
	{
		Consumed = true;
		OnRep_Consumed();
	}
	return true;
}

AGeneratedLevelLoot::AGeneratedLevelLoot()
{
	bReplicates = true;
	bAlwaysRelevant = true;
	bStartWithPhysicsEnabled = false;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> Icon(TEXT("/Engine/EngineResources/WhiteSquareTexture.WhiteSquareTexture"));
	WorldMesh = Cube.Object;
	InventoryItem.ID = TEXT("GeneratedSupplies");
	InventoryItem.Name = TEXT("Supplies");
	InventoryItem.Icon = Icon.Object;
	InventoryItem.WorldMesh = Cube.Object;
	InventoryItem.ItemType = E_ItemType::IT_Misc;
	ItemList = CreateDefaultSubobject<UDataTable>(TEXT("Items"));
	ItemList->RowStruct = F_InventoryItem::StaticStruct();
	ItemList->AddRow(InventoryItem.ID, InventoryItem);
	ID = InventoryItem.ID;
	StaticMesh->SetStaticMesh(Cube.Object);
	StaticMesh->SetRelativeScale3D(FVector(0.6));
	StaticMesh->SetCollisionProfileName(TEXT("BlockAll"));
}

void AGeneratedLevelLoot::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ABaseUsableActor, ActorName);
	DOREPLIFETIME(ABaseWorldActor, WorldMesh);
	DOREPLIFETIME(AGeneratedLevelLoot, StableId);
	DOREPLIFETIME(AGeneratedLevelLoot, Consumed);
}

void AGeneratedLevelLoot::OnRep_Consumed()
{
	SetActorHiddenInGame(Consumed);
	SetActorEnableCollision(!Consumed);
}

void AGeneratedLevelLoot::Configure(int32 Variant)
{
	InventoryItem = GetDefault<AGeneratedLevelLoot>()->InventoryItem;
	InventoryItem.ID = FName(*FString::Printf(TEXT("GeneratedSupplies%d"), Variant));
	InventoryItem.Name = FName(*FString::Printf(TEXT("Supply pack %d"), Variant + 1));
	ID = InventoryItem.ID;
	ActorName = InventoryItem.Name;
	WorldMesh = InventoryItem.WorldMesh;
	RefreshPresentation();
	ItemList->AddRow(ID, InventoryItem);
}

void AGeneratedLevelLoot::RefreshPresentation()
{
	const AGeneratedCampaignGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<AGeneratedCampaignGameMode>() : nullptr;
	const FCampaignItemVisual* Visual = Mode && Mode->ItemPresentation ? Mode->ItemPresentation->Find(InventoryItem.ID) : nullptr;
	StaticMesh->SetStaticMesh(Visual && Visual->PickupMesh ? Visual->PickupMesh.Get() : InventoryItem.WorldMesh);
}

bool AGeneratedLevelLoot::ConfigureItem(UItemCatalog* Catalog, const FLevelRecipe& Recipe, int32 PlacementId, FString& Error)
{
	if (!UItemisationLibrary::RollLoot(Catalog, Recipe, PlacementId, InventoryItem, Error)) { return false; }
	ID = InventoryItem.ID; ActorName = InventoryItem.Name;
	WorldMesh = InventoryItem.WorldMesh; RefreshPresentation();
	ItemList->AddRow(ID, InventoryItem);
	return true;
}

bool AGeneratedLevelLoot::OnActorUsed_Implementation(APlayerController* Controller)
{
	if (!HasAuthority()) { return false; }
	AGeneratedCampaignController* PC = Cast<AGeneratedCampaignController>(Controller);
	if (!PC) { UE_LOG(LogTemp, Error, TEXT("Generated pickup requires the campaign controller.")); return false; }
	if (bWasUsed) { PC->Message(TEXT("Pickup already collected.")); return false; }
	if (!PC->AddLoot(InventoryItem)) { return false; }
	bWasUsed = true; Consumed = true;
	OnRep_Consumed();
	return true;
}

AGeneratedLevelEnemy::AGeneratedLevelEnemy()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;
	AIControllerClass = AAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	GetCapsuleComponent()->InitCapsuleSize(34, 88);
	PrototypeBody = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	PrototypeBody->SetupAttachment(GetCapsuleComponent());
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	PrototypeBody->SetStaticMesh(Sphere.Object);
	PrototypeBody->SetRelativeScale3D(FVector(0.6, 0.6, 1.4));
	PrototypeBody->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	AttackWarning = CreateDefaultSubobject<UTextRenderComponent>(TEXT("AttackWarning"));
	AttackWarning->SetupAttachment(GetCapsuleComponent());
	AttackWarning->SetText(FText::FromString(TEXT("!"))); AttackWarning->SetTextRenderColor(FColor::Red);
	AttackWarning->SetHorizontalAlignment(EHTA_Center); AttackWarning->SetWorldSize(60);
	AttackWarning->SetRelativeLocation(FVector(0, 0, 145)); AttackWarning->SetVisibility(false);
	GetCharacterMovement()->MaxWalkSpeed = 180;
}

bool AGeneratedLevelEnemy::ConfigurePresentation(FString& Error)
{
	Error.Empty();
	if (!PresentationMesh && !PresentationAnimation) { return true; }
	if (!PresentationMesh || !PresentationAnimation || !GetMesh() || !PrototypeBody)
	{ Error = TEXT("Enemy presentation requires both a skeletal mesh and animation Blueprint."); return false; }
	GetMesh()->SetSkeletalMesh(PresentationMesh);
	GetMesh()->SetAnimInstanceClass(PresentationAnimation);
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	const float HalfHeight = GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight();
	GetMesh()->SetRelativeLocation(FVector(0, 0, -HalfHeight));
	GetMesh()->SetRelativeRotation(PresentationRotation);
	GetMesh()->SetRelativeScale3D(FVector(HalfHeight / 88.f));
	GetMesh()->SetVisibility(true);
	PrototypeBody->SetVisibility(false);
	if (!GetMesh()->GetAnimInstance())
	{ Error = TEXT("Enemy animation Blueprint could not initialize for the selected skeletal mesh."); return false; }
	return true;
}

void AGeneratedLevelEnemy::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AGeneratedLevelEnemy, StableId);
	DOREPLIFETIME(AGeneratedLevelEnemy, Health);
}

void AGeneratedLevelEnemy::OnRep_Health()
{
	RestoreHealth(Health);
}

void AGeneratedLevelEnemy::RestoreHealth(float Value)
{
	Health = Value;
	SetActorHiddenInGame(Health <= 0);
	SetActorEnableCollision(Health > 0);
	if (Health <= 0)
	{
		AttackWarning->SetVisibility(false); WindupTarget.Reset();
		GetCharacterMovement()->DisableMovement();
		if (AAIController* AI = Cast<AAIController>(Controller)) { AI->StopMovement(); }
	}
}

float AGeneratedLevelEnemy::TakeDamage(float Damage, const FDamageEvent& Event, AController* EventInstigator, AActor* Causer)
{
	if (!HasAuthority() || !FMath::IsFinite(Damage) || Damage <= 0 || Health <= 0) { return 0; }
	const float Applied = FMath::Min(Health, Damage);
	if (Applied >= Health && GoldReward > 0)
	{
		AGeneratedCampaignGameMode* Mode = GetWorld()->GetAuthGameMode<AGeneratedCampaignGameMode>();
		AGeneratedLevel* Level = OwningLevel;
		AGeneratedLevelLoot* Drop = nullptr;
		FString Error;
		auto FailReward = [&](const FString& Reason)
		{
			if (AGeneratedCampaignController* PC = Cast<AGeneratedCampaignController>(UGameplayStatics::GetPlayerController(GetWorld(), 0))) { PC->Message(Reason, true); }
			else { UE_LOG(LogTemp, Error, TEXT("%s"), *Reason); }
			return 0.f;
		};
		if (DeathItem.Instance.Version)
		{
			if (!Level || !Mode || !Mode->ItemCatalog || !UItemisationLibrary::ValidateItem(DeathItem, *Mode->ItemCatalog, Error))
			{ return FailReward(Error.IsEmpty() ? TEXT("Enemy reward has no valid campaign level or catalog.") : TEXT("Enemy item reward invalid: ") + Error); }
			TSet<int32> UsedIds;
			for (AActor* Actor : Level->GameplayActors) { if (const AGeneratedLevelLoot* Loot = Cast<AGeneratedLevelLoot>(Actor)) { UsedIds.Add(Loot->StableId); } }
			int32 Id = 9000; while (Id < 10000 && UsedIds.Contains(Id)) { ++Id; }
			if (Id >= 10000) { return FailReward(TEXT("Enemy reward cannot be dropped: world item capacity reached.")); }
			FActorSpawnParameters Parameters; Parameters.Owner = Level; Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			const FVector Location = GetActorLocation() - FVector(0, 0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight() - 30);
			Drop = Mode->LootClass ? GetWorld()->SpawnActor<AGeneratedLevelLoot>(Mode->LootClass, Location, FRotator::ZeroRotator, Parameters) : nullptr;
			if (!Drop) { return FailReward(TEXT("Cannot spawn enemy item reward.")); }
			Drop->StableId = Id; Drop->InventoryItem = DeathItem; Drop->ID = DeathItem.ID; Drop->ActorName = DeathItem.Name; Drop->WorldMesh = DeathItem.WorldMesh;
			Drop->RefreshPresentation();
		}
		if (!Mode || !Mode->CreditGold(GoldReward, Error))
		{
			if (Drop) { Drop->Destroy(); }
			return FailReward(Error.IsEmpty() ? TEXT("Enemy reward has no active campaign wallet.") : Error);
		}
		if (Drop) { Level->GameplayActors.Add(Drop); DeathItem = F_InventoryItem(); }
	}
	RestoreHealth(Health - Applied);
	OnEnemyDamaged(Applied, Health <= 0);
	return Applied;
}

void AGeneratedLevelEnemy::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!HasAuthority() || Health <= 0 || !FMath::IsFinite(DeltaSeconds) || DeltaSeconds <= 0) { return; }
	if (const AGeneratedCampaignGameMode* Mode = GetWorld()->GetAuthGameMode<AGeneratedCampaignGameMode>(); Mode && Mode->IsLoading())
	{ if (AAIController* AI = Cast<AAIController>(Controller)) { AI->StopMovement(); } return; }
	AAIController* AI = Cast<AAIController>(Controller);
	if (!AI) { return; }
	Attack -= DeltaSeconds; RetryDelay = FMath::Max(0.f, RetryDelay - DeltaSeconds);
	if (Behaviour == EGeneratedEnemyState::Windup)
	{
		if (const APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0); PC && PC->PlayerCameraManager)
		{
			const FVector CameraLocation = PC->PlayerCameraManager->GetCameraLocation();
			AttackWarning->SetWorldLocation(GetActorLocation() + (CameraLocation - GetActorLocation()).GetSafeNormal2D() * (GetCapsuleComponent()->GetScaledCapsuleRadius() + 15.f) + FVector(0, 0, 90));
			AttackWarning->SetWorldRotation((CameraLocation - AttackWarning->GetComponentLocation()).Rotation());
		}
		if (Attack > 0) { return; }
		AttackWarning->SetVisibility(false);
		AGeneratedCampaignPlayer* Target = WindupTarget.Get();
		const float Reach = Archetype == 3 ? 400.f : 200.f;
		if (Target && Target->Health > 0 && FVector::DistSquared(GetActorLocation(), Target->GetActorLocation()) < FMath::Square(Reach) && AI->LineOfSightTo(Target))
		{ UGameplayStatics::ApplyDamage(Target, Archetype == 3 ? 12.f : 9.f, Controller, this, nullptr); }
		OnEnemyAttack(false);
		WindupTarget.Reset(); Behaviour = EGeneratedEnemyState::Recovery; Attack = Archetype == 3 ? 1.5f : 1.f; return;
	}
	if (Behaviour == EGeneratedEnemyState::Recovery)
	{
		if (Attack > 0) { return; }
		Behaviour = EGeneratedEnemyState::Return;
	}
	if (Behaviour == EGeneratedEnemyState::Search) { SearchTime -= DeltaSeconds; }
	Decision -= DeltaSeconds;
	if (Decision > 0) { return; }
	Decision = .25f;
	TargetDroid = nullptr;
	double BestDistance = FMath::Square(1500.0);
	for (TActorIterator<AGeneratedCampaignPlayer> It(GetWorld()); It; ++It)
	{
		AGeneratedCampaignPlayer* Candidate = *It;
		if (Candidate->Health <= 0 || FVector::DistSquared2D(Candidate->GetActorLocation(), Home) > FMath::Square(1800.0)) { continue; }
		const double Distance = FVector::DistSquared(Candidate->GetActorLocation(), GetActorLocation());
		if ((Distance < BestDistance || (Distance == BestDistance && TargetDroid && Candidate->SquadSlot < TargetDroid->SquadSlot)) && AI->LineOfSightTo(Candidate))
		{ TargetDroid = Candidate; BestDistance = Distance; }
	}
	auto Move = [&](const FVector& Goal, float Acceptance)
	{
		if (RetryDelay > 0) { return; }
		const EPathFollowingRequestResult::Type Result = AI->MoveToLocation(Goal, Acceptance);
		RetryDelay = Result == EPathFollowingRequestResult::Failed ? 2.f : .75f;
	};
	if (TargetDroid)
	{
		Behaviour = EGeneratedEnemyState::Engage; LastSeen = TargetDroid->GetActorLocation(); SearchTime = 4.f;
		const float Reach = Archetype == 3 ? 400.f : Archetype == 2 ? 200.f : Archetype == 1 ? 850.f : 130.f;
		if (Archetype < 2 && BestDistance >= FMath::Square(Reach)) { Move(LastSeen, Reach * .8f); }
		else { AI->StopMovement(); }
		if (Attack <= 0 && BestDistance < FMath::Square(Reach))
		{
			if (Archetype >= 2)
			{
				Behaviour = EGeneratedEnemyState::Windup; WindupTarget = TargetDroid;
				Attack = Archetype == 3 ? 1.2f : .8f; AttackWarning->SetVisibility(true);
				OnEnemyAttack(true);
			}
			else
			{
				UGameplayStatics::ApplyDamage(TargetDroid, Archetype == 0 ? 3.f : 5.f, Controller, this, nullptr);
				Attack = Archetype == 0 ? .5f : 1.f;
				OnEnemyAttack(false);
			}
		}
		return;
	}
	if (Behaviour == EGeneratedEnemyState::Engage) { Behaviour = EGeneratedEnemyState::Search; }
	if (Behaviour == EGeneratedEnemyState::Search && SearchTime > 0)
	{
		if (Archetype < 2) { Move(LastSeen, 80); }
		else { AI->StopMovement(); }
		return;
	}
	if (Behaviour == EGeneratedEnemyState::Search) { Behaviour = EGeneratedEnemyState::Return; }
	if (Behaviour == EGeneratedEnemyState::Return)
	{
		if (Archetype < 2 && FVector::DistSquared2D(GetActorLocation(), Home) > FMath::Square(100.0)) { Move(Home, 80); return; }
		Behaviour = EGeneratedEnemyState::Patrol;
	}
	if (Archetype < 2)
	{
		const FVector Goal = Home + FVector(PatrolSide ? 200 : -200, 0, 0);
		if (FVector::DistSquared2D(GetActorLocation(), Goal) < 6400) { PatrolSide = !PatrolSide; }
		Move(Goal, 50);
	}
}
