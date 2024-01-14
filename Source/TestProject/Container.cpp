// Fill out your copyright notice in the Description page of Project Settings.
#include "Container.h"
#include "HUDInterface.h"
#include "DraggedItem.h"
#include "DragItem.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Components/Button.h"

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
	UDragItem* DraggedItem = CreateWidget<UDragItem>(this, UDragItem::StaticClass());
	DraggedItem->Offset = DragWindOffset;
	RemoveFromParent();
	OutOperation = DraggedItem;	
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
	HUDInterfaceReference->UISetIsMouseOverUI(true);
	
}

void UContainer::NativeOnMouseLeave(const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseLeave(InMouseEvent);
	HUDInterfaceReference->UISetIsMouseOverUI(false);
	
}

void UContainer::NativeConstruct()
{
	Super::NativeConstruct();
	ControllerReference = GetOwningPlayer();
	HUDInterfaceReference = Cast<IHUDInterface>(ControllerReference->GetHUD());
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
	HUDInterfaceReference->UICloseContainer();
}

FString UContainer::GetTitleText()
{
	FString TitleText = "";
	return TitleText;
}
