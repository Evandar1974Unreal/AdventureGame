// Fill out your copyright notice in the Description page of Project Settings.


#include "ItemToolTip.h"
#include "GlobalValues.h"
#include "UObject/Class.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/SizeBox.h"
#include "DragWidgetOp.h"
#include "Blueprint/WidgetTree.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Blueprint/SlateBlueprintLibrary.h"
#include "Blueprint/WidgetBlueprintLibrary.h"

UItemToolTip::UItemToolTip(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{

}


enum ESlateVisibility UItemToolTip::GetBorderVisibility()
{
	return ItemToolTipInfo.Icon->IsValidLowLevel() ? ESlateVisibility::Visible : ESlateVisibility::Hidden;
}

FLinearColor UItemToolTip::GetBorderColor()
{
	FLinearColor LocalColour;
	F_QualityColours LocalQualityColours;
	switch (ItemToolTipInfo.Quality)
	{
	case E_Quality::Q_Poor:
		return LocalQualityColours.poor;
		break;
	case E_Quality::Q_Common:
		return LocalQualityColours.Common;
		break;
	case E_Quality::Q_Uncommon:
		return LocalQualityColours.Uncommon;
		break;
	case E_Quality::Q_Rare:
		return LocalQualityColours.Rare;
		break;
	case E_Quality::Q_Epic:
		return LocalQualityColours.Epic;
		break;
	case E_Quality::Q_Legendary:
		return LocalQualityColours.Legendary;
		break;
	default:
		return LocalQualityColours.Common;
		break;
	}
}

FText UItemToolTip::GetNameText()
{
	return FText::FromString(ItemToolTipInfo.Name.ToString());
}

FText UItemToolTip::GetTypeText()
{
	TEnumAsByte<E_ItemType> YourEnumValue = ItemToolTipInfo.Type;
	TEnumAsByte<E_EquipmentType> ETypeValue = ItemToolTipInfo.EquipmentType;
	TEnumAsByte<E_EquipmentSlot> ESlotValue = ItemToolTipInfo.EquipmentSlot;
	UEnum* EnumPtr = FindObject<UEnum>(ANY_PACKAGE, TEXT("E_ItemType"), true);
	UEnum* TypeEnumPtr = FindObject<UEnum>(ANY_PACKAGE, TEXT("E_EquipmentType"), true);
	UEnum* SlotEnumPtr = FindObject<UEnum>(ANY_PACKAGE, TEXT("E_EquipmentSlot"), true);
	FText ItemType;
	FText TypeText;
	FText SlotText;
	if (!TypeEnumPtr)
	{
		return FText::FromString("Bad Enum");
	}
	if (ItemToolTipInfo.Type != E_ItemType::IT_Equipment)
	{
#if WITH_EDITOR
		ItemType = EnumPtr->GetDisplayNameTextByValue(YourEnumValue.GetIntValue());
		return ItemType;
#else

		ItemType = EnumPtr->GetEnumName(YourEnumValue.GetIntValue());
		return ItemType;
#endif
	}
	switch (ItemToolTipInfo.EquipmentType)
	{
	case E_EquipmentType::ET_Armor:
#if WITH_EDITOR

		TypeText = TypeEnumPtr->GetDisplayNameTextByValue(ETypeValue.GetIntValue());
		SlotText = SlotEnumPtr->GetDisplayNameTextByValue(ESlotValue.GetIntValue());
		return FText::Format(FText::FromString("{0} {1}"), TypeText, SlotText);
#else
		TypeText = TypeEnumPtr->GetEnumName(ETypeValue.GetIntValue());
		SlotText = SlotEnumPtr->GetEnumName(ESlotValue.GetIntValue());
		return FText::Format(FText::FromString("{0} {1}"), TypeText, SlotText);
#endif		
		break;
	default:
#if WITH_EDITOR
		TypeText = TypeEnumPtr->GetDisplayNameTextByValue(ETypeValue.GetIntValue());
		return TypeText;
#else
		TypeText = TypeEnumPtr->GetEnumName(ETypeValue.GetIntValue());
		return TypeText;
#endif
		break;
	}
	FText LocalText;
}

enum ESlateVisibility UItemToolTip::GetVisibility()
{
	if (ItemToolTipInfo.Icon != nullptr)
	{
		return ESlateVisibility::SelfHitTestInvisible;
	}
	return ESlateVisibility::Collapsed;

}

FText UItemToolTip::GetDamageText()
{
	if (ItemToolTipInfo.Damage > 0)
	{
		FString LocalString = ("Damage: " + FString::FromInt(ItemToolTipInfo.Damage));
		return FText::FromString(LocalString);
	}
	return FText::FromString("");
}

enum ESlateVisibility UItemToolTip::GetDamageVisibility()
{
	if (ItemToolTipInfo.Damage > 0)
	{
		return ESlateVisibility::SelfHitTestInvisible;
	}
	return ESlateVisibility::Collapsed;
}

FText UItemToolTip::GetArmourText()
{
	if (ItemToolTipInfo.Armor > 0)
	{
		return FText::FromString(("Armour: " + FString::FromInt(ItemToolTipInfo.Armor)));
	}
	return FText::FromString("");

}

enum ESlateVisibility UItemToolTip::GetArmourVisibility()
{
	if (ItemToolTipInfo.Armor > 0)
	{
		return ESlateVisibility::SelfHitTestInvisible;
	}
	return ESlateVisibility::Collapsed;
}

FText UItemToolTip::GetStrengthText()
{
	if (ItemToolTipInfo.Strength > 0)
	{
		return FText::FromString("Strength: " + FString::FromInt(ItemToolTipInfo.Strength));
	}
	return FText::FromString("");
}

enum ESlateVisibility UItemToolTip::GetStrengthVisibility()
{
	if (ItemToolTipInfo.Strength > 0)
	{
		return ESlateVisibility::SelfHitTestInvisible;
	}
	return ESlateVisibility::Collapsed;
}

FText UItemToolTip::GetDexterityText()
{
	if (ItemToolTipInfo.Dexterity > 0)
	{
		return FText::FromString("Dexterity: " + FString::FromInt(ItemToolTipInfo.Dexterity));
	}
	return FText::FromString("");
}

enum ESlateVisibility UItemToolTip::GetDexterityVisibility()
{
	if (ItemToolTipInfo.Dexterity > 0)
	{
		return ESlateVisibility::SelfHitTestInvisible;
	}
	return ESlateVisibility::Collapsed;
}

FText UItemToolTip::GetIntelligenceText()
{
	if (ItemToolTipInfo.Intelligence > 0)
	{
		return FText::FromString("Intelligence: " + FString::FromInt(ItemToolTipInfo.Intelligence));
	}
	return FText::FromString("");
}

enum ESlateVisibility UItemToolTip::GetIntelligenceVisibility()
{
	if (ItemToolTipInfo.Intelligence > 0)
	{
		return ESlateVisibility::SelfHitTestInvisible;
	}
	return ESlateVisibility::Collapsed;
}

FText UItemToolTip::GetUseText()
{
	if (ItemToolTipInfo.Type != E_ItemType::IT_Consumable) { return FText::FromString(""); }
	if (ItemToolTipInfo.Duration < 1.0) { return FText::FromString("Restores " + FString::FromInt(ItemToolTipInfo.Health) + " Health"); }
	return FText::FromString("Restores " + FString::FromInt(ItemToolTipInfo.Health) + " Health over " + FString::FromInt(ItemToolTipInfo.Duration) + " seconds");
}

enum ESlateVisibility UItemToolTip::GetUseVisibility()
{
	return ItemToolTipInfo.Type != E_ItemType::IT_Consumable ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible;
}

FText UItemToolTip::GetDescriptionText()
{
	if (ItemToolTipInfo.Description.IsEmpty()) { return FText::FromString(""); }

	return FText::FromString("'" + ItemToolTipInfo.Description.ToString() + "'");
}

enum ESlateVisibility UItemToolTip::GetDescriptionVisibility()
{
	return ItemToolTipInfo.Description.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible;

}

FText UItemToolTip::GetStackSizeText()
{
	if (!ItemToolTipInfo.bStackable)
	{
		return FText::FromString("");
	}
	return FText::FromString("Stack: "+FString::FromInt(ItemToolTipInfo.StackSize)+ "/" + FString::FromInt(ItemToolTipInfo.MaxStackSize));

}

enum ESlateVisibility UItemToolTip::GetStackSizeVisibility()
{
	return ItemToolTipInfo.bStackable ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed;
}

bool UItemToolTip::Initialize()
{
	return Super::Initialize();
}

void UItemToolTip::NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation)
{
	Super::NativeOnDragDetected(InGeometry, InMouseEvent, OutOperation);
	FVector2D WindowOffset = InGeometry.AbsoluteToLocal(InMouseEvent.GetScreenSpacePosition());
	UDragWidgetOp* DragWidget = Cast<UDragWidgetOp>(UWidgetBlueprintLibrary::CreateDragDropOperation(UDragWidgetOp::StaticClass()));
	if (DragWidget)
	{
		DragWidget->DefaultDragVisual = this;
		DragWidget->Pivot = EDragPivot::CenterCenter;
		DragWidget->Offset = FVector2D(0, 0);
		DragWidget->WidgetToDrag = this;
		DragWidget->DragOffset = WindowOffset;
		OutOperation = DragWidget;
	}
	RemoveFromParent();
}

