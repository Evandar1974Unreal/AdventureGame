// Fill out your copyright notice in the Description page of Project Settings.


#include "CharacterInfoFrame.h"
#include "MainGamePlayerController.h"
#include "DragItemOp.h"
#include "DragWidgetOP.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include <Blueprint/WidgetBlueprintLibrary.h>

void UCharacterInfoFrame::NativeConstruct()
{
	Super::NativeConstruct();
	ControllerReference = Cast<AMainGamePlayerController>(GetOwningPlayer());
	HealthBar->PercentDelegate.BindUFunction(this, FName("GetHealthPercent"));
	HealthBar->SynchronizeProperties();
	NameText->TextDelegate.BindUFunction(this, FName("GetNameText"));
	NameText->SynchronizeProperties();
	HealthText->TextDelegate.BindUFunction(this, FName("GetHealthText"));
	HealthText->SynchronizeProperties();
}

void UCharacterInfoFrame::NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation)
{
	Super::NativeOnDragDetected(InGeometry, InMouseEvent, OutOperation);
	FVector2D DropWindowOffset = InGeometry.AbsoluteToLocal(InMouseEvent.GetScreenSpacePosition());
	UDragWidgetOp* DragWidget = NewObject<UDragWidgetOp>(this, UDragWidgetOp::StaticClass());
	DragWidget->WidgetToDrag = this;
	DragWidget->DragOffset = DropWindowOffset;
	DragWidget->DefaultDragVisual = this;
	RemoveFromParent();
	OutOperation = DragWidget;
}

FReply UCharacterInfoFrame::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
	Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
	FEventReply ReplyResult = UWidgetBlueprintLibrary::DetectDragIfPressed(InMouseEvent, this, EKeys::LeftMouseButton);
	return ReplyResult.NativeReply;
	
}

FText UCharacterInfoFrame::GetNameText()
{
	if (ControllerReference->IsValidLowLevel())
	{
		return FText::FromString(ControllerReference->Name.ToString().ToUpper());
	}
	return FText::FromString(FString(" "));
}

float UCharacterInfoFrame::GetHealthPercent()
{
	if (ControllerReference->IsValidLowLevel())
	{
		return ControllerReference->Health / ControllerReference->MaxHealth;
	}
	return 1.0f;
}

FText UCharacterInfoFrame::GetHealthText()
{
	if (ControllerReference->IsValidLowLevel())
	{
		return FText::FromString(FString::Printf(TEXT("%d/%d"), FMath::RoundToInt(ControllerReference->Health), ControllerReference->MaxHealth));
	}
	return FText::FromString(FString(" "));
	
}
