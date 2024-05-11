// Fill out your copyright notice in the Description page of Project Settings.


#include "InventoryLayout.h"
#include "InventorySlot.h"
#include "Containers/Array.h"
#include "Equipment.h"
#include "DragWidget.h"
#include "DragItem.h"

UInventoryLayout::UInventoryLayout(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	
}


bool UInventoryLayout::OnDrop(FGeometry MyGeometry, FPointerEvent PointerEvent, UDragDropOperation* Operation)
{
	return true;
}





void UInventoryLayout::NativeConstruct()
{
	Super::NativeConstruct();
	
}

void UInventoryLayout::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	TArray<UInventorySlot*> EquipmentSlots;
	EquipmentSlots.Add(Equipment->InventorySlot_0);
	EquipmentSlots.Add(Equipment->InventorySlot_1);
	EquipmentSlots.Add(Equipment->InventorySlot_2);
	EquipmentSlots.Add(Equipment->InventorySlot_3);
	EquipmentSlots.Add(Equipment->InventorySlot_4);
	EquipmentSlots.Add(Equipment->InventorySlot_5);
	EquipmentSlots.Add(Equipment->InventorySlot_6);
	EquipmentSlots.Add(Equipment->InventorySlot_7);
	EquipmentSlots.Add(Equipment->InventorySlot_8);
	EquipmentSlots.Add(Equipment->InventorySlot_9);
	EquipmentSlots.Add(Equipment->InventorySlot_10);
	EquipmentSlots.Add(Equipment->InventorySlot_11);
	EquipmentSlots.Add(Equipment->InventorySlot_12);
	EquipmentSlots.Add(Equipment->InventorySlot_13);
	EquipmentSlots.Add(Equipment->InventorySlot_14);
	EquipmentSlots.Add(Equipment->InventorySlot_15);
	EquipmentSlots.Add(Equipment->InventorySlot_16);
	EquipmentSlots.Add(Equipment->InventorySlot_17);
	EquipmentSlots.Add(Equipment->InventorySlot_18);
	EquipmentSlots.Add(Equipment->InventorySlot_19);
	EquipmentSlots.Add(Equipment->InventorySlot_20);
	EquipmentSlots.Add(Equipment->InventorySlot_21);
	EquipmentSlots.Add(Equipment->InventorySlot_22);
	EquipmentSlots.Add(Equipment->InventorySlot_23);
	EquipmentSlots.Add(Equipment->InventorySlot_24);
	EquipmentSlots.Add(Equipment->InventorySlot_25);
	InventorySlots = EquipmentSlots;
}

bool UInventoryLayout::NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	Super::NativeOnDrop(InGeometry, InDragDropEvent, InOperation);
	if (UDragWidget* DragWidget = Cast<UDragWidget>(InOperation))
	{
		auto ChildWidget = CanvasPanel->AddChildToCanvas(DragWidget->WidgetToDrag);
		FVector2D NewSize = DragWidget->WidgetToDrag->GetDesiredSize();
		ChildWidget->SetSize(NewSize);
		FVector2D NewPosition = InGeometry.AbsoluteToLocal(InDragDropEvent.GetScreenSpacePosition());
		UE_LOG(LogTemp, Warning, TEXT("NewPosition: %s"), *NewPosition.ToString());
		FVector2D DragPosition = NewPosition - NewSize / 2;//DragWidget->DragOffset - NewSize/2 ;
		UE_LOG(LogTemp, Warning, TEXT("DragPosition: %s"), *DragPosition.ToString());
		ChildWidget->SetPosition(DragPosition);
		UE_LOG(LogTemp, Warning, TEXT("DragOffset: %s"), *DragWidget->DragOffset.ToString());
		return true;
	}
	if (UDragItem* DragItem = Cast<UDragItem>(InOperation))
	{
		int32 LocalDraggedSlot = DragItem->Index;
		if (DragItem->bIsDraggedFromInventory)
		{
			IHUDInterface::Execute_UIDropInventoryItem(GetOwningPlayer(), LocalDraggedSlot);
			return true;
		}
		if (DragItem->bIsDraggedFromContainer)
		{
			return true;
		}
		if (DragItem->bIsDraggedFromHotbar)
		{
			IHUDInterface::Execute_UIClearHotbarItem(GetOwningPlayer(), LocalDraggedSlot);
			return true;
		}
	}
	return false;
}
