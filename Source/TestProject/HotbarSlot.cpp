// Fill out your copyright notice in the Description page of Project Settings.


#include "HotbarSlot.h"

UHotbarSlot::UHotbarSlot(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{

}

FString UHotbarSlot::GetAmmountText()
{
	FString AmmountText = FString::FromInt(1);
	return AmmountText;
}

UWidget* UHotbarSlot::GetToolTipWidget()
{
	UWidget* LocalWidget = nullptr;
	return LocalWidget;
}

FSlateBrush* UHotbarSlot::GetIconBrush()
{
	FSlateBrush* IconBrush = nullptr;
	return IconBrush;
}

void UHotbarSlot::NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation)
{
	Super::NativeOnDragDetected(InGeometry, InMouseEvent, OutOperation);

}

bool UHotbarSlot::NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	Super::NativeOnDrop(InGeometry, InDragDropEvent, InOperation);
	return true;
}

FReply UHotbarSlot::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
	return FReply::Handled();
}
