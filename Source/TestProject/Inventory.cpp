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
UInventory::UInventory(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{

}

void UInventory::OnClickedCloseButton()
{
	AAdventureGamePlayerController* PC = Cast<AAdventureGamePlayerController>(ControllerReference);
	if (PC)
	{
		PC->UICloseInventory();
	}
}

FString UInventory::GetCurrencyText()
{
	return "0";
}

void UInventory::NativeConstruct()
{
	Super::NativeConstruct();

	ControllerReference = GetOwningPlayer();
	CloseButton->OnClicked.AddDynamic(this, &UInventory::OnClickedCloseButton);
	
}

void UInventory::NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation)
{
	Super::NativeOnDragDetected(InGeometry, InMouseEvent, OutOperation);
	
}

bool UInventory::NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	Super::NativeOnDrop(InGeometry, InDragDropEvent, InOperation);
	return true;
}

FReply UInventory::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
	return FReply::Handled();
}

void UInventory::NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseEnter(InGeometry, InMouseEvent);
	AAdventureGamePlayerController * PC = Cast<AAdventureGamePlayerController>(ControllerReference);
	if (PC)
	{
		PC->UISetIsMouseOverUI(true);
	}
}

void UInventory::NativeOnMouseLeave(const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseLeave(InMouseEvent);
	AAdventureGamePlayerController * PC = Cast<AAdventureGamePlayerController>(ControllerReference);
	if (PC)
	{
		PC->UISetIsMouseOverUI(false);
	}
}
