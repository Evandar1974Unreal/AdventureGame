// Fill out your copyright notice in the Description page of Project Settings.


#include "EquipmentWidget.h"
#include "MainHUDInterface.h"
#include "DraggedItemWidget.h"
#include "DragItemOp.h"
#include "DragWidgetOp.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "MainGamePlayerController.h"
#include "Blueprint/SlateBlueprintLibrary.h"



UEquipmentWidget::UEquipmentWidget(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
}


void UEquipmentWidget::OnCloseButtonClicked()
{
	UE_LOG(LogTemp, Warning, TEXT("Close Button Clicked"));
	if (ControllerReference->Implements<UMainHUDInterface>())
	{
		UE_LOG(LogTemp, Warning, TEXT("Player Controller Implements HUD Interface"));
		IMainHUDInterface::Execute_UICloseEquipment(ControllerReference);
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("Player Controller Does Not Implement HUD Interface"));
	}
	
}

void UEquipmentWidget::NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation)
{
	Super::NativeOnDragDetected(InGeometry, InMouseEvent, OutOperation);
	auto DragWindOffset = InGeometry.AbsoluteToLocal(InMouseEvent.GetScreenSpacePosition());
	UDragWidgetOp* DragOperation = NewObject<UDragWidgetOp>();
	DragOperation->WidgetToDrag = this;
	DragOperation->DragOffset = DragWindOffset;
	DragOperation->DefaultDragVisual = this;
	DragOperation->Payload = this;
	DragOperation->Pivot = EDragPivot::CenterCenter;
	RemoveFromParent();
	OutOperation = DragOperation;
}

FReply UEquipmentWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
	FEventReply ReplyResult = UWidgetBlueprintLibrary::DetectDragIfPressed(InMouseEvent, this, EKeys::LeftMouseButton);
	return bIsWindowLocked ? FReply::Handled() : ReplyResult.NativeReply;

}

void UEquipmentWidget::NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseEnter(InGeometry, InMouseEvent);
	if (ControllerReference->Implements<UMainHUDInterface>())
	{
		IMainHUDInterface::Execute_UISetIsMouseOverUI(ControllerReference, true);
	}

}

void UEquipmentWidget::NativeOnMouseLeave(const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseLeave(InMouseEvent);
	if (ControllerReference->Implements<UMainHUDInterface>())
	{
		IMainHUDInterface::Execute_UISetIsMouseOverUI(ControllerReference, false);
	}
}

FText UEquipmentWidget::GetDamageText()
{
	int32 Gold, Dmg = 0, Arm, Str, Dex, Int, InvSize = 0;	
	if (ControllerReference->Implements<UMainHUDInterface>())
	{
		IMainHUDInterface::Execute_UIGetPlayerStats(ControllerReference, Gold, Dmg, Arm, Str, Dex, Int, InvSize);
	}
	return FText::FromString(FString::Printf(TEXT("%d Damage"), Dmg));
}

FText UEquipmentWidget::GetArmourText()
{
	int32 Gold, Dmg, Arm = 0, Str, Dex, Int, InvSize = 0;
	if (ControllerReference->Implements<UMainHUDInterface>())
	{
		IMainHUDInterface::Execute_UIGetPlayerStats(ControllerReference, Gold, Dmg, Arm, Str, Dex, Int, InvSize);
	}
	return FText::FromString(FString::Printf(TEXT("%d Armour"), Arm));
}

FText UEquipmentWidget::GetStrengthText()
{
	int32 Gold, Dmg, Arm, Str = 0, Dex, Int, InvSize = 0;
	if (ControllerReference->Implements<UMainHUDInterface>())
	{
		IMainHUDInterface::Execute_UIGetPlayerStats(ControllerReference, Gold, Dmg, Arm, Str, Dex, Int, InvSize);
	}
	return FText::FromString(FString::Printf(TEXT("%d Strength"), Str));
}

FText UEquipmentWidget::GetDexterityText()
{
	int32 Gold, Dmg, Arm, Str, Dex = 0, Int, InvSize = 0;
	if (ControllerReference->Implements<UMainHUDInterface>())
	{
		IMainHUDInterface::Execute_UIGetPlayerStats(ControllerReference, Gold, Dmg, Arm, Str, Dex, Int, InvSize);
	}
	return FText::FromString(FString::Printf(TEXT("%d Dexterity"), Dex));
}

FText UEquipmentWidget::GetIntelligenceText()
{
	int32 Gold, Dmg, Arm, Str, Dex, Int = 0, InvSize = 0;
	if (ControllerReference->Implements<UMainHUDInterface>())
	{
		IMainHUDInterface::Execute_UIGetPlayerStats(ControllerReference, Gold, Dmg, Arm, Str, Dex, Int, InvSize);
	}
	return FText::FromString(FString::Printf(TEXT("%d Inteligence"), Int));
}




ESlateVisibility UEquipmentWidget::GetEquipmentVisibility()
{
	return EquipmentVisibility;
}

void UEquipmentWidget::NativeConstruct()
{
	Super::NativeConstruct();
	ControllerReference = Cast<AMainGamePlayerController>(GetOwningPlayer());
	CloseButton->OnClicked.AddDynamic(this, &UEquipmentWidget::OnCloseButtonClicked);
	Damage->TextDelegate.BindUFunction(this, "GetDamageText");
	Damage->SynchronizeProperties();
	Armour->TextDelegate.BindUFunction(this, "GetArmourText");
	Armour->SynchronizeProperties();
	Strength->TextDelegate.BindUFunction(this, "GetStrengthText");
	Strength->SynchronizeProperties();
	Dexterity->TextDelegate.BindUFunction(this, "GetDexterityText");
	Dexterity->SynchronizeProperties();
	Intelligence->TextDelegate.BindUFunction(this, "GetIntelligenceText");
	Intelligence->SynchronizeProperties();
	CanvasPanel->VisibilityDelegate.BindUFunction(this, "GetEquipmentVisibility");
	CanvasPanel->SynchronizeProperties();

}

bool UEquipmentWidget::NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	Super::NativeOnDrop(InGeometry, InDragDropEvent, InOperation);
	auto DraggedWidget = Cast<UUserWidget>(InOperation->Payload);
	if (DraggedWidget)
	{

		return EquipmentVisibility == ESlateVisibility::Visible;
	}
	return false;
}

bool UEquipmentWidget::NativeOnDragOver(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	
	Super::NativeOnDragOver(InGeometry, InDragDropEvent, InOperation);

	return false;
}



