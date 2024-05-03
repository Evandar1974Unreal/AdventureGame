// Fill out your copyright notice in the Description page of Project Settings.
#include "WorldActor.h"
#include "UsableActor.h"
#include "ItemList.h"
#include "GameFramework/Actor.h"
#include "Engine/DataTable.h"
#include "Globals.h"
#include "AdventureGameCharacter.h"
#include "InventoryManagementComponent.h"
#include "InventoryComponent.h"
#include "Net/UnrealNetwork.h"
#include "Components/StaticMeshComponent.h"
#include "EquipmentInventoryComponent.h"
#include "AdventureGamePlayerController.h"


// Sets default values
AWorldActor::AWorldActor()
{
	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

}

// Called when the game starts or when spawned
void AWorldActor::BeginPlay()
{
	Super::BeginPlay();
	if (bIsSinglePlayer)
	{
		StaticMesh->SetSimulatePhysics(bStartWithPhysicsEnabled);
		Server_InitiallizeItemData();
	}
}

// Called every frame
void AWorldActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

void AWorldActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Server_InitiallizeItemData();
}

bool AWorldActor::LoadItemFromList()
{
	if (HasAuthority())
	{
		UDataTable* LocalItemList = ItemList;
		if (LocalItemList == nullptr)
		{
			UE_LOG(LogTemp, Warning, TEXT("ItemList not found"));
			return false;
		}
		auto list = LocalItemList->GetRowMap();
		if (list.Num() > 0)
		{
			for (auto& Elem : list)
			{
				UE_LOG(LogTemp, Warning, TEXT("Key: %s"), *Elem.Key.ToString());
				F_InventoryItem* Item = LocalItemList->FindRow<F_InventoryItem>(Elem.Key, "");
				if (Item != nullptr)
				{
					UE_LOG(LogTemp, Warning, TEXT("Item: %s"), *Item->ID.ToString());
					if (Item->ID == ID)
					{
						InventoryItem = *Item;
						ActorName = InventoryItem.Name;
						if (InventoryItem.WorldMesh)
						{
							WorldMesh = InventoryItem.WorldMesh;
							return true;
						}
						UE_LOG(LogTemp, Warning, TEXT("Item does not have a WorldMesh"));
						WorldMesh = nullMesh;
						return false;
					}
				}
			}
		}
	}
	return false;
}

void AWorldActor::UpdateItemAmount()
{
	int LocalAmount = 0;
	if (HasAuthority())
	{
		LocalAmount = Amount;
		if (LocalAmount == InventoryItem.Amount) { return; }
		if (LocalAmount > InventoryItem.MaxStackSize)
		{
			LocalAmount = InventoryItem.MaxStackSize;
		}
		InventoryItem.Amount = LocalAmount;
	}
}

void AWorldActor::Server_InitiallizeItemData()
{
	if (HasAuthority())
	{
		StaticMesh->SetStaticMesh(WorldMesh);
		LoadItemFromList();
		UpdateItemAmount();
	}

}

void AWorldActor::OnRep_WorldMesh()
{
	StaticMesh->SetStaticMesh(WorldMesh);
}

void AWorldActor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

}

bool AWorldActor::OnActorUsed_Implementation(APlayerController* PlayerController)
{
	if (HasAuthority())
	{
		AAdventureGamePlayerController* Controller = Cast<AAdventureGamePlayerController>(PlayerController);
		if (Controller)
		{
			bool bAdded;
			Controller->InventoryManagementComponent->TryToAddItemToInventory(InventoryItem, Controller->PlayerInventoryComponent, bAdded, InventoryItem);
			if (bAdded)
			{
				UE_LOG(LogTemp, Warning, TEXT("Item added to inventory"));
				Destroy();
			}
			return Super::OnActorUsed_Implementation(PlayerController);
		}
	}
	return false;
}


