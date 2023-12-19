// Fill out your copyright notice in the Description page of Project Settings.


#include "InteractiveText.h"
#include "Components/TextBlock.h"

UInteractiveText::UInteractiveText(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{

}

ESlateVisibility UInteractiveText::GetVisibility() const
{
	return Visibility;
}

void UInteractiveText::NativeConstruct()
{
	Super::NativeConstruct();
	
}
