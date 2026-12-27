// Fill out your copyright notice in the Description page of Project Settings.


#include "ContainerSlotWidget.h"
#include "MainHUDInterface.h"
#include "DraggedItemWidget.h"
#include "DragItemOp.h"
#include "MainGamePlayerController.h"
#include "GeneratedCampaign.h"
#include "Engine/Texture2D.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "ItemToolTip.h"
#include "Itemisation.h"
UContainerSlotWidget::UContainerSlotWidget(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{

}

ESlateVisibility UContainerSlotWidget::GetBorderVisibility()
{
	return ItemInformation.Icon != nullptr ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Hidden;

}

FString UContainerSlotWidget::GetAmmountText()
{
	return ItemInformation.Amount <= 1 || ItemInformation.Type == E_ItemType::IT_Curency ? FString() : FString::FromInt(ItemInformation.Amount);
}

FText UContainerSlotWidget::GetAmountDisplayText()
{
	return FText::FromString(GetAmmountText());
}

FLinearColor UContainerSlotWidget::GetBorderColor()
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

ESlateVisibility UContainerSlotWidget::GetNameVisibility()
{
	return bIsStorageSlot ? ESlateVisibility::Collapsed : ESlateVisibility::Visible;
}

FText UContainerSlotWidget::GetNameText()
{
	FName name = ItemInformation.Name;
	FString amount = FString::FromInt(ItemInformation.Amount);
	return FText::FromString(ItemInformation.Type == E_ItemType::IT_Curency ? name.ToString() : name.ToString() + " x" + amount);
}

UItemToolTip* UContainerSlotWidget::GetToolTipWidget()
{	
	UItemToolTip* Widget = CreateWidget<UItemToolTip>(this, ToolTipWidgetStyle);
	if (!Widget || ItemInformation.Icon == nullptr) return Widget;
	if (ItemInformation.InstanceId.IsValid() || Cast<AGeneratedCampaignController>(ControllerReference)) { Widget->ItemToolTipInfo = ItemInformation.ToolTip; return Widget; }
	if (ControllerReference)
	{
		F_InventoryItem item;
		IMainHUDInterface::Execute_UIGetToolTipInfo(ControllerReference, ItemInformation.ID, item);
		Widget->ItemToolTipInfo = UItemisationLibrary::MakeToolTip(item);
		Widget->ItemToolTipInfo.Quality = ItemInformation.Quality;
		return Widget;
	}
	UE_LOG(LogTemp, Warning, TEXT("Controller Reference is null"));
	return Widget;
}

FSlateBrush UContainerSlotWidget::GetIconBrush()
{
	FSlateBrush Brush;
	UTexture2D* texture = ItemInformation.Icon != nullptr ? ItemInformation.Icon : BackgroundIcon;
	Brush.SetResourceObject(texture);
	Brush.ImageSize = FVector2D(64, 64);
	Brush.DrawAs = ESlateBrushDrawType::Image;
	return Brush;
}

void UContainerSlotWidget::NativeConstruct()
{
	ControllerReference = GetOwningPlayer();
	Icon->BrushDelegate.BindUFunction(this, FName("GetIconBrush"));
	Icon->SynchronizeProperties();
	ItemBorder->BrushColorDelegate.BindUFunction(this, FName("GetBorderColor"));
	ItemBorder->VisibilityDelegate.BindUFunction(this, FName("GetBorderVisibility"));
	ItemBorder->SynchronizeProperties();
	ItemCount->TextDelegate.BindUFunction(this, FName("GetAmountDisplayText"));
	ItemCount->SynchronizeProperties();
	NameBox->VisibilityDelegate.BindUFunction(this, FName("GetNameVisibility"));
	NameBox->SynchronizeProperties();
	NameText->TextDelegate.BindUFunction(this, FName("GetNameText"));
	NameText->ColorAndOpacityDelegate.BindUFunction(this, FName("GetBorderColor"));
	NameText->SynchronizeProperties();
}

void UContainerSlotWidget::NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	UE_LOG(LogTemp, Warning, TEXT("Mouse Enter Container"))
	Super::NativeOnMouseEnter(InGeometry, InMouseEvent);
	bIsHovered = ItemInformation.Icon != nullptr;
	if (bIsHovered)
	{
		Icon->SetToolTip(GetToolTipWidget());
	}
}

void UContainerSlotWidget::NativeOnMouseLeave(const FPointerEvent& InMouseEvent)
{
	UE_LOG(LogTemp, Warning, TEXT("Mouse Leave Container"))
	Super::NativeOnMouseLeave(InMouseEvent);
	bIsHovered = false;
}

void UContainerSlotWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (!bIsHovered) { bIsRightButtonDown = false; return; }
	if (!bIsRightButtonDown) { return; }
	bIsRightButtonDown = false;
	bIsHovered = false;
	if (ControllerReference->Implements<UMainHUDInterface>())
	{
		IMainHUDInterface::Execute_UIUseContainerItem(ControllerReference, Index);
	}
}

void UContainerSlotWidget::NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation)
{

	Super::NativeOnDragDetected(InGeometry, InMouseEvent, OutOperation);
	if (ItemInformation.Icon == nullptr) { OutOperation = nullptr; return; }
	UDraggedItemWidget* DraggedItem = CreateWidget<UDraggedItemWidget>(this, DragWidgetStyle);
	DraggedItem->DraggedItemInformation = ItemInformation;
	UDragItemOp* Operation = NewObject<UDragItemOp>();
	Operation->Payload = this;
	Operation->DefaultDragVisual = DraggedItem;
	Operation->DraggedItemInformation = ItemInformation;
	Operation->Index = Index;
	Operation->bIsDraggedFromContainer = true;
	if (AGeneratedCampaignController* Campaign = Cast<AGeneratedCampaignController>(ControllerReference))
	{ Campaign->BindChestDrag(Operation); }
	OutOperation = Operation;
}

bool UContainerSlotWidget::NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	UE_LOG(LogTemp, Warning, TEXT("On Drop"));
	if (ControllerReference == nullptr) 
	{
		UE_LOG(LogTemp, Warning, TEXT("Controller Reference is null"));
		return false; 
	}
	Super::NativeOnDrop(InGeometry, InDragDropEvent, InOperation);
	UDragItemOp* Operation = Cast<UDragItemOp>(InOperation);
	if (Operation == nullptr) 
	{
		UE_LOG(LogTemp, Warning, TEXT("Operation is null"));
		return false; 
	}
	if (AGeneratedCampaignController* Campaign = Cast<AGeneratedCampaignController>(ControllerReference))
	{ if (!Campaign->IsChestDragCurrent(Operation) || !Campaign->ValidateDrag(Operation)) { return false; } }
	int32 localDragedSlotIndex = Operation->Index;
	if (Operation->bIsDraggedFromInventory)
	{
		if (localDragedSlotIndex < (uint8)E_EquipmentSlot::ES_TotalCount || (Cast<AGeneratedCampaignController>(ControllerReference) && (localDragedSlotIndex == 1000 || localDragedSlotIndex == 1001)))
		{
			IMainHUDInterface::Execute_UIUnEquipToContainer(ControllerReference, localDragedSlotIndex, Index);
			return true;
		}

		bool bIsShiftKeyDown;
		IMainHUDInterface::Execute_UIGetIsShiftKeyDown(ControllerReference, bIsShiftKeyDown);
		if (bIsShiftKeyDown)
		{
			IMainHUDInterface::Execute_UISplitItemFromInventory(ControllerReference, localDragedSlotIndex, Index, 1);
			return true;
		}
		IMainHUDInterface::Execute_UIDepositContainerItem(ControllerReference, localDragedSlotIndex, Index);
		return true;
	}
	if (Operation->bIsDraggedFromContainer)
	{
		bool bIsShiftKeyDown;
		IMainHUDInterface::Execute_UIGetIsShiftKeyDown(ControllerReference, bIsShiftKeyDown);
		if (bIsShiftKeyDown)
		{
			IMainHUDInterface::Execute_UISplitContainerItem(ControllerReference, localDragedSlotIndex, Index, 1);
			return true;
		}
		IMainHUDInterface::Execute_UIMoveContainerItem(ControllerReference, localDragedSlotIndex, Index);
		return true;
	}
	return false;
}

FReply UContainerSlotWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
	bIsRightButtonDown = InMouseEvent.IsMouseButtonDown(EKeys::RightMouseButton);
	FEventReply ReplyResult = UWidgetBlueprintLibrary::DetectDragIfPressed(InMouseEvent, this, EKeys::LeftMouseButton);
	return bIsRightButtonDown ? FReply::Handled() : ReplyResult.NativeReply;
}

FReply UContainerSlotWidget::NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseButtonUp(InGeometry, InMouseEvent);
	bIsRightButtonDown = InMouseEvent.IsMouseButtonDown(EKeys::RightMouseButton);
	return FReply::Unhandled();
}

FReply UContainerSlotWidget::NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseMove(InGeometry, InMouseEvent);
	bIsHovered = ItemInformation.Icon != nullptr ? true : false;
	return FReply::Unhandled();
}

void UContainerSlotWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	
	
}
