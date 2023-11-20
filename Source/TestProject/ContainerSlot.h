// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Globals.h"
#include "Blueprint/UserWidget.h"
#include "ContainerSlot.generated.h"

/**
 * 
 */
UCLASS()
class TESTPROJECT_API UContainerSlot : public UUserWidget
{
	GENERATED_BODY()
	
public:
	UContainerSlot(const FObjectInitializer& ObjectInitializer);

	class UCanvasPanel* CanvasPanel;
	class USizeBox* SizeBox;
	class UOverlay* Overlay;
	class UImage* Background;
	class UBorderSlot* BorderSlot;
	class UButton* Button;
	class UImage* Icon;
	class UBorderSlot* ItemBorder;
	class UTextBlock* ItemCount;
	class UCanvasPanel* NameBox;
	class USizeBox* NameSizeBox;
	class UBorder* NameBorder;
	class UTextBlock* NameText;


	class APlayerController* ControllerReference;
	int32 Index;
	bool bIsStorageSlot;
	bool bIsHovered;
	bool bIsRightButtonDown;
	F_ItemInformation ItemInformation;

	ESlateVisibility GetBorderVisibility();
	FString GetAmmountText();
	FLinearColor* GetBorderColor();
	ESlateVisibility GetBackgroundVisibility();
	class UToolTip* GetToolTipWidget();
	FSlateBrush* GetIconBrush();


	void NativeConstruct() override;


protected:



	void NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;


	void NativeOnMouseLeave(const FPointerEvent& InMouseEvent) override;


	void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;


	void NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation) override;


	bool NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;


	FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;


	FReply NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;


	FReply NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
};
