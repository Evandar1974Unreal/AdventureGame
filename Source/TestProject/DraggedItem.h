// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Globals.h"
#include "Blueprint/UserWidget.h"
#include "DraggedItem.generated.h"

/**
 * 
 */
UCLASS()
class TESTPROJECT_API UDraggedItem : public UUserWidget
{
	GENERATED_BODY()
public:
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UCanvasPanel* CanvasPanel;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class USizeBox* IconSizeBox;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UImage* Icon;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class USizeBox* SizeBox;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UBorder* Border;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UTextBlock* AmountText;

	FLinearColor LocalColour;
	F_QualityColours LocalQualityColours;

	F_ItemInformation DraggedItemInformation;
	int32 Amount;

	UFUNCTION(BlueprintCallable)
	FText GetAmountText();
	UFUNCTION(BlueprintCallable)
	FLinearColor GetBorderColor();

};
