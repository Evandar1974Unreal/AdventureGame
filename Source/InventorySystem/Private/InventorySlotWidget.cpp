// Fill out your copyright notice in the Description page of Project Settings.


#include "InventorySlotWidget.h"
#include "MainHUDInterface.h"
#include "DraggedItemWidget.h"
#include "DragItemOp.h"
#include "DragWidgetOp.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Components/Border.h"
#include "MainGamePlayerController.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "ItemToolTip.h"

UInventorySlotWidget::UInventorySlotWidget(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{

}

ESlateVisibility UInventorySlotWidget::GetBorderVisibility()
{
	return ItemInformation.Icon == nullptr ? ESlateVisibility::Hidden : ESlateVisibility::HitTestInvisible;
}

FText UInventorySlotWidget::GetAmmountText()
{
	return ItemInformation.Amount <= 1 ? FText() : FText::FromString(FString::FromInt(ItemInformation.Amount));
}

FLinearColor UInventorySlotWidget::GetBorderColor()
{
	FLinearColor Color;
	F_QualityColours QualityColor = F_QualityColours();
	switch (ItemInformation.Quality)
	{
	case E_Quality::Q_Poor:
		Color = QualityColor.poor;
		break;
	case E_Quality::Q_Common:
		Color = QualityColor.Common;
		break;
	case E_Quality::Q_Uncommon:
		Color = QualityColor.Uncommon;
		break;
	case E_Quality::Q_Rare:
		Color = QualityColor.Rare;
		break;
	case E_Quality::Q_Epic:
		Color = QualityColor.Epic;
		break;
	case E_Quality::Q_Legendary:
		Color = QualityColor.Legendary;
		break;
	default:
		Color = QualityColor.poor;
		break;
	}
	//UE_LOG(LogTemp, Warning, TEXT("GetBorderColor %s"), *Color.ToString());
	return Color;
}

ESlateVisibility UInventorySlotWidget::GetBackgroundVisibility()
{
	return Index >= uint8(E_EquipmentSlot::ES_TotalCount) ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Hidden;
}

UUserWidget* UInventorySlotWidget::GetToolTipWidget()
{
	UE_LOG(LogTemp, Warning, TEXT("GetToolTipWidget"));
	UItemToolTip* Widget = CreateWidget<UItemToolTip>(this, ToolTipWidgetStyle);
	if (ItemInformation.Icon == nullptr) return Widget;
	if (ControllerReference)
	{
		F_InventoryItem item;
		IMainHUDInterface::Execute_UIGetToolTipInfo(ControllerReference, ItemInformation.ID, item);
		F_ToolTipInfo* Info = new F_ToolTipInfo();
		Info->Name = item.Name;
		Info->Description = item.Description;
		Info->Icon = item.Icon;
		Info->Quality = ItemInformation.Quality;
		Info->Type = ItemInformation.Type;
		Info->bStackable = item.bStackable;
		Info->MaxStackSize = item.MaxStackSize;
		Info->Health = item.Health;
		Info->Duration = item.Duration;
		Info->Damage = item.Damage;
		Info->Armor = item.Armor;
		Info->Strength = item.Strength;
		Info->Dexterity = item.Dexterity;
		Info->EquipmentType = item.EquipmentType;
		Info->EquipmentSlot = item.EquipmentSlot;
		Widget->ItemToolTipInfo = *Info;

	}
	return Widget;
}

FSlateBrush UInventorySlotWidget::GetIconBrush()
{
	FSlateBrush Brush = FSlateBrush();
	UTexture2D* texture = ItemInformation.Icon != nullptr ? ItemInformation.Icon : BackgroundIcon;
	Brush.SetResourceObject(texture);
	Brush.ImageSize = FVector2D(64, 64);
	Brush.DrawAs = ESlateBrushDrawType::Image;
	return Brush;
}



FReply UInventorySlotWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
	bIsRightButtonDown = InMouseEvent.IsMouseButtonDown(EKeys::RightMouseButton);
	FEventReply ReplyResult = UWidgetBlueprintLibrary::DetectDragIfPressed(InMouseEvent, this, EKeys::LeftMouseButton);
	return bIsRightButtonDown ? FReply::Handled() : ReplyResult.NativeReply;
}

void UInventorySlotWidget::NativeConstruct()
{
	ControllerReference = Cast<AMainGamePlayerController>(GetOwningPlayer());
}

