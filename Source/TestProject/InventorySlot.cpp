// Fill out your copyright notice in the Description page of Project Settings.


#include "InventorySlot.h"
#include "HUDInterface.h"
#include "DraggedItem.h"
#include "DragItem.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "ToolTip.h"

UInventorySlot::UInventorySlot(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{

}

ESlateVisibility UInventorySlot::GetBorderVisibility()
{
	ESlateVisibility LocalVisibility = ESlateVisibility::Visible;
	return LocalVisibility;
}

FString UInventorySlot::GetAmmountText()
{
	FString Text = FString();
	return Text;
}

FLinearColor* UInventorySlot::GetBorderColor()
{
	FLinearColor* Color = new FLinearColor();
	return Color;
}

ESlateVisibility UInventorySlot::GetBackgroundVisibility()
{
	ESlateVisibility LocalVisibility = ESlateVisibility::Visible;
	return LocalVisibility;
}

UUserWidget* UInventorySlot::GetToolTipWidget()
{
	UToolTip* Widget = CreateWidget<UToolTip>(this, UToolTip::StaticClass());
	return Widget;
}

FSlateBrush* UInventorySlot::GetIconBrush()
{
	FSlateBrush* Brush = new FSlateBrush();
	return Brush;
}

void UInventorySlot::NativeConstruct()
{
	Super::NativeConstruct();
	ControllerReference = GetOwningPlayer();

}

void UInventorySlot::NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseEnter(InGeometry, InMouseEvent);
	bIsHovered = ItemInformation.Icon->IsValidLowLevel();

}

void UInventorySlot::NativeOnMouseLeave(const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseLeave(InMouseEvent);
	bIsHovered = false;

}

void UInventorySlot::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (!bIsHovered) { bIsRightButtonDown = false; return; }
	if (!bIsRightButtonDown) { return; }
	bIsRightButtonDown = false;
	bIsHovered = false;
	IHUDInterface* Interface = Cast<IHUDInterface>(ControllerReference);
	if (Interface == nullptr) { return; }
	Interface->UIUseInventoryItem(Index);

}

void UInventorySlot::NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation)
{
	Super::NativeOnDragDetected(InGeometry, InMouseEvent, OutOperation);
	if (!ItemInformation.Icon->IsValidLowLevel()) { OutOperation = nullptr; return; }
	UDraggedItem* DraggedItem = CreateWidget<UDraggedItem>(this, UDraggedItem::StaticClass());
	DraggedItem->DraggedItemInformation = ItemInformation;
	UDragItem* Operation = NewObject<UDragItem>(this, UDragItem::StaticClass());
	Operation->DefaultDragVisual = DraggedItem;
	Operation->DraggedItemInformation = ItemInformation;
	Operation->Index = Index;
	Operation->bIsDraggedFromInventory = true;
	OutOperation = Operation;
}

bool UInventorySlot::NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	Super::NativeOnDrop(InGeometry, InDragDropEvent, InOperation);
	UDragItem* Operation = Cast<UDragItem>(InOperation);
	if (Operation == nullptr) { return false; }
	int32 localDragedSlotIndex = Operation->Index;
	IHUDInterface* Interface = Cast<IHUDInterface>(ControllerReference);
	if (Operation->bIsDraggedFromInventory)
	{
		if (localDragedSlotIndex < (uint8)E_EquipmentSlot::ES_TotalCount)
		{
			if (Interface == nullptr) { return false; }
			Interface->UIUnequipInventoryItem(localDragedSlotIndex, Index);
			return true;
		}
		if (Index < (uint8)E_EquipmentSlot::ES_TotalCount)
		{
			if (Interface == nullptr) { return false; }
			Interface->UIEquipInventoryItem(localDragedSlotIndex, Index);
			return true;
		}
		if (Interface == nullptr) { return false; }
		bool bIsShiftKeyDown;
		Interface->UIGetIsShiftKeyDown(bIsShiftKeyDown);
		if (bIsShiftKeyDown)
		{
			Interface->UISplitInventoryItem(localDragedSlotIndex, Index, 1);
			return true;
		}
		Interface->UIMoveInventoryItem(localDragedSlotIndex, Index);
		return true;
	}
	if (Operation->bIsDraggedFromContainer)
	{
		if (Index < (uint8)E_EquipmentSlot::ES_TotalCount)
		{
			Interface->UIEquipFromContainer(localDragedSlotIndex, Index);
			return true;
		}
		Interface->UITakeContainerItem(localDragedSlotIndex, Index);
	}
	return false;
}

FReply UInventorySlot::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
	bIsRightButtonDown = InMouseEvent.IsMouseButtonDown(EKeys::RightMouseButton);
	FEventReply ReplyResult = UWidgetBlueprintLibrary::DetectDragIfPressed(InMouseEvent, this, EKeys::LeftMouseButton);
	return bIsRightButtonDown ? FReply::Handled() : ReplyResult.NativeReply;
}

FReply UInventorySlot::NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseButtonUp(InGeometry, InMouseEvent);
	bIsRightButtonDown = InMouseEvent.IsMouseButtonDown(EKeys::RightMouseButton);
	return FReply::Unhandled();
}

FReply UInventorySlot::NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseMove(InGeometry, InMouseEvent);
	bIsHovered = ItemInformation.Icon->IsValidLowLevel()? true : false;
	return FReply::Unhandled();
}
