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
#include "Components/TextBlock.h"
#include "Components/CanvasPanel.h"
#include "GameFramework/PlayerController.h"
#include "AdventureGamePlayerController.h"
#include "DragWidget.h"
#include <Blueprint/SlateBlueprintLibrary.h>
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

FText UInventory::GetCurrencyText()
{
	int32 Gold = 0, Dmg = 0, Arm, Str, Dex, Int, InvSize = 0;
	if (ControllerReference->Implements<UHUDInterface>())
	{
		IHUDInterface::Execute_UIGetPlayerStats(ControllerReference, Gold, Dmg, Arm, Str, Dex, Int, InvSize);
	}
	return FText::FromString(FString::Printf(TEXT("%d Gold"), Gold));
}



ESlateVisibility UInventory::GetInventoryVisibility()
{
	return InventoryVisable;
}

void UInventory::NativeConstruct()
{
	Super::NativeConstruct();
	ControllerReference = Cast<AAdventureGamePlayerController>(GetOwningPlayer());
	CloseButton->OnClicked.AddDynamic(this, &UInventory::OnClickedCloseButton);

	GoldText->TextDelegate.BindUFunction(this, "GetCurrencyText");
	GoldText->SynchronizeProperties();

	CanvasPanel->VisibilityDelegate.BindUFunction(this, "GetInventoryVisibility");
	CanvasPanel->SynchronizeProperties();
	
}

void UInventory::NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation)
{
	Super::NativeOnDragDetected(InGeometry, InMouseEvent, OutOperation);
	InventoryOffset = InGeometry.AbsoluteToLocal(InMouseEvent.GetScreenSpacePosition());
	UE_LOG(LogTemp, Warning, TEXT("Inventory Offset: %s"), *InventoryOffset.ToString());
	UDragWidget* DragOperation = NewObject<UDragWidget>();
	DragOperation->WidgetToDrag = this;
	DragOperation->DragOffset = InventoryOffset;
	DragOperation->DefaultDragVisual = this;
	DragOperation->Pivot = EDragPivot::CenterCenter;
	DragOperation->Offset = FVector2D(0, 0);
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
	//Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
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

//void UInventory::NativeOnDragCancelled(const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
//{
//	Super::NativeOnDragCancelled(InDragDropEvent, InOperation);
//	auto DraggedWidget = Cast<UDragWidget>(InOperation);
//	if (DraggedWidget)
//	{
//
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
