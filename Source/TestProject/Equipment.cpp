// Fill out your copyright notice in the Description page of Project Settings.


#include "Equipment.h"
#include "HUDInterface.h"
#include "DraggedItem.h"
#include "DragItem.h"
#include "DragWidget.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Components/Button.h"
#include "AdventureGamePlayerController.h"
#include "Blueprint/SlateBlueprintLibrary.h"



UEquipment::UEquipment(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
}


void UEquipment::OnCloseButtonClicked()
{
	UE_LOG(LogTemp, Warning, TEXT("Close Button Clicked"));
	if (ControllerReference->Implements<UHUDInterface>())
	{
		UE_LOG(LogTemp, Warning, TEXT("Player Controller Implements HUD Interface"));
		IHUDInterface::Execute_UICloseEquipment(ControllerReference);
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("Player Controller Does Not Implement HUD Interface"));
	}
	
}

void UEquipment::NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation)
{
	UE_LOG(LogTemp, Warning, TEXT("NativeOnDragDetected"));
	Super::NativeOnDragDetected(InGeometry, InMouseEvent, OutOperation);
	auto DragWindOffset = InGeometry.AbsoluteToLocal(InMouseEvent.GetScreenSpacePosition());
	UDragWidget* DragOperation = NewObject<UDragWidget>();
	DragOperation->WidgetToDrag = this;
	DragOperation->DragOffset = DragWindOffset;
	DragOperation->DefaultDragVisual = this;
	DragOperation->Payload = this;
	DragOperation->Pivot = EDragPivot::TopLeft;
	RemoveFromParent();
	OutOperation = DragOperation;
}

FReply UEquipment::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
	FEventReply ReplyResult = UWidgetBlueprintLibrary::DetectDragIfPressed(InMouseEvent, this, EKeys::LeftMouseButton);
	return bIsWindowLocked ? FReply::Handled() : ReplyResult.NativeReply;

}

void UEquipment::NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseEnter(InGeometry, InMouseEvent);
	if (ControllerReference->Implements<UHUDInterface>())
	{
		IHUDInterface::Execute_UISetIsMouseOverUI(ControllerReference, true);
	}

}

void UEquipment::NativeOnMouseLeave(const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseLeave(InMouseEvent);
	if (ControllerReference->Implements<UHUDInterface>())
	{
		IHUDInterface::Execute_UISetIsMouseOverUI(ControllerReference, false);
	}
}

FString UEquipment::GetDamageText()
{
	int32 Gold, Dmg = 0, Arm, Str, Dex, Int, InvSize = 0;	
	if (ControllerReference->Implements<UHUDInterface>())
	{
		IHUDInterface::Execute_UIGetPlayerStats(ControllerReference, Gold, Dmg, Arm, Str, Dex, Int, InvSize);
	}
	return FString::Printf(TEXT("%d Damage"), Dmg);
}

FString UEquipment::GetArmourText()
{
	int32 Gold, Dmg, Arm = 0, Str, Dex, Int, InvSize = 0;
	if (ControllerReference->Implements<UHUDInterface>())
	{
		IHUDInterface::Execute_UIGetPlayerStats(ControllerReference, Gold, Dmg, Arm, Str, Dex, Int, InvSize);
	}
	return FString::Printf(TEXT("%d Armour"), Arm);
}

FString UEquipment::GetStrengthText()
{
	int32 Gold, Dmg, Arm, Str = 0, Dex, Int, InvSize = 0;
	if (ControllerReference->Implements<UHUDInterface>())
	{
		IHUDInterface::Execute_UIGetPlayerStats(ControllerReference, Gold, Dmg, Arm, Str, Dex, Int, InvSize);
	}
	return FString::Printf(TEXT("%d Strength"), Str);
}

