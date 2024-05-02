// Fill out your copyright notice in the Description page of Project Settings.


#include "ToolTip.h"
#include "Globals.h"
#include "UObject/Class.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/SizeBox.h"
#include "DragWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Blueprint/SlateBlueprintLibrary.h"
#include "Blueprint/WidgetBlueprintLibrary.h"

UToolTip::UToolTip(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{

}


enum ESlateVisibility UToolTip::GetBorderVisibility()
{
	return ItemToolTipInfo.Icon->IsValidLowLevel() ? ESlateVisibility::Visible : ESlateVisibility::Hidden;
}

FLinearColor UToolTip::GetBorderColor()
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

FText UToolTip::GetNameText()
{
	return FText::FromString(ItemToolTipInfo.Name.ToString());
}

FText UToolTip::GetTypeText()
{
	if (ItemToolTipInfo.Type != E_ItemType::IT_Equipment)
	{
		return FText::FromString(UEnum::GetValueAsString(ItemToolTipInfo.Type));
	}
	switch (ItemToolTipInfo.EquipmentType)
	{
	case E_EquipmentType::ET_Armor:
		return FText::FromString(UEnum::GetValueAsString(ItemToolTipInfo.EquipmentSlot));
		break;
	default:
		return FText::FromString(UEnum::GetValueAsString(ItemToolTipInfo.EquipmentType));
		break;
	}
}

enum ESlateVisibility UToolTip::GetVisibility()
{
	if (ItemToolTipInfo.Icon->IsValidLowLevel())
	{
		return ESlateVisibility::SelfHitTestInvisible;
	}
	return ESlateVisibility::Hidden;

}

FText UToolTip::GetDamageText()
{
	if (ItemToolTipInfo.Damage > 0)
	{
		return FText::FromString(FString::FromInt(ItemToolTipInfo.Damage));
	}
	return FText::FromString("");
}

enum ESlateVisibility UToolTip::GetDamageVisibility()
{
	if (ItemToolTipInfo.Damage > 0)
	{
		return ESlateVisibility::SelfHitTestInvisible;
	}
	return ESlateVisibility::Hidden;
}

FText UToolTip::GetArmourText()
{
	if (ItemToolTipInfo.Armor > 0)
	{
		return FText::FromString(FString::FromInt(ItemToolTipInfo.Armor));
	}
	return FText::FromString("");

}

enum ESlateVisibility UToolTip::GetArmourVisibility()
{
	if (ItemToolTipInfo.Armor > 0)
	{
		return ESlateVisibility::SelfHitTestInvisible;
	}
	return ESlateVisibility::Hidden;
}

FText UToolTip::GetStrengthText()
{
	if (ItemToolTipInfo.Strength > 0)
	{
		return FText::FromString(FString::FromInt(ItemToolTipInfo.Strength));
	}
	return FText::FromString("");
}

enum ESlateVisibility UToolTip::GetStrengthVisibility()
{
	if (ItemToolTipInfo.Strength > 0)
	{
		return ESlateVisibility::SelfHitTestInvisible;
	}
	return ESlateVisibility::Hidden;
}

FText UToolTip::GetDexterityText()
{
	if (ItemToolTipInfo.Dexterity > 0)
	{
		return FText::FromString(FString::FromInt(ItemToolTipInfo.Dexterity));
	}
	return FText::FromString("");
}

enum ESlateVisibility UToolTip::GetDexterityVisibility()
{
	if (ItemToolTipInfo.Dexterity > 0)
	{
		return ESlateVisibility::SelfHitTestInvisible;
	}
	return ESlateVisibility::Hidden;
}

FText UToolTip::GetIntelligenceText()
{
	if (ItemToolTipInfo.Intelligence > 0)
	{
		return FText::FromString(FString::FromInt(ItemToolTipInfo.Intelligence));
	}
	return FText::FromString("");
}

enum ESlateVisibility UToolTip::GetIntelligenceVisibility()
{
	if (ItemToolTipInfo.Intelligence > 0)
	{
		return ESlateVisibility::SelfHitTestInvisible;
	}
	return ESlateVisibility::Hidden;
}

FText UToolTip::GetUseText()
{
	if (ItemToolTipInfo.Type != E_ItemType::IT_Consumable) { return FText::FromString(""); }
	if (ItemToolTipInfo.Duration < 1.0) { return FText::FromString("Restores " + FString::FromInt(ItemToolTipInfo.Health) + " Health"); }
	return FText::FromString("Restores " + FString::FromInt(ItemToolTipInfo.Health) + " Health over " + FString::FromInt(ItemToolTipInfo.Duration) + " seconds");
}

enum ESlateVisibility UToolTip::GetUseVisibility()
{
	return ItemToolTipInfo.Type != E_ItemType::IT_Consumable ? ESlateVisibility::Hidden : ESlateVisibility::SelfHitTestInvisible;
}

FText UToolTip::GetDescriptionText()
{
	if (ItemToolTipInfo.Description.IsEmpty()) { return FText::FromString(""); }

	return FText::FromString("'" + ItemToolTipInfo.Description.ToString() + "'");
}

enum ESlateVisibility UToolTip::GetDescriptionVisibility()
{
	return ItemToolTipInfo.Description.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible;

}

FText UToolTip::GetStackSizeText()
{
	if (!ItemToolTipInfo.bStackable)
	{
		return FText::FromString("");
	}
	return FText::FromString("Max Stack: " + FString::FromInt(ItemToolTipInfo.StackSize));

}

enum ESlateVisibility UToolTip::GetStackSizeVisibility()
{
	return ItemToolTipInfo.bStackable ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed;
}

bool UToolTip::Initialize()
{
	UE_LOG(LogTemp, Warning, TEXT("ToolTip Init"));
	return Super::Initialize();

}

void UToolTip::NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation)
{
	Super::NativeOnDragDetected(InGeometry, InMouseEvent, OutOperation);
	FVector2D WindowOffset = InGeometry.AbsoluteToLocal(InMouseEvent.GetScreenSpacePosition());
	UDragWidget* DragWidget = Cast<UDragWidget>(UWidgetBlueprintLibrary::CreateDragDropOperation(UDragWidget::StaticClass()));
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

void UToolTip::NativeConstruct()
{

	Super::NativeConstruct();
	ItemName->TextDelegate.BindUFunction(this, "GetNameText");
	ItemName->ColorAndOpacityDelegate.BindUFunction(this, "GetBorderColour");
	Type->TextDelegate.BindUFunction(this, "GetTypeText");
	Damage->TextDelegate.BindUFunction(this, "GetDamageText");
	Damage->VisibilityDelegate.BindUFunction(this, "GetDamageVisibility");
	Armour->TextDelegate.BindUFunction(this, "GetArmourText");
	Armour->VisibilityDelegate.BindUFunction(this, "GetArmourVisibility");
	Strength->TextDelegate.BindUFunction(this, "GetStrengthText");
	Strength->VisibilityDelegate.BindUFunction(this, "GetStrengthVisibility");
	Dexterity->TextDelegate.BindUFunction(this, "GetDexterityText");
	Dexterity->VisibilityDelegate.BindUFunction(this, "GetDexterityVisibility");
	Intelligence->TextDelegate.BindUFunction(this, "GetIntelligenceText");
	Intelligence->VisibilityDelegate.BindUFunction(this, "GetIntelligenceVisibility");
	Use->TextDelegate.BindUFunction(this, "GetUseText");
	Use->VisibilityDelegate.BindUFunction(this, "GetUseVisibility");
	Description->TextDelegate.BindUFunction(this, "GetDescriptionText");
	Description->VisibilityDelegate.BindUFunction(this, "GetDescriptionVisibility");
	StackSize->TextDelegate.BindUFunction(this, "GetStackSizeText");
	StackSize->VisibilityDelegate.BindUFunction(this, "GetStackSizeVisibility");

}

void UToolTip::NativeOnInitialized()
{

	Super::NativeOnInitialized();


}

void UToolTip::NativePreConstruct()
{
	
	
	Super::NativePreConstruct();
	
}
