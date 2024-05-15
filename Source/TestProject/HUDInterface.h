// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "InventorySystem/Public/GlobalValues.h"
#include "HUDInterface.generated.h"

// This class does not need to be modified.
UINTERFACE(MinimalAPI, Blueprintable)
class UHUDInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * 
 */
class TESTPROJECT_API IHUDInterface
{
	GENERATED_BODY()

	// Add interface functions to this class. This is the class that will be inherited to implement this interface.
public:
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void UICloseInventory();
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void UICloseEquipment();
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void UICloseContainer();
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void UISetIsMouseOverUI(bool IsMouseOverUI);
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void UIGetPlayerStats(int32& Gold, int32&  Damage, int32& Armour, int32& Strength, int32& Dexterity, int32& Inteligence, int32& InventorySize);
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void UIGetIsShiftKeyDown(bool& IsShiftKeyDown);
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void UIEquipInventoryItem(int32 FromSlot, int32 ToSlot);
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void UIUnequipInventoryItem(int32 FromSlot, int32 ToSlot);
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void UISplitInventoryItem(int32 FromSlot, int32 ToSlot, int32 Amount);
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void UIMoveInventoryItem(int32 FromSlot, int32 ToSlot);
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void UISplitContainerItem(int32 FromSlot, int32 ToSlot, int32 Amount);
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void UIMoveContainerItem(int32 FromSlot, int32 ToSlot);
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void UITakeContainerItem(int32 FromSlot, int32 ToSlot);
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void UIDepositContainerItem(int32 FromSlot, int32 ToSlot);
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void UISplitItemFromInventory(int32 FromSlot, int32 ToSlot, int32 Amount);
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void UISplitItemFromContainer(int32 FromSlot, int32 ToSlot, int32 Amount);
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void UIUseInventoryItem(int32 Slot);
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void UIUseContainerItem(int32 Slot);
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void UIMoveHotbarItem(int32 FromSlot, int32 ToSlot, bool bIsDraggedFromInventory, bool bIsDraggedFromHotbar);
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void UIDropInventoryItem(int32 Slot);
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void UIClearHotbarItem(int32 Slot);
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void UIEquipFromContainer(int32 FromSlot, int32 ToSlot);
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void UIUnEquipToContainer(int32 FromSlot, int32 ToSlot);
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void UIGetToolTipInfo(FName ItemID, F_InventoryItem& InventoryItem);
};