FString UEquipment::GetDexterityText()
{
	int32 Gold, Dmg, Arm, Str, Dex = 0, Int, InvSize = 0;
	if (ControllerReference->Implements<UHUDInterface>())
	{
		IHUDInterface::Execute_UIGetPlayerStats(ControllerReference, Gold, Dmg, Arm, Str, Dex, Int, InvSize);
	}
	return FString::Printf(TEXT("%d Dexterity"), Dex);
}

FString UEquipment::GetIntelligenceText()
{
	int32 Gold, Dmg, Arm, Str, Dex, Int = 0, InvSize = 0;
	if (ControllerReference->Implements<UHUDInterface>())
	{
		IHUDInterface::Execute_UIGetPlayerStats(ControllerReference, Gold, Dmg, Arm, Str, Dex, Int, InvSize);
	}
	return FString::Printf(TEXT("%d Inteligence"), Int);
}




void UEquipment::NativeConstruct()
{
	Super::NativeConstruct();
	ControllerReference = Cast<AAdventureGamePlayerController>(GetOwningPlayer());
	CloseButton->OnClicked.AddDynamic(this, &UEquipment::OnCloseButtonClicked);
	Damage->TextDelegate.BindUFunction(this, "GetDamageText");
	Armour->TextDelegate.BindUFunction(this, "GetArmourText");
	Strength->TextDelegate.BindUFunction(this, "GetStrengthText");
	Dexterity->TextDelegate.BindUFunction(this, "GetDexterityText");
	Intelligence->TextDelegate.BindUFunction(this, "GetIntelligenceText");

}

bool UEquipment::NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	UE_LOG(LogTemp, Warning, TEXT("Item Dropped a"));
	Super::NativeOnDrop(InGeometry, InDragDropEvent, InOperation);
	auto DraggedWidget = Cast<UUserWidget>(InOperation->Payload);
	if (DraggedWidget)
	{
		DraggedWidget->AddToViewport();		
		UE_LOG(LogTemp, Warning, TEXT("Item Dropped b"));
		return EquipmentVisibility == ESlateVisibility::Visible;
	}
	if (UDraggedItem* DraggedItem = Cast<UDraggedItem>(InOperation->Payload))
	{
		//UE_LOG(LogTemp, Warning, TEXT("Item Dropped b"));
		//return EquipmentVisibility == ESlateVisibility::Visible;
	}
	return false;

}

bool UEquipment::NativeOnDragOver(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	UE_LOG(LogTemp, Warning, TEXT("Item Dragged Over"));
	Super::NativeOnDragOver(InGeometry, InDragDropEvent, InOperation);

	return false;
}

void UEquipment::NativeOnDragCancelled(const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	Super::NativeOnDragCancelled(InDragDropEvent, InOperation);
	UE_LOG(LogTemp, Warning, TEXT("Item Drag Cancelled"));
	auto DraggedWidget = Cast<UDragWidget>(InOperation);
	if (DraggedWidget)
	{

		FString event = *InDragDropEvent.ToText().ToString();
		FVector2D offset = DraggedWidget->DragOffset;
		FVector2D ssp = InDragDropEvent.GetScreenSpacePosition();
		FVector2D pixelPosition;
		FVector2D ViewPosition;
		USlateBlueprintLibrary::AbsoluteToViewport(this, ssp, pixelPosition, ViewPosition);
		UE_LOG(LogTemp, Warning, TEXT("Item Drag Cancelled %s offset %s View %s pixel %s offset %s"), *event, *ssp.ToString(), *ViewPosition.ToString(), *pixelPosition.ToString(), *offset.ToString());
	
		UUserWidget* DisplayWidget = Cast<UUserWidget>(InOperation->Payload);

		DisplayWidget->AddToViewport();
		DisplayWidget->SetPositionInViewport(pixelPosition);
		UE_LOG(LogTemp, Warning, TEXT("Item Dropped b"));
	}
}

FReply UEquipment::NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseButtonUp(InGeometry, InMouseEvent);
	UE_LOG(LogTemp, Warning, TEXT("Mouse Button Up"));
	return FReply::Handled();

}
