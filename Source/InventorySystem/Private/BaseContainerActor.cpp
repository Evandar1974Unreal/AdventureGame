// Fill out your copyright notice in the Description page of Project Settings.


#include "BaseContainerActor.h"
#include "MainGamePlayerController.h"
#include "BaseInventoryManagementComponent.h"
#include "GameFramework/PlayerState.h"


bool ABaseContainerActor::BeginOutlineFocus_Implementation()
{
	return Super::BeginOutlineFocus_Implementation();
}

bool ABaseContainerActor::EndOutlineFocus_Implementation()
{
	return Super::EndOutlineFocus_Implementation();
}

FText ABaseContainerActor::GetUseActionText_Implementation()
{
	return Super::GetUseActionText_Implementation();
}

bool ABaseContainerActor::OnActorUsed_Implementation(APlayerController* PlayerController)
{
	if (!HasAuthority()) { return false; }
	if (!bIsUsable) { return false; }
	AMainGamePlayerController* Player = Cast<AMainGamePlayerController>(PlayerController);
	if (Player)
	{
		ContainerPlayersViewing.Add(Player->PlayerState);
		Player->InventoryManagementComponent->Server_UseContainer(this);
		return Super::OnActorUsed_Implementation(PlayerController);
	}
	return false;
	
}

bool ABaseContainerActor::ContainerLooted_Implementation()
{
	if (!HasAuthority()) { return false; }
	TArray<APlayerState*> LocalViewers = ContainerPlayersViewing;
	bIsUsable = false;
	for (APlayerState* Player : LocalViewers)
	{
		Cast<AMainGamePlayerController>(Player->GetOwner())->InventoryManagementComponent->Server_CloseContainer();
	}
	SetLifeSpan(30.0f);
	return false;	
}

bool ABaseContainerActor::GetCanStoreItems_Implementation()
{
	return bCanStoreItems;
}

void ABaseContainerActor::GetContainerInventory_Implementation(class UBaseInventoryComponent*& InventoryComponent)
{
	InventoryComponent = ContainerInventoryComponent;
}

void ABaseContainerActor::GetContainerProperties_Implementation(FName& Name, uint8& SlotsPerRow, bool& bIsStorageContainer, int32& InventorySize)
{
	Name = ActorName;
	SlotsPerRow = ContainerSlotsPerRow;
	bIsStorageContainer = bCanStoreItems;
	InventorySize = ContainerInventorySize;
}

void ABaseContainerActor::GetPlayersViewing_Implementation(TArray<APlayerState*>& PlayersViewing)
{
	PlayersViewing = ContainerPlayersViewing;
}

ABaseContainerActor::ABaseContainerActor()
{
	ContainerInventoryComponent = CreateDefaultSubobject<UBaseInventoryComponent>(TEXT("ContainerInventoryComponent"));
}

void ABaseContainerActor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	
}

void ABaseContainerActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	
}

bool ABaseContainerActor::InitializeInventory()
{
	if (!HasAuthority()) { return false; }
	if (ContainerInventoryComponent)
	{
		ContainerInventoryComponent->Server_InitInventory(ContainerInventorySize);
		return true;
	}
	return false;
}

bool ABaseContainerActor::LoadInventoryItems(int32 InventorySize, TArray<F_InventoryItem> InventoryData)
{
	if (!HasAuthority()) { return false; }
	ContainerInventorySize = InventorySize;
	ContainerInventoryComponent->LoadInventoryItems(InventoryData,InventorySize);
	return true;
}

void ABaseContainerActor::BeginPlay()
{
	Super::BeginPlay();
	if (HasAuthority())
	{
		InitializeInventory();
	}
}
