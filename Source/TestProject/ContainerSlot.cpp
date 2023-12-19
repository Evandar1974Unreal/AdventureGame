// Fill out your copyright notice in the Description page of Project Settings.


#include "ContainerSlot.h"
#include "HUDInterface.h"
#include "DraggedItem.h"
#include "DragItem.h"
#include "Globals.h"
#include "Engine/Texture2D.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "ToolTip.h"
UContainerSlot::UContainerSlot(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{

}

ESlateVisibility UContainerSlot::GetBorderVisibility()
{
	return ItemInformation.Icon->IsValidLowLevel() ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Hidden;

}

FString UContainerSlot::GetAmmountText()
{
	return ItemInformation.Amount <= 1 || ItemInformation.Type == E_ItemType::IT_Curency ? FString() : FString::FromInt(ItemInformation.Amount);
}

FLinearColor* UContainerSlot::GetBorderColor()
{
	FLinearColor* Color = new FLinearColor();
	F_QualityColours* LocalQuality = new F_QualityColours();
	switch (ItemInformation.Quality)
	{
	case E_Quality::Q_Poor:
		Color = &LocalQuality->poor;
		break;
	case E_Quality::Q_Common:
		Color = &LocalQuality->Common;
		break;
	case E_Quality::Q_Uncommon:
		Color = &LocalQuality->Uncommon;
		break;
	case E_Quality::Q_Rare:
		Color = &LocalQuality->Rare;
		break;
	case E_Quality::Q_Epic:
		Color = &LocalQuality->Epic;
		break;
	case E_Quality::Q_Legendary:
		Color = &LocalQuality->Legendary;
		break;
	default:
		Color = &LocalQuality->Common;
		break;
	}
	return Color;
}

ESlateVisibility UContainerSlot::GetNameVisibility()
{
	return bIsStorageSlot? ESlateVisibility::Collapsed : ESlateVisibility::Visible;
}

FString UContainerSlot::GetNameText()
{
	FName name = ItemInformation.Name;
	FString amount = FString::FromInt(ItemInformation.Amount);
	return ItemInformation.Type == E_ItemType::IT_Curency ? name.ToString() : name.ToString() + " x" + amount;
}

UToolTip* UContainerSlot::GetToolTipWidget()
{
	UToolTip* Widget = CreateWidget<UToolTip>(this, UToolTip::StaticClass());
	if(!ItemInformation.Icon->IsValidLowLevel()) return Widget;

	IHUDInterface* HUDInterface = Cast<IHUDInterface>(ControllerReference);
	if (HUDInterface)
	{
		F_InventoryItem item;
		HUDInterface->UIGetToolTipInfo(ItemInformation.ID,item);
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
		Info->Strength	= item.Strength;
		Info->Dexterity = item.Dexterity;
		Info->Intelligence = item.Intelligence;
		Info->EquipmentType = item.EquipmentType;
		Info->EquipmentSlot = item.EquipmentSlotType;
		Widget->ItemToolTipInfo = *Info;

	}
	return Widget;
}

FSlateBrush* UContainerSlot::GetIconBrush()
{
	FSlateBrush* Brush = new FSlateBrush();
	UTexture2D* texture = ItemInformation.Icon->IsValidLowLevel() ? ItemInformation.Icon : BackgroundIcon;
	Brush->SetResourceObject(texture);
	Brush->ImageSize = FVector2D(64, 64);
	Brush->DrawAs = ESlateBrushDrawType::Image;
	return Brush;
}

void UContainerSlot::NativeConstruct()
{
	Super::NativeConstruct();
	ControllerReference = GetOwningPlayer();
}

void UContainerSlot::NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseEnter(InGeometry, InMouseEvent);
	bIsHovered = ItemInformation.Icon->IsValidLowLevel();
}

void UContainerSlot::NativeOnMouseLeave(const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseLeave(InMouseEvent);
	bIsHovered = false;
}

void UContainerSlot::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (!bIsHovered) { bIsRightButtonDown = false; return; }
	if (bIsRightButtonDown)
	{
		bIsRightButtonDown = false;
		bIsHovered = false;
		IHUDInterface* HUDInterface = Cast<IHUDInterface>(ControllerReference);
		if (HUDInterface)
		{
			HUDInterface->UIUseContainerItem(Index);
		}

	}
}

void UContainerSlot::NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation)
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

bool UContainerSlot::NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	Super::NativeOnDrop(InGeometry, InDragDropEvent, InOperation);
	UDragItem* Operation = Cast<UDragItem>(InOperation);
	if (Operation == nullptr) { return false; }
	int32 localDragedSlotIndex = Operation->Index;
	IHUDInterface* Interface = Cast<IHUDInterface>(ControllerReference);
	if (Operation->bIsDraggedFromInventory)
	{
		if (localDragedSlotIndex < (uint8)E_EquipmentSlot::ES_TotalCount)
		{
			if (Interface == nullptr) { return false; }
			Interface->UIUnEquipToContainer(localDragedSlotIndex, Index);
			return true;
		}

		bool bIsShiftKeyDown;
		Interface->UIGetIsShiftKeyDown(bIsShiftKeyDown);
		if (bIsShiftKeyDown)
		{
			Interface->UISplitItemFromInventory(localDragedSlotIndex, Index, 1);
			return true;
		}
		Interface->UIDepositContainerItem(localDragedSlotIndex, Index);
		return true;
	}
	if (Operation->bIsDraggedFromContainer)
	{
		bool bIsShiftKeyDown;
		Interface->UIGetIsShiftKeyDown(bIsShiftKeyDown);
		if (bIsShiftKeyDown)
		{
			Interface->UISplitContainerItem(localDragedSlotIndex, Index, 1);
			return true;
		}
		Interface->UIMoveContainerItem(localDragedSlotIndex, Index);
		return true;
	}
	return false;
}

FReply UContainerSlot::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
	bIsRightButtonDown = InMouseEvent.IsMouseButtonDown(EKeys::RightMouseButton);
	FEventReply ReplyResult = UWidgetBlueprintLibrary::DetectDragIfPressed(InMouseEvent, this, EKeys::LeftMouseButton);
	return bIsRightButtonDown ? FReply::Handled() : ReplyResult.NativeReply;
}

FReply UContainerSlot::NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseButtonUp(InGeometry, InMouseEvent);
	bIsRightButtonDown = InMouseEvent.IsMouseButtonDown(EKeys::RightMouseButton);
	return FReply::Unhandled();
}

FReply UContainerSlot::NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseMove(InGeometry, InMouseEvent);
	bIsHovered = ItemInformation.Icon->IsValidLowLevel() ? true : false;
	return FReply::Unhandled();
}
