// Fill out your copyright notice in the Description page of Project Settings.
#include "ContainerWidget.h"
#include "MainHUDInterface.h"
#include "DraggedItemWidget.h"
#include "DragItemOp.h"
#include "DragWidgetOp.h"
#include "Components/TextBlock.h"
#include "Components/CanvasPanel.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Components/Button.h"
#include "MainGamePlayerController.h"
#include <Blueprint/SlateBlueprintLibrary.h>

UContainerWidget::UContainerWidget(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{


	
}

FText UContainerWidget::GetTitleText()
{
	return FText::FromString(ContainerName.ToString().ToUpper());
}

ESlateVisibility UContainerWidget::GetContainerVisibility()
{
	return ContainerVisibility;
}

void UContainerWidget::NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation)
{
	Super::NativeOnDragDetected(InGeometry, InMouseEvent, OutOperation);
	DragWindOffset = InGeometry.AbsoluteToLocal(InMouseEvent.GetScreenSpacePosition());
	UDragWidgetOp* DragOperation = NewObject<UDragWidgetOp>();
	DragOperation->WidgetToDrag = this;
	DragOperation->DragOffset = DragWindOffset;
	DragOperation->DefaultDragVisual = this;
	DragOperation->Payload = this;
	DragOperation->Pivot = EDragPivot::CenterCenter;
	RemoveFromParent();
	OutOperation = DragOperation;
		
}

FReply UContainerWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
	FEventReply ReplyResult = UWidgetBlueprintLibrary::DetectDragIfPressed(InMouseEvent, this, EKeys::LeftMouseButton);
	return bIsWindowLocked ? FReply::Handled() : ReplyResult.NativeReply;
	
}

void UContainerWidget::NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseEnter(InGeometry, InMouseEvent);
	if (ControllerReference->Implements<UMainHUDInterface>())
	{
		IMainHUDInterface::Execute_UISetIsMouseOverUI(ControllerReference, true);
	}	
}

void UContainerWidget::NativeOnMouseLeave(const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseLeave(InMouseEvent);
	if (ControllerReference->Implements<UMainHUDInterface>())
	{
		IMainHUDInterface::Execute_UISetIsMouseOverUI(ControllerReference, false);
	}
}

void UContainerWidget::NativeConstruct()
{
	Super::NativeConstruct();
	ControllerReference = Cast<AMainGamePlayerController>(GetOwningPlayer());
	CloseButton->OnClicked.AddDynamic(this, &UContainerWidget::OnCloseButtonClicked);
	Title->TextDelegate.BindUFunction(this, "GetTitleText");
	Title->SynchronizeProperties();
	CanvasPanel->VisibilityDelegate.BindUFunction(this, "GetContainerVisibility");
	CanvasPanel->SynchronizeProperties();
}

bool UContainerWidget::NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	Super::NativeOnDrop(InGeometry, InDragDropEvent, InOperation);
	UDragItemOp* DraggedItem = Cast<UDragItemOp>(InOperation);
	if (DraggedItem)
	{
		return ContainerVisibility == ESlateVisibility::Visible;
	}
	return false;
}

void UContainerWidget::OnCloseButtonClicked()
{
	if (ControllerReference->Implements<UMainHUDInterface>())
	{
		IMainHUDInterface::Execute_UICloseContainer(ControllerReference);
	}
}
