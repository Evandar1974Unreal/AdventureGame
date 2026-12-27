// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GlobalValues.h"
#include "Components/ActorComponent.h"
#include "BaseInventoryComponent.generated.h"


UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class INVENTORYSYSTEM_API UBaseInventoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	// Sets default values for this component's properties
	UBaseInventoryComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory")
	TArray<F_InventoryItem> Inventory;
protected:
	// Called when the game starts
	virtual void BeginPlay() override;



public:
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION(BlueprintCallable, Server, Reliable, WithValidation)
	void Server_InitInventory(int32 InventorySize);

	virtual bool InitInventory(int32 InventorySize);
	F_InventoryItem GetInventoryItem(int32 Index);
	virtual bool SetInventoryItem(int32 Index, F_InventoryItem Item);
	virtual bool ClearInventoryItem(int32 Index);
	virtual void GetEmptyInventorySpace(int32& Index, bool& bFound);
	int32 GetInventoryItemCount();
	bool IncreaseInventorySize(int32 Amount);
	bool DecreaseInventorySize(int32 Amount);
	virtual bool LoadInventoryItems(TArray<F_InventoryItem> InventoryItems, int32 InventorySize);
	void GetInventoryItems(TArray<F_InventoryItem>& InventoryItems);

	bool ItemIsValid(F_InventoryItem Item);

	//inventory
};
