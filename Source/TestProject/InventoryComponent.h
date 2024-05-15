// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "InventorySystem/Public/GlobalValues.h"
#include "Components/ActorComponent.h"
#include "InventoryComponent.generated.h"


UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class TESTPROJECT_API UInventoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	// Sets default values for this component's properties
	UInventoryComponent();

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

	bool InitInventory(int32 InventorySize);
	F_InventoryItem GetInventoryItem(int32 Index);
	bool SetInventoryItem(int32 Index, F_InventoryItem Item);
	bool ClearInventoryItem(int32 Index);
	void GetEmptyInventorySpace(int32& Index, bool& bFound);
	int32 GetInventoryItemCount();
	bool IncreaseInventorySize(int32 Amount);
	bool DecreaseInventorySize(int32 Amount);
	bool LoadInventoryItems(TArray<F_InventoryItem> InventoryItems, int32 InventorySize);
	void GetInventoryItems(TArray<F_InventoryItem>& InventoryItems);

	bool ItemIsValid(F_InventoryItem Item);

	//inventory
};
