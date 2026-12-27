// Fill out your copyright notice in the Description page of Project Settings.


#include "InventoryLayoutWidget.h"
#include "InventorySlotWidget.h"
#include "Containers/Array.h"
#include "EquipmentWidget.h"
#include "DragWidgetOp.h"
#include "DragItemOp.h"
#include "GeneratedCampaign.h"

UInventoryLayoutWidget::UInventoryLayoutWidget(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	
}


bool UInventoryLayoutWidget::OnDrop(FGeometry MyGeometry, FPointerEvent PointerEvent, UDragDropOperation* Operation)
{
	return true;
}
void UInventoryLayoutWidget::NativeConstruct()
{
	Super::NativeConstruct();
	
}

void UInventoryLayoutWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	TArray<UInventorySlotWidget*> EquipmentSlots;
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

bool UInventoryLayoutWidget::NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	Super::NativeOnDrop(InGeometry, InDragDropEvent, InOperation);
	if (UDragWidgetOp* DragWidget = Cast<UDragWidgetOp>(InOperation))
	{
		auto ChildWidget = CanvasPanel->AddChildToCanvas(DragWidget->WidgetToDrag);
		FVector2D NewSize = DragWidget->WidgetToDrag->GetDesiredSize();
		ChildWidget->SetSize(NewSize);
		FVector2D NewPosition = InGeometry.AbsoluteToLocal(InDragDropEvent.GetScreenSpacePosition());
		FVector2D DragPosition = NewPosition - NewSize / 2;
		ChildWidget->SetPosition(DragPosition);
		return true;
	}
	if (UDragItemOp* DragItem = Cast<UDragItemOp>(InOperation))
	{
		if (AGeneratedCampaignController* Campaign = Cast<AGeneratedCampaignController>(GetOwningPlayer()); Campaign && !Campaign->ValidateDrag(DragItem)) { return false; }
		int32 LocalDraggedSlot = DragItem->Index;
		if (DragItem->bIsDraggedFromInventory)
		{
			IMainHUDInterface::Execute_UIDropInventoryItem(GetOwningPlayer(), LocalDraggedSlot);
			return true;
		}
		if (DragItem->bIsDraggedFromContainer)
		{
			return true;
		}
		if (DragItem->bIsDraggedFromHotbar)
		{
			IMainHUDInterface::Execute_UIClearHotbarItem(GetOwningPlayer(), LocalDraggedSlot);
			return true;
		}
	}
	return false;
}
