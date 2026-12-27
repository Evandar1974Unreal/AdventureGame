// Fill out your copyright notice in the Description page of Project Settings.
#include "BaseWorldActor.h"
#include "BaseUsableActor.h"
#include "ItemisationList.h"
#include "GameFramework/Actor.h"
#include "Engine/DataTable.h"
#include "MainGameCharacter.h"
#include "BaseInventoryManagementComponent.h"
#include "BaseInventoryComponent.h"
#include "Net/UnrealNetwork.h"
#include "Components/StaticMeshComponent.h"
#include "CharacterInventoryComponent.h"
#include "MainGamePlayerController.h"


// Sets default values
ABaseWorldActor::ABaseWorldActor()
{
	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

}

// Called when the game starts or when spawned
void ABaseWorldActor::BeginPlay()
{
	Super::BeginPlay();
	if (bIsSinglePlayer)
	{
		StaticMesh->SetSimulatePhysics(bStartWithPhysicsEnabled);
		Server_InitiallizeItemData();
	}
}

// Called every frame
void ABaseWorldActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

void ABaseWorldActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Server_InitiallizeItemData();
}

bool ABaseWorldActor::LoadItemFromList()
{
	if (HasAuthority())
	{
		if (InventoryItem.Instance.Version)
		{
			ID = InventoryItem.ID; Amount = InventoryItem.Amount; ActorName = InventoryItem.Name;
			WorldMesh = InventoryItem.WorldMesh; ActorMaterial = InventoryItem.EquipmentMaterial;
			return WorldMesh != nullptr;
		}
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
				F_InventoryItem* Item = LocalItemList->FindRow<F_InventoryItem>(Elem.Key, "");
				if (Item != nullptr)
				{
					if (Item->ID == ID)
					{
						InventoryItem = *Item;
						ActorName = InventoryItem.Name;
						if (InventoryItem.WorldMesh)
						{
							WorldMesh = InventoryItem.WorldMesh;
							if (InventoryItem.EquipmentMaterial)
							{
								ActorMaterial = InventoryItem.EquipmentMaterial;
							}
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

void ABaseWorldActor::UpdateItemAmount()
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

void ABaseWorldActor::Server_InitiallizeItemData_Implementation()
{
	if (HasAuthority())
	{
		LoadItemFromList();
		OnRep_WorldMesh();
		OnRep_ActorMaterial();
		UpdateItemAmount();
	}

}

void ABaseWorldActor::OnRep_WorldMesh()
{
	StaticMesh->SetStaticMesh(WorldMesh);
}

void ABaseWorldActor::OnRep_ActorMaterial()
{
	if (ActorMaterial && StaticMesh)
	{
		StaticMesh->SetMaterial(0, ActorMaterial);
	}
}

void ABaseWorldActor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

}

bool ABaseWorldActor::OnActorUsed_Implementation(APlayerController* PlayerController)
{
	if (HasAuthority())
	{
		AMainGamePlayerController* Controller = Cast<AMainGamePlayerController>(PlayerController);
		if (Controller)
		{
			bool bAdded;
			Controller->InventoryManagementComponent->TryToAddItemToInventory(InventoryItem, Controller->CharacterInventoryComponent, bAdded, InventoryItem);
			if (bAdded)
			{
				Destroy();
			}
			return Super::OnActorUsed_Implementation(PlayerController);
		}
	}
	return false;
}


