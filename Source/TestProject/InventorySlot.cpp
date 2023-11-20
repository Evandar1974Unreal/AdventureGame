// Fill out your copyright notice in the Description page of Project Settings.


#include "InventorySlot.h"
#include "ToolTip.h"

UInventorySlot::UInventorySlot(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{

}

ESlateVisibility UInventorySlot::GetBorderVisibility()
{
	ESlateVisibility LocalVisibility = ESlateVisibility::Visible;
	return LocalVisibility;
}

FString UInventorySlot::GetAmmountText()
{
	FString Text = FString();
	return Text;
}

FLinearColor* UInventorySlot::GetBorderColor()
{
	FLinearColor* Color = new FLinearColor();
	return Color;
}

ESlateVisibility UInventorySlot::GetBackgroundVisibility()
{
	ESlateVisibility LocalVisibility = ESlateVisibility::Visible;
	return LocalVisibility;
}

UUserWidget* UInventorySlot::GetToolTipWidget()
{
	UToolTip* Widget = CreateWidget<UToolTip>(this, UToolTip::StaticClass());
	return Widget;
}

FSlateBrush* UInventorySlot::GetIconBrush()
{
	FSlateBrush* Brush = new FSlateBrush();
	return Brush;
}

void UInventorySlot::NativeConstruct()
{
	Super::NativeConstruct();

}

void UInventorySlot::NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseEnter(InGeometry, InMouseEvent);

}

void UInventorySlot::NativeOnMouseLeave(const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseLeave(InMouseEvent);
	
}

void UInventorySlot::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

}

void UInventorySlot::NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation)
{
	Super::NativeOnDragDetected(InGeometry, InMouseEvent, OutOperation);

}

bool UInventorySlot::NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	Super::NativeOnDrop(InGeometry, InDragDropEvent, InOperation);
	return true;

}

FReply UInventorySlot::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
	return FReply::Handled();
}

FReply UInventorySlot::NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseButtonUp(InGeometry, InMouseEvent);
	return FReply::Handled();
}

FReply UInventorySlot::NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseMove(InGeometry, InMouseEvent);
	return FReply::Handled();
}
