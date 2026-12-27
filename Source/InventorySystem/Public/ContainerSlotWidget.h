// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GlobalValues.h"
#include "Blueprint/UserWidget.h"
#include "DraggedItemWidget.h"
#include "ItemToolTip.h"
#include "ContainerSlotWidget.generated.h"

/**
 *
 */
UCLASS()
class INVENTORYSYSTEM_API UContainerSlotWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UContainerSlotWidget(const FObjectInitializer& ObjectInitializer);

	UPROPERTY(Meta = (BindWidget))
	class UCanvasPanel* CanvasPanel;
	UPROPERTY(Meta = (BindWidget))
	class UHorizontalBox* HorizontalBox;
	UPROPERTY(Meta = (BindWidget))
	class UCanvasPanel* IconBox;
	UPROPERTY(Meta = (BindWidget))
	class USizeBox* SizeBox;
	UPROPERTY(Meta = (BindWidget))
	class UBorder* Border;
	UPROPERTY(Meta = (BindWidget))
	class UImage* Icon;
	UPROPERTY(Meta = (BindWidget))
	class USizeBox* ItemSizeBox;
	UPROPERTY(Meta = (BindWidget))
	class UBorder* ItemBorder;
	UPROPERTY(Meta = (BindWidget))
	class UTextBlock* ItemCount;
	UPROPERTY(Meta = (BindWidget))
	class UCanvasPanel* NameBox;
	UPROPERTY(Meta = (BindWidget))
	class USizeBox* NameSizeBox;
	UPROPERTY(Meta = (BindWidget))
	class UBorder* NameBorder;
	UPROPERTY(Meta = (BindWidget))
	class UTextBlock* NameText;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UserInterface")
	TSubclassOf<UDraggedItemWidget> DragWidgetStyle;

	class APlayerController* ControllerReference;
	int32 Index;
	bool bIsStorageSlot = true;
	bool bIsHovered = false;
	bool bIsRightButtonDown = false;
	F_ItemInformation ItemInformation = F_ItemInformation();
	UPROPERTY() F_InventoryItem DisplayedChestSource;


	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	class UTexture2D* BackgroundIcon;
	UFUNCTION(BlueprintCallable)
	ESlateVisibility GetBorderVisibility();
	UFUNCTION(BlueprintCallable)
	FString GetAmmountText();
	UFUNCTION()
	FText GetAmountDisplayText();
	UFUNCTION(BlueprintCallable)
	FLinearColor GetBorderColor();
	UFUNCTION(BlueprintCallable)
	ESlateVisibility GetNameVisibility();
	UFUNCTION(BlueprintCallable)
	FText GetNameText();
	UFUNCTION(BlueprintCallable)
	class UItemToolTip* GetToolTipWidget();
	UFUNCTION(BlueprintCallable)
	FSlateBrush GetIconBrush();



	

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UserInterface")
	TSubclassOf<UItemToolTip> ToolTipWidgetStyle;


	
protected:

	void NativeConstruct() override;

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
