// Fill out your copyright notice in the Description page of Project Settings.


#include "InventorySlot.h"
#include "HUDInterface.h"
#include "DraggedItem.h"
#include "DragItem.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "ToolTip.h"

UInventorySlot::UInventorySlot(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{

}

ESlateVisibility UInventorySlot::GetBorderVisibility()
{
	return ItemInformation.Icon->IsValidLowLevel() ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden;
}

FString UInventorySlot::GetAmmountText()
{
	return ItemInformation.Amount <= 1 ? FString() : FString::FromInt(ItemInformation.Amount);
}

FLinearColor* UInventorySlot::GetBorderColor()
{
	FLinearColor* Color = new FLinearColor();
	F_QualityColours QualityColor = F_QualityColours();
	switch (ItemInformation.Quality)
	{
	case E_Quality::Q_Poor:
		*Color = QualityColor.poor;
		break;
	case E_Quality::Q_Common:
		*Color = QualityColor.Common;
		break;
	case E_Quality::Q_Uncommon:
		*Color = QualityColor.Uncommon;
		break;
	case E_Quality::Q_Rare:
		*Color = QualityColor.Rare;
		break;
	case E_Quality::Q_Epic:
		*Color = QualityColor.Epic;
		break;
	case E_Quality::Q_Legendary:
		*Color = QualityColor.Legendary;
		break;
	default:
		*Color = QualityColor.poor;
		break;
	}
	return Color;
}

ESlateVisibility UInventorySlot::GetBackgroundVisibility()
{
	return Index >= uint8(E_EquipmentSlot::ES_TotalCount) ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden;
}

UUserWidget* UInventorySlot::GetToolTipWidget()
{
	UToolTip* Widget = CreateWidget<UToolTip>(this, UToolTip::StaticClass());
	if (!ItemInformation.Icon->IsValidLowLevel()) return Widget;
	if (HudInterfaceReference)
	{
		F_InventoryItem item;
		IHUDInterface::Execute_UIGetToolTipInfo(this, ItemInformation.ID, item);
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
		Info->Intelligence = item.Intelligence;
		Info->EquipmentType = item.EquipmentType;
		Info->EquipmentSlot = item.EquipmentSlotType;
		Widget->ItemToolTipInfo = *Info;

	}
	return Widget;
}

FSlateBrush* UInventorySlot::GetIconBrush()
{
	FSlateBrush* Brush = new FSlateBrush();
	UTexture2D* texture = ItemInformation.Icon->IsValidLowLevel() ? ItemInformation.Icon : BackgroundIcon;
	Brush->SetResourceObject(texture);
	Brush->ImageSize = FVector2D(64, 64);
	Brush->DrawAs = ESlateBrushDrawType::Image;
	return Brush;
}

void UInventorySlot::NativeConstruct()
{
	Super::NativeConstruct();
	ControllerReference = GetOwningPlayer();
	HudInterfaceReference = Cast<UHUDInterface>(ControllerReference);

}

void UInventorySlot::NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseEnter(InGeometry, InMouseEvent);
	bIsHovered = ItemInformation.Icon->IsValidLowLevel();

}

void UInventorySlot::NativeOnMouseLeave(const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseLeave(InMouseEvent);
	bIsHovered = false;

}

void UInventorySlot::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (!bIsHovered) { bIsRightButtonDown = false; return; }
	if (!bIsRightButtonDown) { return; }
	bIsRightButtonDown = false;
	bIsHovered = false;	
	if (HudInterfaceReference == nullptr) { return; }
	IHUDInterface::Execute_UIUseInventoryItem(this, Index);
	

}

void UInventorySlot::NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation)
{
	Super::NativeOnDragDetected(InGeometry, InMouseEvent, OutOperation);
	if (!ItemInformation.Icon->IsValidLowLevel()) { OutOperation = nullptr; return; }
	UDraggedItem* DraggedItem = CreateWidget<UDraggedItem>(this, UDraggedItem::StaticClass());
	DraggedItem->DraggedItemInformation = ItemInformation;
	UDragItem* Operation = NewObject<UDragItem>(this, UDragItem::StaticClass());
	Operation->DefaultDragVisual = DraggedItem;
	Operation->DraggedItemInformation = ItemInformation;
	Operation->Index = Index;
	Operation->bIsDraggedFromInventory = true;
	OutOperation = Operation;
}

bool UInventorySlot::NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	Super::NativeOnDrop(InGeometry, InDragDropEvent, InOperation);
	UDragItem* Operation = Cast<UDragItem>(InOperation);
	if (Operation == nullptr) { return false; }
	int32 localDragedSlotIndex = Operation->Index;
	if (Operation->bIsDraggedFromInventory)
	{
		if (localDragedSlotIndex < (uint8)E_EquipmentSlot::ES_TotalCount)
		{
			if (HudInterfaceReference == nullptr) { return false; }
			IHUDInterface::Execute_UIUnequipInventoryItem(this, localDragedSlotIndex, Index);
			return true;
		}
		if (Index < (uint8)E_EquipmentSlot::ES_TotalCount)
		{
			if (HudInterfaceReference == nullptr) { return false; }
			IHUDInterface::Execute_UIEquipInventoryItem(this, localDragedSlotIndex, Index);
			return true;
		}
		if (HudInterfaceReference == nullptr) { return false; }
		bool bIsShiftKeyDown;
		IHUDInterface::Execute_UIGetIsShiftKeyDown(this, bIsShiftKeyDown);
		if (bIsShiftKeyDown)
		{
			IHUDInterface::Execute_UISplitInventoryItem(this, localDragedSlotIndex, Index, 1);
			return true;
		}
		IHUDInterface::Execute_UIMoveInventoryItem(this, localDragedSlotIndex, Index);
		return true;
	}
	if (Operation->bIsDraggedFromContainer)
	{
		if (Index < (uint8)E_EquipmentSlot::ES_TotalCount)
		{
			IHUDInterface::Execute_UIEquipFromContainer(this, localDragedSlotIndex, Index);
			return true;
		}
		IHUDInterface::Execute_UITakeContainerItem(this,localDragedSlotIndex, Index);
	}
	return false;
}

FReply UInventorySlot::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
	bIsRightButtonDown = InMouseEvent.IsMouseButtonDown(EKeys::RightMouseButton);
	FEventReply ReplyResult = UWidgetBlueprintLibrary::DetectDragIfPressed(InMouseEvent, this, EKeys::LeftMouseButton);
	return bIsRightButtonDown ? FReply::Handled() : ReplyResult.NativeReply;
}

FReply UInventorySlot::NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseButtonUp(InGeometry, InMouseEvent);
	bIsRightButtonDown = InMouseEvent.IsMouseButtonDown(EKeys::RightMouseButton);
	return FReply::Unhandled();
}

FReply UInventorySlot::NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseMove(InGeometry, InMouseEvent);
	bIsHovered = ItemInformation.Icon->IsValidLowLevel() ? true : false;
	return FReply::Unhandled();
}
