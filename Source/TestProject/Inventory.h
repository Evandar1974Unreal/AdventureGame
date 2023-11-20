// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/UniformGridPanel.h"
#include "Inventory.generated.h"

/**
 *
 */
UCLASS()
class TESTPROJECT_API UInventory : public UUserWidget
{
	GENERATED_BODY()
public:
	UInventory(const FObjectInitializer& ObjectInitializer);

	class UCanvasPanel* CanvasPanel;
	class UBorder* OuterBorder;
	class USizeBox* InventorySizeBox;
	class UVerticalBox* VerticalBox;
	class UBorder* TitleBorder;
	class UHorizontalBox* TitleBox;
	class UTextBlock* Title;
	class UButton* CloseButton;
	class UTextBlock* CloseButtonText;
	class USpacer* TopSpacer;
	class USizeBox* InventorySize;
	class UScrollBox* ScrollBox;
	UUniformGridPanel* InventoryGridPanel;
	class USpacer* BottomSpacer;
	class USizeBox* GoldSizeBox;
	class UCanvasPanel* GoldCanvasPanel;
	class UTextBlock* GoldText;
	class UImage* GoldImage;


	FString GetCurrencyText();
protected:
	void NativeConstruct() override;


	void NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation) override;


	bool NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;


	FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;


	void NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;


	void NativeOnMouseLeave(const FPointerEvent& InMouseEvent) override;

};
