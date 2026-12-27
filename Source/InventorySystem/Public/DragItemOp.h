// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GlobalValues.h"
#include "Blueprint/DragDropOperation.h"
#include "DragItemOp.generated.h"

/**
 * 
 */
UCLASS()
class INVENTORYSYSTEM_API UDragItemOp : public UDragDropOperation
{
	GENERATED_BODY()
public:
	UDragItemOp(const FObjectInitializer& ObjectInitializer);
	F_ItemInformation DraggedItemInformation = F_ItemInformation();
	int32 Index = 0;
	bool bIsDraggedFromInventory = false;
	bool bIsDraggedFromContainer = false;
	bool bIsDraggedFromHotbar = false;
	FGuid SourceDroidId;
	TWeakObjectPtr<class AGeneratedChest> SourceChest;
	uint32 ChestSession = 0;
	F_InventoryItem ChestSourceSnapshot;
	bool HasChestSourceSnapshot = false;
};
