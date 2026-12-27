// Fill out your copyright notice in the Description page of Project Settings.


#include "HotbarWidget.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "DragWidgetOp.h"
#include "DragItemOp.h"

UHotbarWidget::UHotbarWidget(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{

}

void UHotbarWidget::NativeConstruct()
{
	Super::NativeConstruct();
	ControllerReference = GetOwningPlayer();
	HotbarSlots.Add(HotbarSlot_0);
	HotbarSlots.Add(HotbarSlot_1);
	HotbarSlots.Add(HotbarSlot_2);
	HotbarSlots.Add(HotbarSlot_3);
	HotbarSlots.Add(HotbarSlot_4);
	HotbarSlots.Add(HotbarSlot_5);
	HotbarSlots.Add(HotbarSlot_6);
	HotbarSlots.Add(HotbarSlot_7);
}

void UHotbarWidget::NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation)
{
	Super::NativeOnDragDetected(InGeometry, InMouseEvent, OutOperation);
	FVector2D DropWindowOffset = InGeometry.AbsoluteToLocal(InMouseEvent.GetScreenSpacePosition());
	UDragItemOp* Operation = NewObject<UDragItemOp>(this, UDragItemOp::StaticClass());
	UDragWidgetOp* DragWidget = NewObject<UDragWidgetOp>(this, UDragWidgetOp::StaticClass());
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

bool UHotbarWidget::NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	Super::NativeOnDrop(InGeometry, InDragDropEvent, InOperation);
	UDragItemOp* DragItem = Cast<UDragItemOp>(InOperation);
	if (!DragItem)
	{
		return false;
	}
	return !DragItem->bIsDraggedFromHotbar;

}

FReply UHotbarWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
	if (bIsHotbarlocked)
	{
		return FReply::Handled();
	}
	FEventReply ReplyResult = UWidgetBlueprintLibrary::DetectDragIfPressed(InMouseEvent, this, EKeys::LeftMouseButton);
	return ReplyResult.NativeReply;
}
