// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "InventorySystem/Public/GlobalValues.h"
#include "Blueprint/UserWidget.h"
#include "ToolTip.h"
#include "HotbarSlot.generated.h"

/**
 * 
 */
UCLASS()
class TESTPROJECT_API UHotbarSlot : public UUserWidget
{
	GENERATED_BODY()
public:
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UCanvasPanel* CanvasPanel;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class USizeBox* SizeBox;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UOverlay* Overlay;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UBorder* Border;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UButton* Button;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UImage* Icon;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UBorder* ItemBorder;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UTextBlock* Number;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UserInterface")
	TSubclassOf<UToolTip> ToolTipWidgetStyle;


	UHotbarSlot(const FObjectInitializer& ObjectInitializer);

	UPROPERTY(EditAnywhere,BlueprintReadWrite)
	F_ItemInformation ItemInformation;
	UPROPERTY(EditAnywhere,BlueprintReadWrite)
	int32 HotbarNumber;
	UPROPERTY(EditAnywhere,BlueprintReadWrite)
	UTexture2D* BackgroundIcon;

	UFUNCTION(BlueprintCallable)
	FText GetNumberText();
	UFUNCTION(BlueprintCallable)
	UWidget* GetToolTipWidget();
	UFUNCTION(BlueprintCallable)
	FSlateBrush GetIconBrush();

	class AAdventureGamePlayerController* ControllerReference;

protected:
	void NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation) override;


	bool NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;


	FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;


	void NativeConstruct() override;

};
