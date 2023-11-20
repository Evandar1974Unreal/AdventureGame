// Fill out your copyright notice in the Description page of Project Settings.


#include "ContainerSlot.h"
#include "ToolTip.h"
UContainerSlot::UContainerSlot(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{

}

ESlateVisibility UContainerSlot::GetBorderVisibility()
{
	ESlateVisibility LocalVisibility = ESlateVisibility::Visible;
	return LocalVisibility;
}

FString UContainerSlot::GetAmmountText()
{
	FString Text = FString();
	return Text;
}

FLinearColor* UContainerSlot::GetBorderColor()
{
	FLinearColor* Color = new FLinearColor();
	return Color;
}

ESlateVisibility UContainerSlot::GetBackgroundVisibility()
{
	ESlateVisibility LocalVisibility = ESlateVisibility::Visible;
	return LocalVisibility;
}

UToolTip* UContainerSlot::GetToolTipWidget()
{
	UToolTip* Widget = CreateWidget<UToolTip>(this,UToolTip::StaticClass());
	return Widget;
}

FSlateBrush* UContainerSlot::GetIconBrush()
{
	FSlateBrush* Brush = new FSlateBrush();
	return Brush;
}

void UContainerSlot::NativeConstruct()
{
	Super::NativeConstruct();
}

void UContainerSlot::NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseEnter(InGeometry, InMouseEvent);
}

void UContainerSlot::NativeOnMouseLeave(const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseLeave(InMouseEvent);
}

void UContainerSlot::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
}

void UContainerSlot::NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation)
{
	Super::NativeOnDragDetected(InGeometry, InMouseEvent, OutOperation);
}

bool UContainerSlot::NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	Super::NativeOnDrop(InGeometry, InDragDropEvent, InOperation);
	return true;
}

FReply UContainerSlot::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
	return FReply::Handled();
}

FReply UContainerSlot::NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseButtonUp(InGeometry, InMouseEvent);
	return FReply::Handled();
}

FReply UContainerSlot::NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseMove(InGeometry, InMouseEvent);
	return FReply::Handled();
}
