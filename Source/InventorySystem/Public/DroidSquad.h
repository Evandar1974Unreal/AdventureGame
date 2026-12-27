#pragma once

#include "CoreMinimal.h"
#include "GlobalValues.h"
#include "LevelRecipe.h"
#include "DroidSquad.generated.h"

// Persistent state contains no controllers, navigation paths or other transient AI state.
USTRUCT()
struct INVENTORYSYSTEM_API FGeneratedDroidSave
{
	GENERATED_BODY()
	UPROPERTY() FGuid DroidId;
	UPROPERTY() int32 Slot = 0;
	UPROPERTY() float Health = 100;
	UPROPERTY() FTransform Transform;
	UPROPERTY() TArray<F_InventoryItem> Inventory;
	UPROPERTY() TArray<F_InventoryItem> Equipment;
	UPROPERTY() float Energy = 100;
	UPROPERTY() float AttackWait = 0;
	UPROPERTY() float ReloadWait = 0;
	UPROPERTY() bool Hold = false;
	UPROPERTY() bool Rally = false;
	UPROPERTY() TArray<F_InventoryItem> PowerEquipment;
};

USTRUCT()
struct INVENTORYSYSTEM_API FGeneratedWorldDescriptor
{
	GENERATED_BODY()
	UPROPERTY() int32 Protocol = 3;
	UPROPERTY() int32 Epoch = 0;
	UPROPERTY() FLevelRecipe Recipe;
	UPROPERTY() FString LayoutHash;
	UPROPERTY() FString ItemCatalogHash;
	UPROPERTY() TObjectPtr<class AGeneratedLevel> StructuralLevel;
	UPROPERTY() FGuid CampaignId;

	bool Validate(const ULevelModuleCatalog& Catalog, const FString& ExpectedItems, FLevelLayout& Layout, FString& Error) const;
};
