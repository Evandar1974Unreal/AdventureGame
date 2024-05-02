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

	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UCanvasPanel* CanvasPanel;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UBorder* OuterBorder;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class USizeBox* InventorySizeBox;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UVerticalBox* VerticalBox;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UBorder* TitleBorder;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UHorizontalBox* TitleBox;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UTextBlock* Title;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UButton* CloseButton;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UTextBlock* CloseButtonText;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class USpacer* TopSpacer;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class USizeBox* InventorySize;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UScrollBox* ScrollBox;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	UUniformGridPanel* InventoryGridPanel;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class USizeBox* GoldSizeBox;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UCanvasPanel* GoldCanvasPanel;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UTextBlock* GoldText;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UImage* GoldImage;


	class AAdventureGamePlayerController* ControllerReference;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory")
	ESlateVisibility InventoryVisable = ESlateVisibility::Hidden;
	FVector2D InventoryOffset;
	bool bIsWindowLocked;

	UFUNCTION(BlueprintCallable)
	void OnClickedCloseButton();
	UFUNCTION(BlueprintCallable)
	FText GetCurrencyText();
	UFUNCTION(BlueprintCallable)
	ESlateVisibility GetInventoryVisibility();


protected:
	void NativeConstruct() override;


	void NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation) override;


	bool NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;


	FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;


	void NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;


	void NativeOnMouseLeave(const FPointerEvent& InMouseEvent) override;


	void NativeOnDragCancelled(const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;

};
