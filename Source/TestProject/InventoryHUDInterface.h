// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "InventorySystem/Public/GlobalValues.h"
#include "InventoryHUDInterface.generated.h"

// This class does not need to be modified.
UINTERFACE(MinimalAPI)
class UInventoryHUDInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * 
 */
class TESTPROJECT_API IInventoryHUDInterface
{
	GENERATED_BODY()

	// Add interface functions to this class. This is the class that will be inherited to implement this interface.
public:
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void UI_CloseInventory();
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void UI_CloseEquipment();
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void UI_CloseContainer();
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void UI_SetIsMouseOverUI(bool bIsMouseOverUI);
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void UI_GetPlayerStats(int32& Gold, int32& Damage, int32& Armour, int32& Strength, int32& Dexterity, int32& Intelligence, int32& InvemtorySize);
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void UI_GetIsShiftKeyDown(bool& bIsShiftKeyDown);
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void UI_EquipInventoryItem(int32 FromIndex, int32 ToIndex);
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void UI_UnequipInventoryItem(int32 FromIndex, int32 ToIndex);
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void UI_SplitInventoryItem(int32 FromIndex, int32 ToIndex, int32 Amount);
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void UI_MoveInventoryItem(int32 FromIndex, int32 ToIndex);
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void UI_SplitContainerItem(int32 FromIndex, int32 ToIndex, int32 Amount);
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void UI_MoveContainerItem(int32 FromIndex, int32 ToIndex);
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void UI_TakeContainerItem(int32 FromIndex, int32 ToIndex);
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void UI_DepositContainerItem(int32 FromIndex, int32 ToIndex);
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void UI_SplitItemFromInventory(int32 FromIndex, int32 ToIndex, int32 Amount);
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void UI_SplitItemFromContainer(int32 FromIndex, int32 ToIndex, int32 Amount);
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void UI_UseInventoryItem(int32 Index);
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void UI_UseContainerItem(int32 Index);
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void UI_MoveHotbarItem(int32 FromIndex, int32 ToIndex, bool bIsDragedFromInventory, bool bIsDraggedFromHotbar);
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void UI_DropInventoryItem(int32 Index);
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void UI_ClearHotbarItem(int32 Index);
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void UI_UnequipToContainer(int32 FromIndex, int32 ToIndex);
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void UI_EquipFromContainer(int32 FromIndex, int32 ToIndex);
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void UI_GetToolTipInfo(FName ItemID, F_InventoryItem InventoryItem);

};
