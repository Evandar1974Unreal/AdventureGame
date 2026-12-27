#include "GeneratedCampaign.h"
#include "GeneratedLevel.h"
#include "LevelMechanism.h"
#include "AIController.h"
#include "Components/StaticMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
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
	StaticMesh->SetStaticMesh(WorldMesh);
	ItemList->AddRow(ID, InventoryItem);
}

bool AGeneratedLevelLoot::ConfigureItem(UItemCatalog* Catalog, const FLevelRecipe& Recipe, int32 PlacementId, FString& Error)
{
	if (!UItemisationLibrary::RollLoot(Catalog, Recipe, PlacementId, InventoryItem, Error)) { return false; }
	ID = InventoryItem.ID; ActorName = InventoryItem.Name;
	WorldMesh = InventoryItem.WorldMesh; StaticMesh->SetStaticMesh(WorldMesh);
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
	UStaticMeshComponent* Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(GetCapsuleComponent());
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	Body->SetStaticMesh(Sphere.Object);
	Body->SetRelativeScale3D(FVector(0.6, 0.6, 1.4));
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GetCharacterMovement()->MaxWalkSpeed = 180;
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
		GetCharacterMovement()->DisableMovement();
		if (AAIController* AI = Cast<AAIController>(Controller)) { AI->StopMovement(); }
	}
}

float AGeneratedLevelEnemy::TakeDamage(float Damage, const FDamageEvent& Event, AController* EventInstigator, AActor* Causer)
{
	if (!HasAuthority() || !FMath::IsFinite(Damage) || Damage <= 0 || Health <= 0) { return 0; }
	const float Applied = FMath::Min(Health, Damage);
	RestoreHealth(Health - Applied);
	return Applied;
}

void AGeneratedLevelEnemy::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!HasAuthority() || Health <= 0) { return; }
	if (const AGeneratedCampaignGameMode* Mode = GetWorld()->GetAuthGameMode<AGeneratedCampaignGameMode>(); Mode && Mode->IsLoading())
	{ if (AAIController* AI = Cast<AAIController>(Controller)) { AI->StopMovement(); } return; }
	Decision -= DeltaSeconds; Attack -= DeltaSeconds;
	if (Decision > 0) { return; }
	Decision = 0.5f;
	AAIController* AI = Cast<AAIController>(Controller);
	if (!AI) { return; }
	TargetDroid = nullptr;
	double BestDistance = FMath::Square(1500.0);
	for (TActorIterator<AGeneratedCampaignPlayer> It(GetWorld()); It; ++It)
	{
		AGeneratedCampaignPlayer* Candidate = *It;
		if (Candidate->Health <= 0) { continue; }
		const double Distance = FVector::DistSquared(Candidate->GetActorLocation(), GetActorLocation());
		if ((Distance < BestDistance || (Distance == BestDistance && TargetDroid && Candidate->SquadSlot < TargetDroid->SquadSlot)) && AI->LineOfSightTo(Candidate))
		{ TargetDroid = Candidate; BestDistance = Distance; }
	}
	if (TargetDroid)
	{
		AI->MoveToActor(TargetDroid, 100);
		if (Attack <= 0 && BestDistance < FMath::Square(130.0))
		{
			UGameplayStatics::ApplyDamage(TargetDroid, 5, Controller, this, nullptr);
			Attack = 1;
		}
	}
	else
	{
		FVector Target = Home + FVector(PatrolSide ? 200 : -200, 0, 0);
		if (FVector::DistSquared2D(GetActorLocation(), Target) < 6400) { PatrolSide = !PatrolSide; }
		AI->MoveToLocation(Target, 50);
	}
}
