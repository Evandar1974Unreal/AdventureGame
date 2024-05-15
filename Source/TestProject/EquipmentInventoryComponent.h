// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "InventorySystem/Public/GlobalValues.h"
#include "InventoryComponent.h"
#include "EquipmentInventoryComponent.generated.h"


UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class TESTPROJECT_API UEquipmentInventoryComponent : public UInventoryComponent
{
	GENERATED_BODY()

public:	
	// Sets default values for this component's properties
	UEquipmentInventoryComponent();

protected:
	// Called when the game starts
	virtual void BeginPlay() override;

	bool bLocalSuccess;
	int32 LocalIndex;
public:	
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	class AAdventureGameCharacter* DroidCharacter;
	class AWeaponActor* LocalWeapon;
	class UStaticMesh* LocalEquipmentMesh;
	F_EquipmentSockets sockets;

	UFUNCTION(BlueprintCallable)
	bool InitInventory(int32 InventorySize);
	void GetEmptyInventorySpace(int32& Index, bool& Success);
	bool SetInventoryItem(int32 Index, F_InventoryItem Item);
	bool ClearInventoryItem(int32 Index);
	bool LoadInventoryItems(TArray<F_InventoryItem> InventoryItems, int32 InventorySize);
	void UpdateEquipedMeshes(int32 index);
	void UpdateWeaponMeshes(class AWeaponActor* Weapon, class UStaticMesh* EquipmentMesh);

		
public:
	

	
	void Server_InitInventory_Implementation(int32 InventorySize) override;


	bool Server_InitInventory_Validate(int32 InventorySize) override;

};
