// Fill out your copyright notice in the Description page of Project Settings.


#include "Hotbar.h"
#include "UMG/Public/Blueprint/WidgetBlueprintLibrary.h"
#include "DragWidget.h"
#include "DragItem.h"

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
	FVector2D DropWindowOffset = InGeometry.AbsoluteToLocal(InMouseEvent.GetScreenSpacePosition());
	UDragItem* Operation = NewObject<UDragItem>(this, UDragItem::StaticClass());
	UDragWidget* DragWidget = NewObject<UDragWidget>(this, UDragWidget::StaticClass());
	if (DragWidget)
	{
		DragWidget->DefaultDragVisual = this;
		DragWidget->Pivot = EDragPivot::CenterCenter;
		DragWidget->Offset = FVector2D(0,0);
		DragWidget->Payload = this;
		DragWidget->DragOffset = DropWindowOffset;
		
	}
	RemoveFromParent();
	OutOperation = DragWidget;
}

bool UHotbar::NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	Super::NativeOnDrop(InGeometry, InDragDropEvent, InOperation);
	UDragItem* DragItem = Cast<UDragItem>(InOperation);
	if (!DragItem)
	{
		return false;
	}
	return !DragItem->bIsDraggedFromHotbar;

}

FReply UHotbar::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
	if (bIsHotbarlocked)
	{
		return FReply::Handled();
	}
	FEventReply ReplyResult = UWidgetBlueprintLibrary::DetectDragIfPressed(InMouseEvent, this, EKeys::LeftMouseButton);
	return ReplyResult.NativeReply;
}
