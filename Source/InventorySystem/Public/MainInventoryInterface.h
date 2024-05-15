// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "MainInventoryInterface.generated.h"

// This class does not need to be modified.
UINTERFACE(MinimalAPI)
class UMainInventoryInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * 
 */
class INVENTORYSYSTEM_API IMainInventoryInterface
{
	GENERATED_BODY()
public:
	// Add interface functions to this class. This is the class that will be inherited to implement this interface.
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void GetContainerProperties(FName& Name, uint8& SlotsPerRow, bool& bIsStorageContainer, int32& InventorySize);
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void GetContainerInventory(class UBaseInventoryComponent*& InventoryComponent);
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void GetPlayersViewing(TArray<class APlayerState*>& PlayersViewing);
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	bool GetCanStoreItems();
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	bool ContainerLooted();
public:
};
