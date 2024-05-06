// Fill out your copyright notice in the Description page of Project Settings.


#include "InventoryComponent.h"

// Sets default values for this component's properties
UInventoryComponent::UInventoryComponent()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = true;

	// ...

}


// Called when the game starts
void UInventoryComponent::BeginPlay()
{
	Super::BeginPlay();

	// ...

}


// Called every frame
void UInventoryComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// ...
}

void UInventoryComponent::Server_InitInventory_Implementation(int32 InventorySize)
{
	InitInventory(InventorySize);
}

bool UInventoryComponent::Server_InitInventory_Validate(int32 InventorySize)
{
	return true;
}

bool UInventoryComponent::InitInventory(int32 InventorySize)
{
	UE_LOG(LogTemp, Warning, TEXT("Init Container Inventory"));
	Inventory.Empty();
	for (int32 i = 0; i < InventorySize; i++)
	{
		UE_LOG (LogTemp, Warning, TEXT("Adding Container Item %d"),i);
		Inventory.Add(F_InventoryItem());
	}
	return true;
}

F_InventoryItem UInventoryComponent::GetInventoryItem(int32 Index)
{
	F_InventoryItem item = Inventory[Index];
	return ItemIsValid(item) ? item : F_InventoryItem();

}

bool UInventoryComponent::SetInventoryItem(int32 Index, F_InventoryItem Item)
{
	Inventory[Index] = Item;
	return true;
}

bool UInventoryComponent::ClearInventoryItem(int32 Index)
{
	if (ItemIsValid(Inventory[Index]))
	{
		Inventory[Index] = F_InventoryItem();
		return true;
	}
	return false;
}

void UInventoryComponent::GetEmptyInventorySpace(int32& Index, bool& bFound)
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

int32 UInventoryComponent::GetInventoryItemCount()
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

bool UInventoryComponent::IncreaseInventorySize(int32 Amount)
{
	for (int32 i = 0; i < Amount; i++)
	{
		Inventory.Add(F_InventoryItem());
	}
	return true;
}

bool UInventoryComponent::DecreaseInventorySize(int32 Amount)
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

bool UInventoryComponent::LoadInventoryItems(TArray<F_InventoryItem> InventoryItems, int32 InventorySize)
{
	Inventory.Empty();
	for (int32 i = 0; i < InventorySize-1; i++)
	{
		Inventory.Add(F_InventoryItem());
	}
	for (int32 i = 0; i < InventoryItems.Num(); i++)
	{
		SetInventoryItem(i, InventoryItems[i]);
	}
	return true;
}

void UInventoryComponent::GetInventoryItems(TArray<F_InventoryItem>& InventoryItems)
{
	InventoryItems = Inventory;
}

bool UInventoryComponent::ItemIsValid(F_InventoryItem Item)
{
	if (Item.Icon != nullptr)
	{
		return true;
	}
	return false;
}

