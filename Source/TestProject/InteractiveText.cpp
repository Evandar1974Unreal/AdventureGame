// Fill out your copyright notice in the Description page of Project Settings.


#include "InteractiveText.h"
#include "AdventureGamePlayerController.h"
#include "InventoryManagementComponent.h"
#include "Components/TextBlock.h"

UInteractiveText::UInteractiveText(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{

}

ESlateVisibility UInteractiveText::GetTextVisibility()
{
	if (InventoryManagementReference->bContainerOpen)
	{
		return ESlateVisibility::Hidden;
	}
	return TextVisibility;
}

FText UInteractiveText::GetMessage()
{
	return Message;
}

void UInteractiveText::NativeConstruct()
{
	Super::NativeConstruct();
	AAdventureGamePlayerController* PC = Cast<AAdventureGamePlayerController>(GetOwningPlayer());
	InventoryManagementReference = PC->InventoryManagementComponent;

	CanvasPanel->VisibilityDelegate.BindUFunction(this, "GetTextVisibility");
	CanvasPanel->SynchronizeProperties();
	InteractiveText->TextDelegate.BindUFunction(this, "GetMessage");
	InteractiveText->SynchronizeProperties();
}
