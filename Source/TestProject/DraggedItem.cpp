// Fill out your copyright notice in the Description page of Project Settings.


#include "DraggedItem.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"

UDraggedItem::UDraggedItem(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{

}

FText UDraggedItem::GetAmountText()
{
	return DraggedItemInformation.Amount <= 1 ? FText::FromString("") : FText::FromString(FString::FromInt(DraggedItemInformation.Amount));
}

FLinearColor UDraggedItem::GetBorderColor()
{
	LocalQualityColours = F_QualityColours();
	switch (DraggedItemInformation.Quality)
	{
	case E_Quality::Q_Poor:
		LocalColour = LocalQualityColours.poor;
		break;
	case E_Quality::Q_Common:
		LocalColour = LocalQualityColours.Common;
		break;
	case E_Quality::Q_Uncommon:
		LocalColour = LocalQualityColours.Uncommon;
		break;
	case E_Quality::Q_Rare:
		LocalColour = LocalQualityColours.Rare;
		break;
	case E_Quality::Q_Epic:
		LocalColour = LocalQualityColours.Epic;
		break;
	case E_Quality::Q_Legendary:
		LocalColour = LocalQualityColours.Legendary;
		break;
	default:
		LocalColour = LocalQualityColours.poor;
		break;

	}
	return LocalColour;

}



void UDraggedItem::NativeConstruct()
{
	Super::NativeConstruct();
	//Border->BrushColorDelegate.BindUFunction(this, "GetBorderColor");
	//Border->SynchronizeProperties();
	//AmountText->TextDelegate.BindUFunction(this, "GetAmountText");
	//AmountText->SynchronizeProperties();

}
