// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "InventoryLayoutWidget.generated.h"

/**
 *
 */
UCLASS()
class INVENTORYSYSTEM_API UInventoryLayoutWidget : public UUserWidget
{
	GENERATED_BODY()

	UInventoryLayoutWidget(const FObjectInitializer& ObjectInitializer);

	
	bool OnDrop(FGeometry MyGeometry, FPointerEvent PointerEvent, UDragDropOperation* Operation);

public:
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UCanvasPanel* CanvasPanel;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UHotbarWidget* Hotbar;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UInventoryWidget* Inventory;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UEquipmentWidget* Equipment;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UContainerWidget* Container;

	TArray<class UInventorySlotWidget*> InventorySlots;	




	

protected:
	void NativeConstruct() override;


	void NativeOnInitialized() override;


	bool NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;

};
