// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Globals.h"
#include "ToolTip.generated.h"

/**
 *
 */
UCLASS(BlueprintType, Blueprintable)
class TESTPROJECT_API UToolTip : public UUserWidget
{
	GENERATED_BODY()

public:
	UToolTip(const FObjectInitializer& ObjectInitializer);

	

	UPROPERTY(Meta = (BindWidget))
	class UCanvasPanel* CanvasPanel;
	UPROPERTY(Meta = (BindWidget))
	class UOverlay* Overlay;
	UPROPERTY(Meta = (BindWidget))
	class UImage* Background;
	UPROPERTY(Meta = (BindWidget))
	class USizeBox* SizeBox = nullptr;
	UPROPERTY(Meta = (BindWidget))
	class UVerticalBox* VerticalBox = nullptr;
	UPROPERTY(Meta = (BindWidget))
	class UTextBlock* ItemName = nullptr;
	UPROPERTY(Meta = (BindWidget))
	class UTextBlock* Type = nullptr;
	UPROPERTY(Meta = (BindWidget))
	class UTextBlock* Damage = nullptr;
	UPROPERTY(Meta = (BindWidget))
	class UTextBlock* Armour = nullptr;
	UPROPERTY(Meta = (BindWidget))
	class UTextBlock* Strength = nullptr;
	UPROPERTY(Meta = (BindWidget))
	class UTextBlock* Dexterity = nullptr;
	UPROPERTY(Meta = (BindWidget))
	class UTextBlock* Intelligence = nullptr;
	UPROPERTY(Meta = (BindWidget))
	class UTextBlock* Use = nullptr;
	UPROPERTY(Meta = (BindWidget))
	class UTextBlock* Description = nullptr;
	UPROPERTY(Meta = (BindWidget))
	class UTextBlock* StackSize = nullptr;
	UPROPERTY(BlueprintReadWrite,VisibleAnywhere)
	F_ToolTipInfo ItemToolTipInfo;

	enum ESlateVisibility GetBorderVisibility();
	FLinearColor GetBorderColor();
	FText GetNameText();
	FText GetTypeText();
	enum ESlateVisibility GetVisibility();
	FText GetDamageText();
	enum ESlateVisibility GetDamageVisibility();
	FText GetArmourText();
	enum ESlateVisibility GetArmourVisibility();
	FText GetStrengthText();
	enum ESlateVisibility GetStrengthVisibility();
	FText GetDexterityText();
	enum ESlateVisibility GetDexterityVisibility();
	FText GetIntelligenceText();
	enum ESlateVisibility GetIntelligenceVisibility();
	FText GetUseText();
	enum ESlateVisibility GetUseVisibility();
	FText GetDescriptionText();
	enum ESlateVisibility GetDescriptionVisibility();
	FText GetStackSizeText();
	enum ESlateVisibility GetStackSizeVisibility();





	bool Initialize() override;


	void NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation) override;


	void NativeConstruct() override;


	void NativeOnInitialized() override;

protected:
	void NativePreConstruct() override;

};
