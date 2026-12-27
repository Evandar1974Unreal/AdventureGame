// Fill out your copyright notice in the Description page of Project Settings.


#include "HotbarSlotWidget.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "DragItemOp.h"
#include "DraggedItemWidget.h"
#include "MainHUDInterface.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"
#include "MainGamePlayerController.h"
#include "ItemToolTip.h"
#include "Itemisation.h"
#include "CharacterInventoryComponent.h"
#include "GeneratedCampaign.h"


UHotbarSlotWidget::UHotbarSlotWidget(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{

}

FText UHotbarSlotWidget::GetNumberText()
{
	return FText::FromString(FString::FromInt(HotbarNumber+1));
}

UWidget* UHotbarSlotWidget::GetToolTipWidget()
{
	UItemToolTip* Widget = CreateWidget<UItemToolTip>(this, ToolTipWidgetStyle);
	if (!Widget || ItemInformation.Icon == nullptr) return Widget;
	if (ItemInformation.InstanceId.IsValid())
	{ Widget->ItemToolTipInfo = UItemisationLibrary::ResolveToolTip(ItemInformation, nullptr); return Widget; }
	if(ControllerReference)
	{
	F_InventoryItem Item; 
	IMainHUDInterface::Execute_UIGetToolTipInfo(ControllerReference, ItemInformation.ID, Item); //Interface->UIGetToolTipInfo(ItemInformation.ID, Item);
	F_ToolTipInfo ToolTipInfo;
	ToolTipInfo.Name = Item.Name;
	ToolTipInfo.Description = Item.Description;
	ToolTipInfo.bStackable = Item.bStackable;
	ToolTipInfo.MaxStackSize = Item.MaxStackSize;
	ToolTipInfo.Health = Item.Health;
	ToolTipInfo.Duration = Item.Duration;
	ToolTipInfo.EquipmentType = Item.EquipmentType;
	ToolTipInfo.EquipmentSlot = Item.EquipmentSlot;
	ToolTipInfo.Damage = Item.Damage;
	ToolTipInfo.Armor = Item.Armor;
	ToolTipInfo.Strength = Item.Strength;
	ToolTipInfo.Dexterity = Item.Dexterity;
	Widget->ItemToolTipInfo = ToolTipInfo;
	}
	return Widget;
}

FSlateBrush UHotbarSlotWidget::GetIconBrush()
{
	UTexture2D* Image = ItemInformation.Icon != nullptr ? ItemInformation.Icon : BackgroundIcon;
	FSlateBrush* IconBrush = new FSlateBrush();
	IconBrush->ImageSize = FVector2D(64.f, 64.f);
	IconBrush->SetResourceObject(Image);
	IconBrush->DrawAs = ESlateBrushDrawType::Image;
	IconBrush->Tiling = ESlateBrushTileType::NoTile;
	return *IconBrush;
}


void UHotbarSlotWidget::NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation)
{
	Super::NativeOnDragDetected(InGeometry, InMouseEvent, OutOperation);
	if (ItemInformation.Icon == nullptr){OutOperation = nullptr; return;}
	UDraggedItemWidget* DraggedItem = CreateWidget<UDraggedItemWidget>(this, UDraggedItemWidget::StaticClass());
	DraggedItem->DraggedItemInformation = ItemInformation;
	UDragItemOp* DragItem = NewObject<UDragItemOp>(this, UDragItemOp::StaticClass());
	DragItem->DraggedItemInformation = ItemInformation;
	DragItem->Index = HotbarNumber;
	DragItem->DefaultDragVisual = DraggedItem;
	DragItem->bIsDraggedFromHotbar = true;
	if (AGeneratedCampaignController* Campaign = Cast<AGeneratedCampaignController>(ControllerReference))
	{ if (AGeneratedCampaignPlayer* Droid = Cast<AGeneratedCampaignPlayer>(Campaign->GetPawn())) { DragItem->SourceDroidId = Droid->DroidId; } }
	OutOperation = DragItem;
}

bool UHotbarSlotWidget::NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	Super::NativeOnDrop(InGeometry, InDragDropEvent, InOperation);
	UDragItemOp* DragItem = Cast<UDragItemOp>(InOperation);
	if (!DragItem){return false;}
	if (AGeneratedCampaignController* Campaign = Cast<AGeneratedCampaignController>(ControllerReference); Campaign && !Campaign->ValidateDrag(DragItem)) { return false; }
	if (!ControllerReference || !ControllerReference->Implements<UMainHUDInterface>()){return false;}
	IMainHUDInterface::Execute_UIMoveHotbarItem(ControllerReference, DragItem->Index, HotbarNumber, DragItem->bIsDraggedFromInventory, DragItem->bIsDraggedFromHotbar); //
	return true;
}

FReply UHotbarSlotWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
	FEventReply ReplyResult = UWidgetBlueprintLibrary::DetectDragIfPressed(InMouseEvent, this, EKeys::LeftMouseButton);
	return ReplyResult.NativeReply;
}

void UHotbarSlotWidget::NativeConstruct()
{
	Super::NativeConstruct();
	ControllerReference = GetOwningPlayer();
	Number->TextDelegate.BindUFunction(this, "GetNumberText");
	Number->SynchronizeProperties();
	Icon->BrushDelegate.BindUFunction(this, "GetIconBrush");
	Icon->SynchronizeProperties();
}
