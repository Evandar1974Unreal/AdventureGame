// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "InventoryLayout.generated.h"

/**
 *
 */
UCLASS()
class TESTPROJECT_API UInventoryLayout : public UUserWidget
{
	GENERATED_BODY()

	UInventoryLayout(const FObjectInitializer& ObjectInitializer);

	
	bool OnDrop(FGeometry MyGeometry, FPointerEvent PointerEvent, UDragDropOperation* Operation);

public:

	class UCanvasPanel* CanvasPanel;
	class UHotbar* Hotbar;
	class UInventory* Inventory;
	class UEquipment* Equipment;
	class UContainer* Container;
	TArray<class UInventorySlot*> InventorySlots;	
};
