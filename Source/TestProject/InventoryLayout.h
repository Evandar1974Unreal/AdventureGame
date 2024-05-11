// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "InventoryLayout.generated.h"

/**
 *
 */
UCLASS()
class TESTPROJECT_API UInventoryLayout : public UUserWidget
{
	GENERATED_BODY()

	UInventoryLayout(const FObjectInitializer& ObjectInitializer);

	
	bool OnDrop(FGeometry MyGeometry, FPointerEvent PointerEvent, UDragDropOperation* Operation);

public:
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UCanvasPanel* CanvasPanel;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UHotbar* Hotbar;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UInventory* Inventory;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UEquipment* Equipment;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UContainer* Container;

	TArray<class UInventorySlot*> InventorySlots;	




	

protected:
	void NativeConstruct() override;


	void NativeOnInitialized() override;


	bool NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;

};
