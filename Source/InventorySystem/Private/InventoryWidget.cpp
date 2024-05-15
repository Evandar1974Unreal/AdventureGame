// Fill out your copyright notice in the Description page of Project Settings.


#include "InventoryWidget.h"
#include "InventorySlotWidget.h"
#include "ItemToolTip.h"
#include "DraggedItemWidget.h"
#include "DragItemOp.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Engine/Texture2D.h"
#include "MainHUDInterface.h"
#include "ContainerWidget.h"
#include "ContainerSlotWidget.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/CanvasPanel.h"
#include "GameFramework/PlayerController.h"
#include "MainGamePlayerController.h"
#include "DragWidgetOp.h"
#include <Blueprint/SlateBlueprintLibrary.h>
UInventoryWidget::UInventoryWidget(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{

}

void UInventoryWidget::OnClickedCloseButton()
{
	if (ControllerReference->Implements<UMainHUDInterface>())
	{
		IMainHUDInterface::Execute_UICloseInventory(ControllerReference);
	}
}

FText UInventoryWidget::GetCurrencyText()
{
	int32 Gold = 0, Dmg = 0, Arm, Str, Dex, Int, InvSize = 0;
	if (ControllerReference->Implements<UMainHUDInterface>())
	{
		IMainHUDInterface::Execute_UIGetPlayerStats(ControllerReference, Gold, Dmg, Arm, Str, Dex, Int, InvSize);
	}
	return FText::FromString(FString::Printf(TEXT("%d Gold"), Gold));
}



ESlateVisibility UInventoryWidget::GetInventoryVisibility()
{
	return InventoryVisable;
}

void UInventoryWidget::NativeConstruct()
{
	Super::NativeConstruct();
	ControllerReference = Cast<AMainGamePlayerController>(GetOwningPlayer());
	CloseButton->OnClicked.AddDynamic(this, &UInventoryWidget::OnClickedCloseButton);
	GoldText->TextDelegate.BindUFunction(this, "GetCurrencyText");
	GoldText->SynchronizeProperties();
	CanvasPanel->VisibilityDelegate.BindUFunction(this, "GetInventoryVisibility");
	CanvasPanel->SynchronizeProperties();
	
}

void UInventoryWidget::NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation)
{
	Super::NativeOnDragDetected(InGeometry, InMouseEvent, OutOperation);
	InventoryOffset = InGeometry.AbsoluteToLocal(InMouseEvent.GetScreenSpacePosition());
	UDragWidgetOp* DragOperation = NewObject<UDragWidgetOp>();
	DragOperation->WidgetToDrag = this;
	DragOperation->DragOffset = InventoryOffset;
	DragOperation->DefaultDragVisual = this;
	DragOperation->Pivot = EDragPivot::CenterCenter;
	DragOperation->Offset = FVector2D(0, 0);
	RemoveFromParent();
	OutOperation = DragOperation;
}

bool UInventoryWidget::NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	Super::NativeOnDrop(InGeometry, InDragDropEvent, InOperation);
	UDragItemOp* DraggedItem = Cast<UDragItemOp>(InOperation);
	if (DraggedItem)
	{
		return InventoryVisable == ESlateVisibility::Visible;
	}
	return false;
}

FReply UInventoryWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
	FEventReply ReplyResult = UWidgetBlueprintLibrary::DetectDragIfPressed(InMouseEvent, this, EKeys::LeftMouseButton);
	return bIsWindowLocked ? FReply::Handled() : ReplyResult.NativeReply;

}

void UInventoryWidget::NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseEnter(InGeometry, InMouseEvent);
	if (ControllerReference->Implements<UMainHUDInterface>())
	{
		IMainHUDInterface::Execute_UISetIsMouseOverUI(ControllerReference, true);
	}
}

void UInventoryWidget::NativeOnMouseLeave(const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseLeave(InMouseEvent);
	if (ControllerReference->Implements<UMainHUDInterface>())
	{
		IMainHUDInterface::Execute_UISetIsMouseOverUI(ControllerReference, false);
	}
}