void UInventorySlotWidget::NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseEnter(InGeometry, InMouseEvent);
	bIsHovered = ItemInformation.Icon != nullptr;
	if (bIsHovered)
	{
		Icon->SetToolTip(GetToolTipWidget());
	}
}

void UInventorySlotWidget::NativeOnMouseLeave(const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseLeave(InMouseEvent);
	bIsHovered = false;

}

void UInventorySlotWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (!bIsHovered) { bIsRightButtonDown = false; return; }
	if (!bIsRightButtonDown) { return; }
	bIsRightButtonDown = false;
	bIsHovered = false;	
	if (ControllerReference->Implements<UMainHUDInterface>())
	{
		IMainHUDInterface::Execute_UIUseInventoryItem(ControllerReference, Index);
	}
}

void UInventorySlotWidget::NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation)
{
	Super::NativeOnDragDetected(InGeometry, InMouseEvent, OutOperation);
	if (ItemInformation.Icon == nullptr) { OutOperation = nullptr; return; }
	UDraggedItemWidget* DraggedItemWidget = CreateWidget<UDraggedItemWidget>(this, DragWidgetStyle);
	DraggedItemWidget->DraggedItemInformation = ItemInformation;
	UDragItemOp* Operation = NewObject<UDragItemOp>();	
	Operation->Payload = this;
	Operation->DefaultDragVisual = DraggedItemWidget;
	Operation->DraggedItemInformation = ItemInformation;
	Operation->Index = Index;
	Operation->bIsDraggedFromInventory = true;
	OutOperation = Operation;
}

bool UInventorySlotWidget::NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	if(ControllerReference == nullptr) { return false; }
	Super::NativeOnDrop(InGeometry, InDragDropEvent, InOperation);
	UDragItemOp* Operation = Cast<UDragItemOp>(InOperation);
	if (Operation == nullptr) { return false; }
	int32 localDragedSlotIndex = Operation->Index;
	if (Operation->bIsDraggedFromInventory)
	{
		if (localDragedSlotIndex < (uint8)E_EquipmentSlot::ES_TotalCount)
		{
			IMainHUDInterface::Execute_UIUnequipInventoryItem(ControllerReference, localDragedSlotIndex, Index);
			return true;
		}
		if (Index < (uint8)E_EquipmentSlot::ES_TotalCount)
		{
			IMainHUDInterface::Execute_UIEquipInventoryItem(ControllerReference, localDragedSlotIndex, Index);
			return true;
		}
		bool bIsShiftKeyDown;
		IMainHUDInterface::Execute_UIGetIsShiftKeyDown(ControllerReference, bIsShiftKeyDown);
		if (bIsShiftKeyDown)
		{
			IMainHUDInterface::Execute_UISplitInventoryItem(ControllerReference, localDragedSlotIndex, Index, 1);
			return true;
		}
		IMainHUDInterface::Execute_UIMoveInventoryItem(ControllerReference, localDragedSlotIndex, Index);
		return true;
	}
	if (Operation->bIsDraggedFromContainer)
	{
		if (Index < (uint8)E_EquipmentSlot::ES_TotalCount)
		{
			IMainHUDInterface::Execute_UIEquipFromContainer(ControllerReference, localDragedSlotIndex, Index);
			return true;
		}
		IMainHUDInterface::Execute_UITakeContainerItem(ControllerReference,localDragedSlotIndex, Index);
	}
	return false;
}


FReply UInventorySlotWidget::NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseButtonUp(InGeometry, InMouseEvent);
	bIsRightButtonDown = InMouseEvent.IsMouseButtonDown(EKeys::RightMouseButton);
	return FReply::Unhandled();
}

FReply UInventorySlotWidget::NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseMove(InGeometry, InMouseEvent);
	bIsHovered = ItemInformation.Icon == nullptr ? true : false;
	return FReply::Unhandled();
}

void UInventorySlotWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();	
	Icon->BrushDelegate.BindUFunction(this, "GetIconBrush");
	Icon->SynchronizeProperties();
	ItemCount->TextDelegate.BindUFunction(this, "GetAmmountText");
	ItemCount->SynchronizeProperties();
	ItemBorder->BrushColorDelegate.BindUFunction(this, "GetBorderColor");
	ItemBorder->VisibilityDelegate.BindUFunction(this, "GetBorderVisibility");
	ItemBorder->SynchronizeProperties();
	Background->VisibilityDelegate.BindUFunction(this, "GetBackgroundVisibility");
	Background->SynchronizeProperties();
}

