// Fill out your copyright notice in the Description page of Project Settings.


#include "InventoryLayout.h"

UInventoryLayout::UInventoryLayout(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{

}


bool UInventoryLayout::OnDrop(FGeometry MyGeometry, FPointerEvent PointerEvent, UDragDropOperation* Operation)
{
	return true;
}
