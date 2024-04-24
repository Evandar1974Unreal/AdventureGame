// Fill out your copyright notice in the Description page of Project Settings.
#include "Container.h"
#include "HUDInterface.h"
#include "DraggedItem.h"
#include "DragItem.h"
#include "DragWidget.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Components/Button.h"
#include "AdventureGamePlayerController.h"

UContainer::UContainer(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{


	
}

FString UContainer::GetTileText()
{
	return ContainerName.ToString().ToUpper();
}

void UContainer::NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation)
{
	Super::NativeOnDragDetected(InGeometry, InMouseEvent, OutOperation);
	DragWindOffset = InGeometry.AbsoluteToLocal(InMouseEvent.GetScreenSpacePosition());
	UDragWidget* DragOperation = NewObject<UDragWidget>();
	DragOperation->WidgetToDrag = this;
	DragOperation->DragOffset = DragWindOffset;
	DragOperation->DefaultDragVisual = this;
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
	AAdventureGamePlayerController* PC = Cast<AAdventureGamePlayerController>(ControllerReference);
	if (PC)
	{
		PC->UISetIsMouseOverUI(true);
	}	
}

void UContainer::NativeOnMouseLeave(const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseLeave(InMouseEvent);
	AAdventureGamePlayerController* PC = Cast<AAdventureGamePlayerController>(ControllerReference);
	if (PC)
	{
		PC->UISetIsMouseOverUI(false);
	}
}

void UContainer::NativeConstruct()
{
	Super::NativeConstruct();
	ControllerReference = GetOwningPlayer();	
	CloseButton->OnClicked.AddDynamic(this, &UContainer::OnCloseButtonClicked);
}

bool UContainer::NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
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
	AAdventureGamePlayerController* PC = Cast<AAdventureGamePlayerController>(ControllerReference);
	if (PC)
	{
		PC->UICloseContainer();
	}
}

FString UContainer::GetTitleText()
{
	FString TitleText = "";
	return TitleText;
}
