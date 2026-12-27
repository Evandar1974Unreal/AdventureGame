// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GlobalValues.h"
#include "Blueprint/UserWidget.h"
#include "MainGamePlayerController.h"
#include "ItemToolTip.h"
#include "Components/CanvasPanel.h"
#include "Components/SizeBox.h"
#include "Components/Widget.h"
#include "Input/Reply.h"
#include "DraggedItemWidget.h"
#include "InventorySlotWidget.generated.h"




/**
 * 
 */
UCLASS()
class INVENTORYSYSTEM_API UInventorySlotWidget : public UUserWidget
{
	GENERATED_BODY()

	UInventorySlotWidget(const FObjectInitializer& ObjectInitializer);
public:
	UPROPERTY(BlueprintReadWrite, Meta = (BindWidget))
	class UCanvasPanel* CanvasPanel;
	UPROPERTY(BlueprintReadWrite, Meta = (BindWidget))
	class USizeBox* SizeBox;
	UPROPERTY(BlueprintReadWrite, Meta = (BindWidget))
	class UOverlay* Overlay;
	UPROPERTY(BlueprintReadWrite, Meta = (BindWidget))
	class UImage* Background;
	UPROPERTY(BlueprintReadWrite, Meta = (BindWidget))
	class UBorder* BorderSlot;
	UPROPERTY(BlueprintReadWrite, Meta = (BindWidget))
	class UImage* Icon;
	UPROPERTY(BlueprintReadWrite, Meta = (BindWidget))
	class UBorder* ItemBorder;
	UPROPERTY(BlueprintReadWrite, Meta = (BindWidget))
	class UTextBlock* ItemCount;

	class APlayerController* ControllerReference;

	UPROPERTY(BlueprintReadWrite,EditAnywhere)
	int32 Index;
	UPROPERTY(BlueprintReadWrite,EditAnywhere)
	class UTexture2D* BackgroundIcon;
	bool bIsHovered;
	bool bIsRightButtonDown;

	UPROPERTY(BlueprintReadWrite,EditAnywhere)
	F_ItemInformation ItemInformation;
	UPROPERTY() F_InventoryItem DisplayedChestSource;

	UFUNCTION(BlueprintCallable)
	ESlateVisibility GetBorderVisibility();
	UFUNCTION(BlueprintCallable)
	FText GetAmmountText();
	UFUNCTION(BlueprintCallable)
	FLinearColor GetBorderColor();
	UFUNCTION(BlueprintCallable)
	ESlateVisibility GetBackgroundVisibility();
	UFUNCTION(BlueprintCallable)
	UUserWidget* GetToolTipWidget();
	UFUNCTION(BlueprintCallable)
	FSlateBrush GetIconBrush();


	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UserInterface")
	TSubclassOf<UDraggedItemWidget> DragWidgetStyle;

		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UserInterface")
	TSubclassOf<UItemToolTip> ToolTipWidgetStyle;

	FReply NativeOnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;

protected:
	friend class AGeneratedCampaignController;
	void NativeConstruct() override;
	

	void NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;


	void NativeOnMouseLeave(const FPointerEvent& InMouseEvent) override;


	void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;


	void NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation) override;


	bool NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;

	FReply NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	
	FReply NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;


	void NativeOnInitialized() override;

};
