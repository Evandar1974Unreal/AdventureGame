// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "InventorySystem/Public/GlobalValues.h"
#include "Blueprint/DragDropOperation.h"
#include "DragItem.generated.h"

/**
 * 
 */
UCLASS()
class TESTPROJECT_API UDragItem : public UDragDropOperation
{
	GENERATED_BODY()
public:
	UDragItem(const FObjectInitializer& ObjectInitializer);
	F_ItemInformation DraggedItemInformation = F_ItemInformation();
	int32 Index = 0;
	bool bIsDraggedFromInventory = false;
	bool bIsDraggedFromContainer = false;
	bool bIsDraggedFromHotbar = false;
};
