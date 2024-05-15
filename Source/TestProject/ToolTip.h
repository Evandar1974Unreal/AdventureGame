// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "InventorySystem/Public/GlobalValues.h"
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

	UFUNCTION()
	enum ESlateVisibility GetBorderVisibility();
	UFUNCTION()
	FLinearColor GetBorderColor();
	UFUNCTION()
	FText GetNameText();
	UFUNCTION()
	FText GetTypeText();

	enum ESlateVisibility GetVisibility();
	UFUNCTION()
	FText GetDamageText();
	UFUNCTION()
	enum ESlateVisibility GetDamageVisibility();
	UFUNCTION()
	FText GetArmourText();
	UFUNCTION()
	enum ESlateVisibility GetArmourVisibility();
	UFUNCTION()
	FText GetStrengthText();
	UFUNCTION()
	enum ESlateVisibility GetStrengthVisibility();
	UFUNCTION()
	FText GetDexterityText();
	UFUNCTION()
	enum ESlateVisibility GetDexterityVisibility();
	UFUNCTION()
	FText GetIntelligenceText();
	UFUNCTION()
	enum ESlateVisibility GetIntelligenceVisibility();
	UFUNCTION()
	FText GetUseText();
	UFUNCTION()
	enum ESlateVisibility GetUseVisibility();
	UFUNCTION()
	FText GetDescriptionText();
	UFUNCTION()
	enum ESlateVisibility GetDescriptionVisibility();
	UFUNCTION()
	FText GetStackSizeText();
	UFUNCTION()
	enum ESlateVisibility GetStackSizeVisibility();





	bool Initialize() override;


	void NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation) override;


	void NativeConstruct() override;


	void NativeOnInitialized() override;

protected:
	void NativePreConstruct() override;

};
