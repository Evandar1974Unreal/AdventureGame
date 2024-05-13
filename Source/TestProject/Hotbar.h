// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "HotbarSlot.h"
#include "Hotbar.generated.h"

/**
 * 
 */
UCLASS()
class TESTPROJECT_API UHotbar : public UUserWidget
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
		class UHotbarSlot* HotbarSlot_0;
		UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
		class UHotbarSlot* HotbarSlot_1;
		UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
		class UHotbarSlot* HotbarSlot_2;
		UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
		class UHotbarSlot* HotbarSlot_3;
		UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
		class UHotbarSlot* HotbarSlot_4;
		UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
		class UHotbarSlot* HotbarSlot_5;
		UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
		class UHotbarSlot* HotbarSlot_6;
		UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
		class UHotbarSlot* HotbarSlot_7;

		bool bIsHotbarlocked;
		class AAdventureGamePlayerController* ControllerReference;
		TArray<class UHotbarSlot*> HotbarSlots;

		UHotbar(const FObjectInitializer& ObjectInitializer);
protected:
	void NativeConstruct() override;


	void NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation) override;


	bool NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;


	FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

};
