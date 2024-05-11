// Fill out your copyright notice in the Description page of Project Settings.
#include "Container.h"
#include "HUDInterface.h"
#include "DraggedItem.h"
#include "DragItem.h"
#include "DragWidget.h"
#include "Components/TextBlock.h"
#include "Components/CanvasPanel.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Components/Button.h"
#include "AdventureGamePlayerController.h"
#include <Blueprint/SlateBlueprintLibrary.h>

UContainer::UContainer(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{


	
}

FText UContainer::GetTitleText()
{
	return FText::FromString(ContainerName.ToString().ToUpper());
}

ESlateVisibility UContainer::GetContainerVisibility()
{
	return ContainerVisibility;
}

void UContainer::NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation)
{
	Super::NativeOnDragDetected(InGeometry, InMouseEvent, OutOperation);
	DragWindOffset = InGeometry.AbsoluteToLocal(InMouseEvent.GetScreenSpacePosition());

	UDragWidget* DragOperation = NewObject<UDragWidget>();
	DragOperation->WidgetToDrag = this;
	DragOperation->DragOffset = DragWindOffset;
	DragOperation->DefaultDragVisual = this;
	DragOperation->Payload = this;
	DragOperation->Pivot = EDragPivot::CenterCenter;
	RemoveFromParent();
	OutOperation = DragOperation;
		
}

FReply UContainer::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
	FEventReply ReplyResult = UWidgetBlueprintLibrary::DetectDragIfPressed(InMouseEvent, this, EKeys::LeftMouseButton);
	return bIsWindowLocked ? FReply::Handled() : ReplyResult.NativeReply;
	
}

void UContainer::NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseEnter(InGeometry, InMouseEvent);
	if (ControllerReference->Implements<UHUDInterface>())
	{
		IHUDInterface::Execute_UISetIsMouseOverUI(ControllerReference, true);
	}	
}

void UContainer::NativeOnMouseLeave(const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseLeave(InMouseEvent);
	if (ControllerReference->Implements<UHUDInterface>())
	{
		IHUDInterface::Execute_UISetIsMouseOverUI(ControllerReference, false);
	}
}

void UContainer::NativeConstruct()
{
	Super::NativeConstruct();
	ControllerReference = Cast<AAdventureGamePlayerController>(GetOwningPlayer());
	CloseButton->OnClicked.AddDynamic(this, &UContainer::OnCloseButtonClicked);
	Title->TextDelegate.BindUFunction(this, "GetTitleText");
	Title->SynchronizeProperties();
	CanvasPanel->VisibilityDelegate.BindUFunction(this, "GetContainerVisibility");
	CanvasPanel->SynchronizeProperties();
}

bool UContainer::NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	UE_LOG(LogTemp, Warning, TEXT("Container Drop"));
	Super::NativeOnDrop(InGeometry, InDragDropEvent, InOperation);
	UDragItem* DraggedItem = Cast<UDragItem>(InOperation);
	if (DraggedItem)
	{
		return ContainerVisibility == ESlateVisibility::Visible;
	}
	return false;
}

void UContainer::OnCloseButtonClicked()
{
	if (ControllerReference->Implements<UHUDInterface>())
	{
		IHUDInterface::Execute_UICloseContainer(ControllerReference);
	}
}
//
//void UContainer::NativeOnDragCancelled(const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
//{
//	Super::NativeOnDragCancelled(InDragDropEvent, InOperation);
//	auto DraggedWidget = Cast<UDragWidget>(InOperation);
//	if (DraggedWidget)
//	{
//		FString event = *InDragDropEvent.ToText().ToString();
//		FVector2D offset = DraggedWidget->DragOffset;
//		FVector2D ssp = InDragDropEvent.GetScreenSpacePosition();
//		FVector2D pixelPosition;
//		FVector2D ViewPosition;
//		USlateBlueprintLibrary::AbsoluteToViewport(this, ssp, pixelPosition, ViewPosition);
//		UUserWidget* DisplayWidget = Cast<UUserWidget>(InOperation->Payload);
//		DisplayWidget->AddToViewport();
//		DisplayWidget->SetPositionInViewport(pixelPosition);
//	}
//}
