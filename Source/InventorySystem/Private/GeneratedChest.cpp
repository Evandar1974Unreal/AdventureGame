#include "GeneratedChest.h"
#include "GeneratedCampaign.h"
#include "GeneratedLevel.h"
#include "LevelBuilder.h"
#include "Components/StaticMeshComponent.h"
#include "UObject/ConstructorHelpers.h"

AGeneratedChest::AGeneratedChest()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = false;
	ContainerInventorySize = 16;
	ContainerSlotsPerRow = 4;
	bCanStoreItems = true;
	ActorName = TEXT("Storage chest");
	Action = FText::FromString(TEXT("Open"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	StaticMesh->SetStaticMesh(Cube.Object);
	StaticMesh->SetRelativeScale3D(FVector(.9, .9, .8));
	StaticMesh->SetCollisionProfileName(TEXT("BlockAll"));
}

bool AGeneratedChest::CanAccess(const AGeneratedCampaignController* Controller, FString& Error) const
{
	Error.Empty();
	AGeneratedCampaignPlayer* Droid = Controller ? Cast<AGeneratedCampaignPlayer>(Controller->GetPawn()) : nullptr;
	const AGeneratedCampaignGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<AGeneratedCampaignGameMode>() : nullptr;
	if (GetNetMode() != NM_Standalone || !HasAuthority() || !bIsUsable || !Controller || !Controller->IsLocalController() ||
		!Droid || Droid->Health <= 0 || !Droid->Bag || !Droid->Items || !Mode || Mode->IsLoading() ||
		!Mode->Squad.Contains(Droid) || !Controller->ControlsDroid(Droid->DroidId) || !IsValid(Level) ||
		!Mode->Builder || Mode->Builder->CurrentLevel != Level || !ContainerInventoryComponent ||
		ContainerInventoryComponent->Inventory.Num() != 16)
	{ Error = TEXT("Chest requires a living controlled droid in the current standalone base."); return false; }
	if (FVector::DistSquared(Droid->GetActorLocation(), GetActorLocation()) > FMath::Square(350.0))
	{ Error = TEXT("Chest is out of reach."); return false; }
	FHitResult Hit;
	FCollisionQueryParams Query(SCENE_QUERY_STAT(ChestReach), false, Droid);
	if (GetWorld()->LineTraceSingleByChannel(Hit, Droid->GetActorLocation(), GetActorLocation(), ECC_Visibility, Query) && Hit.GetActor() != this)
	{ Error = TEXT("Chest is obstructed."); return false; }
	return true;
}

bool AGeneratedChest::OnActorUsed_Implementation(APlayerController* Controller)
{
	AGeneratedCampaignController* Campaign = Cast<AGeneratedCampaignController>(Controller);
	FString Error;
	if (!CanAccess(Campaign, Error)) { if (Campaign) { Campaign->Message(Error); } return false; }
	return Campaign->OpenChest(this);
}

void AGeneratedChest::SetViewer(AGeneratedCampaignController* Controller) { Viewer = Controller; }
void AGeneratedChest::ClearViewer(const AGeneratedCampaignController* Controller) { if (Viewer.Get() == Controller) { Viewer.Reset(); } }

void AGeneratedChest::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (Viewer.IsValid() && !Viewer->HasValidChestContext()) { Viewer->CloseChest(); }
}

void AGeneratedChest::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (Viewer.IsValid()) { Viewer->CloseChest(); }
	Super::EndPlay(EndPlayReason);
}
