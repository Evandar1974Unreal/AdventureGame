// Fill out your copyright notice in the Description page of Project Settings.


#include "ContainerSlot.h"
#include "HUDInterface.h"
#include "DraggedItem.h"
#include "DragItem.h"
#include "InventorySystem/Public/GlobalValues.h"
#include "AdventureGamePlayerController.h"
#include "Engine/Texture2D.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "ToolTip.h"
UContainerSlot::UContainerSlot(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{

}

ESlateVisibility UContainerSlot::GetBorderVisibility()
{
	return ItemInformation.Icon != nullptr ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Hidden;

}

FString UContainerSlot::GetAmmountText()
{
	return ItemInformation.Amount <= 1 || ItemInformation.Type == E_ItemType::IT_Curency ? FString() : FString::FromInt(ItemInformation.Amount);
}

FLinearColor UContainerSlot::GetBorderColor()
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
		Color = QualityColor.Common;
		break;
	}
	return Color;
}

ESlateVisibility UContainerSlot::GetNameVisibility()
{
	return bIsStorageSlot ? ESlateVisibility::Collapsed : ESlateVisibility::Visible;
}

FText UContainerSlot::GetNameText()
{
	FName name = ItemInformation.Name;
	FString amount = FString::FromInt(ItemInformation.Amount);
	return FText::FromString(ItemInformation.Type == E_ItemType::IT_Curency ? name.ToString() : name.ToString() + " x" + amount);
}

UToolTip* UContainerSlot::GetToolTipWidget()
{	
	UToolTip* Widget = CreateWidget<UToolTip>(this, ToolTipWidgetStyle);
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
		Info->EquipmentSlot = item.EquipmentSlot;
		Widget->ItemToolTipInfo = *Info;
		return Widget;
	}
	UE_LOG(LogTemp, Warning, TEXT("Controller Reference is null"));
	return Widget;
}

FSlateBrush UContainerSlot::GetIconBrush()
{
	FSlateBrush* Brush = new FSlateBrush();
	UTexture2D* texture = ItemInformation.Icon != nullptr ? ItemInformation.Icon : BackgroundIcon;
	Brush->SetResourceObject(texture);
	Brush->ImageSize = FVector2D(64, 64);
	Brush->DrawAs = ESlateBrushDrawType::Image;
	return *Brush;
}

void UContainerSlot::NativeConstruct()
{
	ControllerReference = Cast<AAdventureGamePlayerController>(GetWorld()->GetFirstPlayerController());
	Icon->BrushDelegate.BindUFunction(this, FName("GetIconBrush"));
	Icon->SynchronizeProperties();
	ItemBorder->BrushColorDelegate.BindUFunction(this, FName("GetBorderColor"));
	ItemBorder->VisibilityDelegate.BindUFunction(this, FName("GetBorderVisibility"));
	ItemBorder->SynchronizeProperties();
	ItemCount->TextDelegate.BindUFunction(this, FName("GetAmountText"));
	ItemCount->SynchronizeProperties();
	NameBox->VisibilityDelegate.BindUFunction(this, FName("GetNameVisibility"));
	NameBox->SynchronizeProperties();
	NameText->TextDelegate.BindUFunction(this, FName("GetNameText"));
	NameText->ColorAndOpacityDelegate.BindUFunction(this, FName("GetBorderColor"));
	NameText->SynchronizeProperties();
}

void UContainerSlot::NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	UE_LOG(LogTemp, Warning, TEXT("Mouse Enter Container"))
	Super::NativeOnMouseEnter(InGeometry, InMouseEvent);
	bIsHovered = ItemInformation.Icon != nullptr;
	if (bIsHovered)
	{
		Icon->SetToolTip(GetToolTipWidget());
	}
}

void UContainerSlot::NativeOnMouseLeave(const FPointerEvent& InMouseEvent)
{
	UE_LOG(LogTemp, Warning, TEXT("Mouse Leave Container"))
	Super::NativeOnMouseLeave(InMouseEvent);
	bIsHovered = false;
}

void UContainerSlot::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (!bIsHovered) { bIsRightButtonDown = false; return; }
	if (!bIsRightButtonDown) { return; }
	bIsRightButtonDown = false;
	bIsHovered = false;
	if (ControllerReference->Implements<UHUDInterface>())
	{
		IHUDInterface::Execute_UIUseContainerItem(ControllerReference, Index);
	}
}

void UContainerSlot::NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation)
{

	Super::NativeOnDragDetected(InGeometry, InMouseEvent, OutOperation);
	if (ItemInformation.Icon == nullptr) { OutOperation = nullptr; return; }
	UDraggedItem* DraggedItem = CreateWidget<UDraggedItem>(this, DragWidgetStyle);
	DraggedItem->DraggedItemInformation = ItemInformation;
	UDragItem* Operation = NewObject<UDragItem>();
	Operation->Payload = this;
	Operation->DefaultDragVisual = DraggedItem;
	Operation->DraggedItemInformation = ItemInformation;
	Operation->Index = Index;
	Operation->bIsDraggedFromContainer = true;
	OutOperation = Operation;
}

bool UContainerSlot::NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	UE_LOG(LogTemp, Warning, TEXT("On Drop"));
	if (ControllerReference == nullptr) 
	{
		UE_LOG(LogTemp, Warning, TEXT("Controller Reference is null"));
		return false; 
	}
	Super::NativeOnDrop(InGeometry, InDragDropEvent, InOperation);
	UDragItem* Operation = Cast<UDragItem>(InOperation);
	if (Operation == nullptr) 
	{
		UE_LOG(LogTemp, Warning, TEXT("Operation is null"));
		return false; 
	}
	int32 localDragedSlotIndex = Operation->Index;
	if (Operation->bIsDraggedFromInventory)
	{
		if (localDragedSlotIndex < (uint8)E_EquipmentSlot::ES_TotalCount)
		{
			IHUDInterface::Execute_UIUnEquipToContainer(ControllerReference, localDragedSlotIndex, Index);
			return true;
		}

		bool bIsShiftKeyDown;
		IHUDInterface::Execute_UIGetIsShiftKeyDown(ControllerReference, bIsShiftKeyDown);
		if (bIsShiftKeyDown)
		{
			IHUDInterface::Execute_UISplitItemFromInventory(ControllerReference, localDragedSlotIndex, Index, 1);
			return true;
		}
		IHUDInterface::Execute_UIDepositContainerItem(ControllerReference, localDragedSlotIndex, Index);
		return true;
	}
	if (Operation->bIsDraggedFromContainer)
	{
		bool bIsShiftKeyDown;
		IHUDInterface::Execute_UIGetIsShiftKeyDown(ControllerReference, bIsShiftKeyDown);
		if (bIsShiftKeyDown)
		{
			IHUDInterface::Execute_UISplitContainerItem(ControllerReference, localDragedSlotIndex, Index, 1);
			return true;
		}
		IHUDInterface::Execute_UIMoveContainerItem(ControllerReference, localDragedSlotIndex, Index);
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
	bIsHovered = ItemInformation.Icon != nullptr ? true : false;
	return FReply::Unhandled();
}

void UContainerSlot::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	
	
}
