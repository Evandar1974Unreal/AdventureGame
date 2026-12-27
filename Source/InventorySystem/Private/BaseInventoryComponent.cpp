// Fill out your copyright notice in the Description page of Project Settings.


#include "BaseInventoryComponent.h"

// Sets default values for this component's properties
UBaseInventoryComponent::UBaseInventoryComponent()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = true;

	// ...

}


// Called when the game starts
void UBaseInventoryComponent::BeginPlay()
{
	Super::BeginPlay();

	// ...

}


// Called every frame
void UBaseInventoryComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// ...
}

void UBaseInventoryComponent::Server_InitInventory_Implementation(int32 InventorySize)
{
	InitInventory(InventorySize);
}

bool UBaseInventoryComponent::Server_InitInventory_Validate(int32 InventorySize)
{
	return true;
}

bool UBaseInventoryComponent::InitInventory(int32 InventorySize)
{
	Inventory.Empty();
	for (int32 i = 0; i < InventorySize; i++)
	{
		Inventory.Add(F_InventoryItem());
	}
	return true;
}

F_InventoryItem UBaseInventoryComponent::GetInventoryItem(int32 Index)
{
	if (!Inventory.IsValidIndex(Index)) { UE_LOG(LogTemp, Warning, TEXT("Invalid inventory read index %d"), Index); return F_InventoryItem(); }
	F_InventoryItem item = Inventory[Index];
	return ItemIsValid(item) ? item : F_InventoryItem();

}

bool UBaseInventoryComponent::SetInventoryItem(int32 Index, F_InventoryItem Item)
{
	if (!Inventory.IsValidIndex(Index)) { UE_LOG(LogTemp, Warning, TEXT("Invalid inventory write index %d"), Index); return false; }
	Inventory[Index] = Item;
	return true;
}

bool UBaseInventoryComponent::ClearInventoryItem(int32 Index)
{
	if (!Inventory.IsValidIndex(Index)) { UE_LOG(LogTemp, Warning, TEXT("Invalid inventory clear index %d"), Index); return false; }
	if (ItemIsValid(Inventory[Index]))
	{
		Inventory[Index] = F_InventoryItem();
		return true;
	}
	return false;
}

void UBaseInventoryComponent::GetEmptyInventorySpace(int32& Index, bool& bFound)
{
	for (int32 i = 0; i < Inventory.Num(); i++)
	{
		if (!ItemIsValid(Inventory[i]))
		{
			Index = i;
			bFound = true;
			return;
		}
	}
	bFound = false;
	Index = -1;
}

int32 UBaseInventoryComponent::GetInventoryItemCount()
{
	int32 count = 0;
	for (int32 i = 0; i < Inventory.Num(); i++)
	{
		if (ItemIsValid(Inventory[i]))
		{
			count++;
		}
	}
	return count;
}

bool UBaseInventoryComponent::IncreaseInventorySize(int32 Amount)
{
	for (int32 i = 0; i < Amount; i++)
	{
		Inventory.Add(F_InventoryItem());
	}
	return true;
}

bool UBaseInventoryComponent::DecreaseInventorySize(int32 Amount)
{
	TArray<int32> indexes;
	int32 firstIndex = Inventory.Num() - Amount;
	int32 lastIndex = Inventory.Num() - 1;
	for (int32 i = firstIndex; i <= lastIndex; i++)
	{
		indexes.Add(i);
	}
	for (int32 i = 0; i < indexes.Last(); i++)
	{
		Inventory.RemoveAt(indexes[indexes.Last() - i]);
	}
	return true;

}

bool UBaseInventoryComponent::LoadInventoryItems(TArray<F_InventoryItem> InventoryItems, int32 InventorySize)
{
	if (InventorySize < 0 || InventoryItems.Num() > InventorySize) { UE_LOG(LogTemp, Warning, TEXT("Inventory load exceeds available slots.")); return false; }
	Inventory.Init(F_InventoryItem(), InventorySize);
	for (int32 i = 0; i < InventoryItems.Num(); i++)
	{
		SetInventoryItem(i, InventoryItems[i]);
	}
	return true;
}

void UBaseInventoryComponent::GetInventoryItems(TArray<F_InventoryItem>& InventoryItems)
{
	InventoryItems = Inventory;
}

bool UBaseInventoryComponent::ItemIsValid(F_InventoryItem Item)
{
	if (Item.Icon != nullptr)
	{
		return true;
	}
	return false;
}

