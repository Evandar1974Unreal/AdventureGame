// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "HotbarSlotWidget.h"
#include "HotbarWidget.generated.h"

/**
 * 
 */
UCLASS()
class INVENTORYSYSTEM_API UHotbarWidget : public UUserWidget
{
	GENERATED_BODY()
	public:
		UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
		class UCanvasPanel* CanvasPanel;
		UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
		class UBorder* Border;
		UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
		class UUniformGridPanel* UniformGridPanel;
		UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
		class UHotbarSlotWidget* HotbarSlot_0;
		UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
		class UHotbarSlotWidget* HotbarSlot_1;
		UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
		class UHotbarSlotWidget* HotbarSlot_2;
		UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
		class UHotbarSlotWidget* HotbarSlot_3;
		UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
		class UHotbarSlotWidget* HotbarSlot_4;
		UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
		class UHotbarSlotWidget* HotbarSlot_5;
		UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
		class UHotbarSlotWidget* HotbarSlot_6;
		UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
		class UHotbarSlotWidget* HotbarSlot_7;

		bool bIsHotbarlocked;
		class AMainGamePlayerController* ControllerReference;
		TArray<class UHotbarSlotWidget*> HotbarSlots;

		UHotbarWidget(const FObjectInitializer& ObjectInitializer);
protected:
	void NativeConstruct() override;


	void NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation) override;


	bool NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;


	FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

};
