// Fill out your copyright notice in the Description page of Project Settings.


#include "HotbarSlot.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "DragItem.h"
#include "DraggedItem.h"
#include "HUDInterface.h"
#include "Engine/Texture2D.h"
#include "ToolTip.h"


UHotbarSlot::UHotbarSlot(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{

}

FText UHotbarSlot::GetNumberText()
{
	return FText::FromString(FString::FromInt(HotbarNumber));
}

UWidget* UHotbarSlot::GetToolTipWidget()
{
	if(!ItemInformation.Icon->IsValidLowLevel()){return nullptr;}
	IHUDInterface* Interface = Cast<IHUDInterface>(GetOwningPlayer());
	if (!Interface){return nullptr;}
	F_InventoryItem Item; 
	Interface->UIGetToolTipInfo(ItemInformation.ID, Item);
	F_ToolTipInfo ToolTipInfo;
	ToolTipInfo.Name = Item.Name;
	ToolTipInfo.Description = Item.Description;
	ToolTipInfo.bStackable = Item.bStackable;
	ToolTipInfo.MaxStackSize = Item.MaxStackSize;
	ToolTipInfo.Health = Item.Health;
	ToolTipInfo.Duration = Item.Duration;
	ToolTipInfo.EquipmentType = Item.EquipmentType;
	ToolTipInfo.EquipmentSlot = Item.EquipmentSlotType;
	ToolTipInfo.Damage = Item.Damage;
	ToolTipInfo.Armor = Item.Armor;
	ToolTipInfo.Strength = Item.Strength;
	ToolTipInfo.Dexterity = Item.Dexterity;
	ToolTipInfo.Intelligence = Item.Intelligence;
	UToolTip* Widget = CreateWidget<UToolTip>(this, UToolTip::StaticClass());
	Widget->ItemToolTipInfo = ToolTipInfo;
	return Widget;
}

FSlateBrush* UHotbarSlot::GetIconBrush()
{
	UTexture2D* Image = ItemInformation.Icon->IsValidLowLevel()? ItemInformation.Icon : BackgroundIcon;
	FSlateBrush* IconBrush = new FSlateBrush();
	IconBrush->ImageSize = FVector2D(64.f, 64.f);
	IconBrush->SetResourceObject(Image);
	IconBrush->DrawAs = ESlateBrushDrawType::Image;
	IconBrush->Tiling = ESlateBrushTileType::NoTile;
	return IconBrush;
}

void UHotbarSlot::NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation)
{
	Super::NativeOnDragDetected(InGeometry, InMouseEvent, OutOperation);
	if (!ItemInformation.Icon->IsValidLowLevel()){OutOperation = nullptr; return;}
	UDraggedItem* DraggedItem = CreateWidget<UDraggedItem>(this, UDraggedItem::StaticClass());
	DraggedItem->DraggedItemInformation = ItemInformation;
	UDragItem* DragItem = NewObject<UDragItem>(this, UDragItem::StaticClass());
	DragItem->DraggedItemInformation = ItemInformation;
	DragItem->Index = HotbarNumber;
	DragItem->DefaultDragVisual = DraggedItem;
	DragItem->bIsDraggedFromHotbar;
	OutOperation = DragItem;
}

bool UHotbarSlot::NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	Super::NativeOnDrop(InGeometry, InDragDropEvent, InOperation);
	UDragItem* DragItem = Cast<UDragItem>(InOperation);
	if (!DragItem){return false;}
	IHUDInterface* Interface = Cast<IHUDInterface>(GetOwningPlayer());
	if (!Interface){return false;}
	Interface->UIMoveHotbarItem(DragItem->Index, HotbarNumber, DragItem->bIsDraggedFromInventory, DragItem->bIsDraggedFromHotbar);
	return true;
}

FReply UHotbarSlot::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
	FEventReply ReplyResult = UWidgetBlueprintLibrary::DetectDragIfPressed(InMouseEvent, this, EKeys::LeftMouseButton);
	return ReplyResult.NativeReply;
}
