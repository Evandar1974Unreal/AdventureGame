// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GlobalValues.h"
#include "BaseInventoryComponent.h"
#include "CharacterInventoryComponent.generated.h"


UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class INVENTORYSYSTEM_API UCharacterInventoryComponent : public UBaseInventoryComponent
{
	GENERATED_BODY()

public:	
	// Sets default values for this component's properties
	UCharacterInventoryComponent();

protected:
	// Called when the game starts
	virtual void BeginPlay() override;

	bool bLocalSuccess;
	int32 LocalIndex;
public:	
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	class AMainGameCharacter* DroidCharacter;
	class ABaseWeaponActor* LocalWeapon;
	class UStaticMesh* LocalEquipmentMesh;
	F_EquipmentSockets sockets;

	UFUNCTION(BlueprintCallable)
	bool InitInventory(int32 InventorySize) override;
	void GetEmptyInventorySpace(int32& Index, bool& Success) override;
	bool SetInventoryItem(int32 Index, F_InventoryItem Item) override;
	bool ClearInventoryItem(int32 Index) override;
	bool LoadInventoryItems(TArray<F_InventoryItem> InventoryItems, int32 InventorySize) override;
	void UpdateEquipedMeshes(int32 index);
	void UpdateWeaponMeshes(class ABaseWeaponActor* Weapon, class UStaticMesh* EquipmentMesh);

		
public:
	

	
	void Server_InitInventory_Implementation(int32 InventorySize) override;


	bool Server_InitInventory_Validate(int32 InventorySize) override;

};
