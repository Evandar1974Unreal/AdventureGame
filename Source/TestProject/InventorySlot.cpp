// Fill out your copyright notice in the Description page of Project Settings.


#include "InventorySlot.h"
#include "HUDInterface.h"
#include "DraggedItem.h"
#include "DragItem.h"
#include "DragWidget.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Components/Border.h"
#include "AdventureGamePlayerController.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "ToolTip.h"

UInventorySlot::UInventorySlot(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{

}

ESlateVisibility UInventorySlot::GetBorderVisibility()
{
	return ItemInformation.Icon == nullptr ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden;
}

FText UInventorySlot::GetAmmountText()
{
	return ItemInformation.Amount <= 1 ? FText() : FText::FromString(FString::FromInt(ItemInformation.Amount));
}

FLinearColor UInventorySlot::GetBorderColor()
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
	return Color;
}

ESlateVisibility UInventorySlot::GetBackgroundVisibility()
{
	return Index >= uint8(E_EquipmentSlot::ES_TotalCount) ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Hidden;
}

UUserWidget* UInventorySlot::GetToolTipWidget()
{
	UToolTip* Widget = CreateWidget<UToolTip>(this, UToolTip::StaticClass());
	if (ItemInformation.Icon == nullptr) return Widget;
	if (ControllerReference)
	{
		F_InventoryItem item;
		IHUDInterface::Execute_UIGetToolTipInfo(ControllerReference, ItemInformation.ID, item);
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

FSlateBrush UInventorySlot::GetIconBrush()
{
	FSlateBrush Brush = FSlateBrush();
	UTexture2D* texture = ItemInformation.Icon != nullptr ? ItemInformation.Icon : BackgroundIcon;
	Brush.SetResourceObject(texture);
	Brush.ImageSize = FVector2D(64, 64);
	Brush.DrawAs = ESlateBrushDrawType::Image;
	return Brush;
}



FReply UInventorySlot::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
	UE_LOG(LogTemp, Warning, TEXT("Mouse Button Down"));
	if (InMouseEvent.IsMouseButtonDown(EKeys::RightMouseButton))
	{
		UE_LOG(LogTemp, Warning, TEXT("Right Mouse Button Down"));
	}
	if (InMouseEvent.IsMouseButtonDown(EKeys::LeftMouseButton))
	{
		UE_LOG(LogTemp, Warning, TEXT("Left Mouse Button Down"));
	}
	bIsRightButtonDown = InMouseEvent.IsMouseButtonDown(EKeys::RightMouseButton);
	FEventReply ReplyResult = UWidgetBlueprintLibrary::DetectDragIfPressed(InMouseEvent, this, EKeys::LeftMouseButton);
	return bIsRightButtonDown ? FReply::Handled() : ReplyResult.NativeReply;
}

void UInventorySlot::NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseEnter(InGeometry, InMouseEvent);
	bIsHovered = ItemInformation.Icon == nullptr;
	UE_LOG(LogTemp, Warning, TEXT("Item Name : %s"), *ItemInformation.Name.ToString());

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
	if (ControllerReference->Implements<UHUDInterface>())
	{
		IHUDInterface::Execute_UIUseInventoryItem(ControllerReference, Index);
	}

	

}

void UInventorySlot::NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation)
{
	UE_LOG(LogTemp, Warning, TEXT("Drag Detected"));

	Super::NativeOnDragDetected(InGeometry, InMouseEvent, OutOperation);
	if (ItemInformation.Icon == nullptr) { OutOperation = nullptr; return; }

	UE_LOG(LogTemp, Warning, TEXT("Dragging Item : %s"), *ItemInformation.Name.ToString());
	UDraggedItem* DraggedItem = CreateWidget<UDraggedItem>(this, DragWidgetStyle);
	DraggedItem->DraggedItemInformation = ItemInformation;

	UDragItem* Operation = NewObject<UDragItem>();
	
	Operation->Payload = this;
	Operation->DefaultDragVisual = DraggedItem;
	Operation->DraggedItemInformation = ItemInformation;
	Operation->Index = Index;
	Operation->bIsDraggedFromInventory = true;
	OutOperation = Operation;
}

bool UInventorySlot::NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	UE_LOG(LogTemp, Warning, TEXT("Drop Detected"));
	if(ControllerReference == nullptr) { return false; }
	Super::NativeOnDrop(InGeometry, InDragDropEvent, InOperation);
	UDragItem* Operation = Cast<UDragItem>(InOperation);
	if (Operation == nullptr) { return false; }
	int32 localDragedSlotIndex = Operation->Index;
	if (Operation->bIsDraggedFromInventory)
	{
		UE_LOG(LogTemp, Warning, TEXT("Dragged From Inventory slot %d to slot %d"), localDragedSlotIndex, Index);
		if (localDragedSlotIndex < (uint8)E_EquipmentSlot::ES_TotalCount)
		{
			UE_LOG(LogTemp, Warning, TEXT("Dragged to Inventory Slot"));
			IHUDInterface::Execute_UIUnequipInventoryItem(ControllerReference, localDragedSlotIndex, Index);
			return true;
		}
		if (Index < (uint8)E_EquipmentSlot::ES_TotalCount)
		{
			UE_LOG(LogTemp, Warning, TEXT("Dragged to Equipment Slot"));
			IHUDInterface::Execute_UIEquipInventoryItem(ControllerReference, localDragedSlotIndex, Index);
			return true;
		}
		bool bIsShiftKeyDown;
		IHUDInterface::Execute_UIGetIsShiftKeyDown(ControllerReference, bIsShiftKeyDown);
		if (bIsShiftKeyDown)
		{
			IHUDInterface::Execute_UISplitInventoryItem(ControllerReference, localDragedSlotIndex, Index, 1);
			return true;
		}
		IHUDInterface::Execute_UIMoveInventoryItem(ControllerReference, localDragedSlotIndex, Index);
		return true;
	}
	if (Operation->bIsDraggedFromContainer)
	{
		UE_LOG(LogTemp, Warning, TEXT("Dragged From Container"));
		if (Index < (uint8)E_EquipmentSlot::ES_TotalCount)
		{
			IHUDInterface::Execute_UIEquipFromContainer(ControllerReference, localDragedSlotIndex, Index);
			return true;
		}
		IHUDInterface::Execute_UITakeContainerItem(ControllerReference,localDragedSlotIndex, Index);
	}
	return false;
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
	bIsHovered = ItemInformation.Icon == nullptr ? true : false;
	return FReply::Unhandled();
}

void UInventorySlot::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	ControllerReference = Cast<AAdventureGamePlayerController>(GetOwningPlayer());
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

