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

	UPROPERTY(meta = (BindWidget))
	class UCanvasPanel* CanvasPanel;
	UPROPERTY(meta = (BindWidget))
	class UBorder* OuterBorder;
	UPROPERTY(meta = (BindWidget))
	class USizeBox* InventorySizeBox;
	UPROPERTY(meta = (BindWidget))
	class UVerticalBox* VerticalBox;
	UPROPERTY(meta = (BindWidget))
	class UBorder* TitleBorder;
	UPROPERTY(meta = (BindWidget))
	class UHorizontalBox* TitleBox;
	UPROPERTY(meta = (BindWidget))
	class UTextBlock* Title;
	UPROPERTY(meta = (BindWidget))
	class UButton* CloseButton;
	UPROPERTY(meta = (BindWidget))
	class UTextBlock* CloseButtonText;
	UPROPERTY(meta = (BindWidget))
	class USpacer* TopSpacer;
	UPROPERTY(meta = (BindWidget))
	class USizeBox* InventorySize;
	UPROPERTY(meta = (BindWidget))
	class UScrollBox* ScrollBox;
	UPROPERTY(meta = (BindWidget))
	UUniformGridPanel* InventoryGridPanel;
	UPROPERTY(meta = (BindWidget))
	class USpacer* BottomSpacer;
	UPROPERTY(meta = (BindWidget))
	class USizeBox* GoldSizeBox;
	UPROPERTY(meta = (BindWidget))
	class UCanvasPanel* GoldCanvasPanel;
	UPROPERTY(meta = (BindWidget))
	class UTextBlock* GoldText;
	UPROPERTY(meta = (BindWidget))
	class UImage* GoldImage;


	class APlayerController* ControllerReference;
	ESlateVisibility InventoryVisable;
	FVector2D InventoryOffset;
	bool bIsWindowLocked;

	void OnClickedCloseButton();

	FString GetCurrencyText();
protected:
	void NativeConstruct() override;


	void NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation) override;


	bool NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;


	FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;


	void NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;


	void NativeOnMouseLeave(const FPointerEvent& InMouseEvent) override;

};
