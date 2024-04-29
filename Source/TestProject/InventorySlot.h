// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Globals.h"
#include "Blueprint/UserWidget.h"
#include "InventorySlot.generated.h"

/**
 * 
 */
UCLASS()
class TESTPROJECT_API UInventorySlot : public UUserWidget
{
	GENERATED_BODY()

	UInventorySlot(const FObjectInitializer& ObjectInitializer);
public:
	UPROPERTY(Meta = (BindWidget))
	class UCanvasPanel* CanvasPanel;
	UPROPERTY(Meta = (BindWidget))
	class USizeBox* SizeBox;
	UPROPERTY(Meta = (BindWidget))
	class UOverlay* Overlay;
	UPROPERTY(Meta = (BindWidget))
	class UImage* Background;
	UPROPERTY(Meta = (BindWidget))
	class UBorder* BorderSlot;
	UPROPERTY(Meta = (BindWidget))
	class UButton* Button;
	UPROPERTY(Meta = (BindWidget))
	class UImage* Icon;
	UPROPERTY(Meta = (BindWidget))
	class UBorder* ItemBorder;
	UPROPERTY(Meta = (BindWidget))
	class UTextBlock* ItemCount;

	class AAdventureGamePlayerController* ControllerReference;

	UPROPERTY(BlueprintReadWrite,EditAnywhere)
	int32 Index;
	UPROPERTY(BlueprintReadWrite,EditAnywhere)
	class UTexture2D* BackgroundIcon;
	bool bIsHovered;
	bool bIsRightButtonDown;

	UPROPERTY(BlueprintReadWrite,EditAnywhere)
	F_ItemInformation ItemInformation;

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







	

protected:



	void NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;


	void NativeOnMouseLeave(const FPointerEvent& InMouseEvent) override;


	void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;


	void NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation) override;


	bool NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;


	FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;


	FReply NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;


	FReply NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;


	void NativeOnInitialized() override;

};
