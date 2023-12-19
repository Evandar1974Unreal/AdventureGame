// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Globals.h"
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
	F_ItemInformation DraggedItemInformation;
	int32 Index;
	bool bIsDraggedFromInventory;
	bool bIsDraggedFromContainer;
	bool bIsDraggedFromHotbar;
};
