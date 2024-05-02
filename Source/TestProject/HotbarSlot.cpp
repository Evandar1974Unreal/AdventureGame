// Fill out your copyright notice in the Description page of Project Settings.


#include "HotbarSlot.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "DragItem.h"
#include "DraggedItem.h"
#include "HUDInterface.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"
#include "AdventureGamePlayerController.h"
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
	if(ItemInformation.Icon == nullptr){return nullptr;}
	AAdventureGamePlayerController* PlayerController = Cast<AAdventureGamePlayerController>(GetOwningPlayer());
	if(!PlayerController->Implements<UHUDInterface>()) {return nullptr;}
	F_InventoryItem Item; 
	IHUDInterface::Execute_UIGetToolTipInfo(PlayerController, ItemInformation.ID, Item); //Interface->UIGetToolTipInfo(ItemInformation.ID, Item);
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

FSlateBrush UHotbarSlot::GetIconBrush()
{
	UTexture2D* Image = ItemInformation.Icon != nullptr ? ItemInformation.Icon : BackgroundIcon;
	FSlateBrush* IconBrush = new FSlateBrush();
	IconBrush->ImageSize = FVector2D(64.f, 64.f);
	IconBrush->SetResourceObject(Image);
	IconBrush->DrawAs = ESlateBrushDrawType::Image;
	IconBrush->Tiling = ESlateBrushTileType::NoTile;
	return *IconBrush;
}


void UHotbarSlot::NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation)
{
	Super::NativeOnDragDetected(InGeometry, InMouseEvent, OutOperation);
	if (ItemInformation.Icon == nullptr){OutOperation = nullptr; return;}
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
	AAdventureGamePlayerController* PlayerController = Cast<AAdventureGamePlayerController>(GetOwningPlayer());
	if (!PlayerController->Implements<UHUDInterface>()){return false;}
	IHUDInterface::Execute_UIMoveHotbarItem(PlayerController, DragItem->Index, HotbarNumber, DragItem->bIsDraggedFromInventory, DragItem->bIsDraggedFromHotbar); //
	return true;
}

FReply UHotbarSlot::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
	FEventReply ReplyResult = UWidgetBlueprintLibrary::DetectDragIfPressed(InMouseEvent, this, EKeys::LeftMouseButton);
	return ReplyResult.NativeReply;
}

void UHotbarSlot::NativeConstruct()
{
	Super::NativeConstruct();
	Number->TextDelegate.BindUFunction(this, "GetNumberText");
	Number->SynchronizeProperties();
	Icon->BrushDelegate.BindUFunction(this, "GetIconBrush");
	Icon->SynchronizeProperties();
}
