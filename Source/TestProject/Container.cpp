// Fill out your copyright notice in the Description page of Project Settings.
#include "Container.h"

#include "Components/Button.h"

UContainer::UContainer(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{


	
}

void UContainer::NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation)
{
	Super::NativeOnDragDetected(InGeometry, InMouseEvent, OutOperation);
	
}

FReply UContainer::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
	return FReply::Handled();
	
}

void UContainer::NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseEnter(InGeometry, InMouseEvent);
	
}

void UContainer::NativeOnMouseLeave(const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseLeave(InMouseEvent);
	
}

void UContainer::NativeConstruct()
{
	Super::NativeConstruct();
	ControllerReference = GetOwningPlayer();
}

bool UContainer::NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	Super::NativeOnDrop(InGeometry, InDragDropEvent, InOperation);	
	return true;
}

void UContainer::OnCloseButtonClicked()
{

}

FString UContainer::GetTitleText()
{
	FString TitleText = "";
	return TitleText;
}
