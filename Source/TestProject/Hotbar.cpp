// Fill out your copyright notice in the Description page of Project Settings.


#include "Hotbar.h"

UHotbar::UHotbar(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{

}

void UHotbar::NativeConstruct()
{
	Super::NativeConstruct();
	HotbarSlots.Add(HotbarSlot_0);
	HotbarSlots.Add(HotbarSlot_1);
	HotbarSlots.Add(HotbarSlot_2);
	HotbarSlots.Add(HotbarSlot_3);
	HotbarSlots.Add(HotbarSlot_4);
	HotbarSlots.Add(HotbarSlot_5);
	HotbarSlots.Add(HotbarSlot_6);
	HotbarSlots.Add(HotbarSlot_7);
}

void UHotbar::NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation)
{
	Super::NativeOnDragDetected(InGeometry, InMouseEvent, OutOperation);

}

bool UHotbar::NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	Super::NativeOnDrop(InGeometry, InDragDropEvent, InOperation);
	return false;
}

FReply UHotbar::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
	return FReply::Handled();
}