void UItemToolTip::NativeConstruct()
{

	Super::NativeConstruct();
	ItemName->TextDelegate.BindUFunction(this, "GetNameText");
	ItemName->ColorAndOpacityDelegate.BindUFunction(this, "GetBorderColour");
	ItemName->SynchronizeProperties();
	Type->TextDelegate.BindUFunction(this, "GetTypeText");
	Type->SynchronizeProperties();
	Damage->TextDelegate.BindUFunction(this, "GetDamageText");
	Damage->VisibilityDelegate.BindUFunction(this, "GetDamageVisibility");
	Damage->SynchronizeProperties();
	Armour->TextDelegate.BindUFunction(this, "GetArmourText");
	Armour->VisibilityDelegate.BindUFunction(this, "GetArmourVisibility");
	Armour->SynchronizeProperties();
	Strength->TextDelegate.BindUFunction(this, "GetStrengthText");
	Strength->VisibilityDelegate.BindUFunction(this, "GetStrengthVisibility");
	Strength->SynchronizeProperties();
	Dexterity->TextDelegate.BindUFunction(this, "GetDexterityText");
	Dexterity->VisibilityDelegate.BindUFunction(this, "GetDexterityVisibility");
	Dexterity->SynchronizeProperties();
	Intelligence->TextDelegate.BindUFunction(this, "GetIntelligenceText");
	Intelligence->VisibilityDelegate.BindUFunction(this, "GetIntelligenceVisibility");
	Intelligence->SynchronizeProperties();
	Use->TextDelegate.BindUFunction(this, "GetUseText");
	Use->VisibilityDelegate.BindUFunction(this, "GetUseVisibility");
	Use->SynchronizeProperties();
	Description->TextDelegate.BindUFunction(this, "GetDescriptionText");
	Description->VisibilityDelegate.BindUFunction(this, "GetDescriptionVisibility");
	Description->SynchronizeProperties();
	StackSize->TextDelegate.BindUFunction(this, "GetStackSizeText");
	StackSize->VisibilityDelegate.BindUFunction(this, "GetStackSizeVisibility");
	StackSize->SynchronizeProperties();

}

void UItemToolTip::NativeOnInitialized()
{

	Super::NativeOnInitialized();


}

void UItemToolTip::NativePreConstruct()
{


	Super::NativePreConstruct();

}
