// Fill out your copyright notice in the Description page of Project Settings.


#include "Inventory.h"
#include "InventorySlot.h"
#include "ToolTip.h"
#include "DraggedItem.h"
#include "DragItem.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Engine/Texture2D.h"
#include "HUDInterface.h"
#include "Container.h"
#include "ContainerSlot.h"
#include "Components/Button.h"
#include "GameFramework/PlayerController.h"
#include "AdventureGamePlayerController.h"
#include "DragWidget.h"
UInventory::UInventory(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{

}

void UInventory::OnClickedCloseButton()
{
	if (ControllerReference->Implements<UHUDInterface>())
	{
		IHUDInterface::Execute_UICloseInventory(ControllerReference);
	}
}

FString UInventory::GetCurrencyText()
{
	return "0";
}

void UInventory::NativeConstruct()
{
	Super::NativeConstruct();
	ControllerReference =Cast<AAdventureGamePlayerController>(GetOwningPlayer());
	CloseButton->OnClicked.AddDynamic(this, &UInventory::OnClickedCloseButton);
	
}

void UInventory::NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation)
{
	Super::NativeOnDragDetected(InGeometry, InMouseEvent, OutOperation);
	InventoryOffset = InGeometry.AbsoluteToLocal(InMouseEvent.GetScreenSpacePosition());
	UDragWidget* DragOperation = NewObject<UDragWidget>();
	DragOperation->WidgetToDrag = this;
	DragOperation->DragOffset = InventoryOffset;
	DragOperation->DefaultDragVisual = this;
	RemoveFromParent();
	OutOperation = DragOperation;
}

bool UInventory::NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	Super::NativeOnDrop(InGeometry, InDragDropEvent, InOperation);
	UDragItem* DraggedItem = Cast<UDragItem>(InOperation);
	if (DraggedItem)
	{
		return InventoryVisable == ESlateVisibility::Visible;
	}
	return false;
}

FReply UInventory::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
	FEventReply ReplyResult = UWidgetBlueprintLibrary::DetectDragIfPressed(InMouseEvent, this, EKeys::LeftMouseButton);
	return bIsWindowLocked ? FReply::Handled() : ReplyResult.NativeReply;

}

void UInventory::NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseEnter(InGeometry, InMouseEvent);
	if (ControllerReference->Implements<UHUDInterface>())
	{
		IHUDInterface::Execute_UISetIsMouseOverUI(ControllerReference, true);
	}
}

void UInventory::NativeOnMouseLeave(const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseLeave(InMouseEvent);
	if (ControllerReference->Implements<UHUDInterface>())
	{
		IHUDInterface::Execute_UISetIsMouseOverUI(ControllerReference, false);
	}
}
