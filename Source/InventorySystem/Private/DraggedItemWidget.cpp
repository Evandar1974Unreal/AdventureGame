// Fill out your copyright notice in the Description page of Project Settings.


#include "DraggedItemWidget.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"

UDraggedItemWidget::UDraggedItemWidget(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{

}

FText UDraggedItemWidget::GetAmountText()
{
	return DraggedItemInformation.Amount <= 1 ? FText::FromString("") : FText::FromString(FString::FromInt(DraggedItemInformation.Amount));
}

FLinearColor UDraggedItemWidget::GetBorderColor()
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



void UDraggedItemWidget::NativeConstruct()
{
	Super::NativeConstruct();
	Border->BrushColorDelegate.BindUFunction(this, "GetBorderColor");
	Border->SynchronizeProperties();
	AmountText->TextDelegate.BindUFunction(this, "GetAmountText");
	AmountText->SynchronizeProperties();

}
