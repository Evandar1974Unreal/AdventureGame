// Fill out your copyright notice in the Description page of Project Settings.


#include "ContainerActor.h"
#include "AdventureGamePlayerController.h"
#include "InventoryManagementComponent.h"
#include "GameFramework/PlayerState.h"


bool AContainerActor::BeginOutlineFocus_Implementation()
{
	return Super::BeginOutlineFocus_Implementation();
}

bool AContainerActor::EndOutlineFocus_Implementation()
{
	return Super::EndOutlineFocus_Implementation();
}

FText AContainerActor::GetUseActionText_Implementation()
{
	return Super::GetUseActionText_Implementation();
}

bool AContainerActor::OnActorUsed_Implementation(APlayerController* PlayerController)
{
	if (!HasAuthority()) { return false; }
	if (!bIsUsable) { return false; }
	AAdventureGamePlayerController* Player = Cast<AAdventureGamePlayerController>(PlayerController);
	if (Player)
	{
		ContainerPlayersViewing.Add(Player->PlayerState);
		Player->InventoryManagementComponent->Server_UseContainer(this);
		return Super::OnActorUsed_Implementation(PlayerController);
	}
	return false;
	
}

bool AContainerActor::ContainerLooted_Implementation()
{
	if (!HasAuthority()) { return false; }
	TArray<APlayerState*> LocalViewers = ContainerPlayersViewing;
	bIsUsable = false;
	for (APlayerState* Player : LocalViewers)
	{
		Cast<AAdventureGamePlayerController>(Player->GetOwner())->InventoryManagementComponent->Server_CloseContainer();
	}
	SetLifeSpan(30.0f);
	return false;	
}

bool AContainerActor::GetCanStoreItems_Implementation()
{
	return bCanStoreItems;
}

void AContainerActor::GetContainerInventory_Implementation(class UInventoryComponent*& InventoryComponent)
{
	InventoryComponent = ContainerInventoryComponent;
}

void AContainerActor::GetContainerProperties_Implementation(FName& Name, uint8& SlotsPerRow, bool& bIsStorageContainer, int32& InventorySize)
{
	Name = ActorName;
	SlotsPerRow = ContainerSlotsPerRow;
	bIsStorageContainer = bIsStorageContainer;
	InventorySize = ContainerInventorySize;
}

void AContainerActor::GetPlayersViewing_Implementation(TArray<APlayerState*>& PlayersViewing)
{
	PlayersViewing = ContainerPlayersViewing;
}

AContainerActor::AContainerActor()
{
	ContainerInventoryComponent = CreateDefaultSubobject<UInventoryComponent>(TEXT("ContainerInventoryComponent"));
}

void AContainerActor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	
}

void AContainerActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	
}

bool AContainerActor::InitializeInventory()
{
	if (!HasAuthority()) { return false; }
	if (ContainerInventoryComponent)
	{
		ContainerInventoryComponent->Server_InitInventory(ContainerInventorySize);
		return true;
	}
	return false;
}

bool AContainerActor::LoadInventoryItems(int32 InventorySize, TArray<F_InventoryItem> InventoryData)
{
	if (!HasAuthority()) { return false; }
	ContainerInventorySize = InventorySize;
	ContainerInventoryComponent->LoadInventoryItems(InventoryData,InventorySize);
	return true;
}

void AContainerActor::BeginPlay()
{
	Super::BeginPlay();
	if (HasAuthority())
	{
		InitializeInventory();
	}
}
