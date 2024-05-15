// Fill out your copyright notice in the Description page of Project Settings.


#include "InteractiveTextWidget.h"
#include "MainGamePlayerController.h"
#include "BaseInventoryManagementComponent.h"
#include "Components/TextBlock.h"

UInteractiveTextWidget::UInteractiveTextWidget(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{

}

ESlateVisibility UInteractiveTextWidget::GetTextVisibility()
{
	if (InventoryManagementReference->bContainerOpen)
	{
		return ESlateVisibility::Hidden;
	}
	return TextVisibility;
}

FText UInteractiveTextWidget::GetMessage()
{
	return Message;
}

void UInteractiveTextWidget::NativeConstruct()
{
	Super::NativeConstruct();
	AMainGamePlayerController* PC = Cast<AMainGamePlayerController>(GetOwningPlayer());
	InventoryManagementReference = PC->InventoryManagementComponent;
	CanvasPanel->VisibilityDelegate.BindUFunction(this, "GetTextVisibility");
	CanvasPanel->SynchronizeProperties();
	InteractiveText->TextDelegate.BindUFunction(this, "GetMessage");
	InteractiveText->SynchronizeProperties();
}
