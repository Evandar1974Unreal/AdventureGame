// Fill out your copyright notice in the Description page of Project Settings.


#include "PlayerFrame.h"
#include "AdventureGamePlayerController.h"
#include "DragItem.h"
#include "DragWidget.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include <Blueprint/WidgetBlueprintLibrary.h>

void UPlayerFrame::NativeConstruct()
{
	Super::NativeConstruct();
	ControllerReference = Cast<AAdventureGamePlayerController>(GetOwningPlayer());
	HealthBar->PercentDelegate.BindUFunction(this, FName("GetHealthPercent"));
	HealthBar->SynchronizeProperties();
	NameText->TextDelegate.BindUFunction(this, FName("GetNameText"));
	NameText->SynchronizeProperties();
	HealthText->TextDelegate.BindUFunction(this, FName("GetHealthText"));
	HealthText->SynchronizeProperties();
}

void UPlayerFrame::NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation)
{
	Super::NativeOnDragDetected(InGeometry, InMouseEvent, OutOperation);
	FVector2D DropWindowOffset = InGeometry.AbsoluteToLocal(InMouseEvent.GetScreenSpacePosition());
	UDragWidget* DragWidget = NewObject<UDragWidget>(this, UDragWidget::StaticClass());
	DragWidget->WidgetToDrag = this;
	DragWidget->DragOffset = DropWindowOffset;
	DragWidget->DefaultDragVisual = this;
	RemoveFromParent();
	OutOperation = DragWidget;
}

FReply UPlayerFrame::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
	Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
	FEventReply ReplyResult = UWidgetBlueprintLibrary::DetectDragIfPressed(InMouseEvent, this, EKeys::LeftMouseButton);
	return ReplyResult.NativeReply;
	
}

FText UPlayerFrame::GetNameText()
{
	if (ControllerReference->IsValidLowLevel())
	{
		return FText::FromString(ControllerReference->Name.ToString().ToUpper());
	}
	return FText::FromString(FString(" "));
}

float UPlayerFrame::GetHealthPercent()
{
	if (ControllerReference->IsValidLowLevel())
	{
		return ControllerReference->Health / ControllerReference->MaxHealth;
	}
	return 1.0f;
}

FText UPlayerFrame::GetHealthText()
{
	if (ControllerReference->IsValidLowLevel())
	{
		return FText::FromString(FString::Printf(TEXT("%d/%d"), FMath::RoundToInt(ControllerReference->Health), ControllerReference->MaxHealth));
	}
	return FText::FromString(FString(" "));
	
}
