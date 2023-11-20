// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Globals.h"
#include "Blueprint/UserWidget.h"
#include "HotbarSlot.generated.h"

/**
 * 
 */
UCLASS()
class TESTPROJECT_API UHotbarSlot : public UUserWidget
{
	GENERATED_BODY()
public:
	class UCanvasPanel* CanvasPanel;
	class USizeBox* SizeBox;
	class UOverlay* Overlay;
	class UBorder* Border;
	class UButton* Button;
	class UImage* Icon;
	class UBorder* ItemBorder;
	class UTextBlock* ItemCount;

	UHotbarSlot(const FObjectInitializer& ObjectInitializer);

	F_ItemInformation ItemInformation;
	int32 HotbarNumber;
	UTexture2D* BackgroundIcon;


	FString GetAmmountText();
	UWidget* GetToolTipWidget();
	FSlateBrush* GetIconBrush();

protected:
	void NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation) override;


	bool NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;


	FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

};
