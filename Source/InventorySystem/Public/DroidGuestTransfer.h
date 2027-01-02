#pragma once

#include "CoreMinimal.h"
#include "DroidSquad.h"
#include "DroidGuestTransfer.generated.h"

// A transfer remains reserved until its returned state has been durably recorded.
USTRUCT()
struct INVENTORYSYSTEM_API FDroidGuestTransfer
{
	GENERATED_BODY()
	UPROPERTY() FGuid TransferId;
	UPROPERTY() FGuid ProfileId;
	UPROPERTY() FGuid GuestDroidId;
	UPROPERTY() int32 Slot = INDEX_NONE;
	UPROPERTY() FGeneratedDroidSave Parked;
};

USTRUCT()
struct INVENTORYSYSTEM_API FDroidReturnReceipt
{
	GENERATED_BODY()
	UPROPERTY() FGuid TransferId;
	UPROPERTY() FGuid ProfileId;
	UPROPERTY() FGeneratedDroidSave Returned;
	UPROPERTY() FGuid CampaignId;
};

USTRUCT()
struct INVENTORYSYSTEM_API FDroidCancellationReceipt
{
	GENERATED_BODY()
	UPROPERTY() FGuid CampaignId;
	UPROPERTY() FGuid ProfileId;
	UPROPERTY() FGuid TransferId;
	UPROPERTY() FGuid DroidId;
};

// These operations prepare copies only; the caller must durably commit all affected
// campaign/profile records before replacing live state or acknowledging a transfer.
class INVENTORYSYSTEM_API FDroidGuestTransferRules
{
public:
	static bool ContainsDemolitionCharge(const FGeneratedDroidSave& Droid);
	static bool ValidateDroid(const FGeneratedDroidSave& Droid, const class UItemCatalog& Catalog,
		TSet<FGuid>& ItemIds, FString& Error);
	static bool ValidateLedger(const TArray<FGeneratedDroidSave>& Active, const TArray<FDroidGuestTransfer>& Transfers,
		const TArray<FDroidReturnReceipt>& Receipts, const TArray<F_InventoryItem>& WorldItems,
		const class UItemCatalog& Catalog, FString& Error);
	static bool PrepareImport(const TArray<FGeneratedDroidSave>& Active, const TArray<FDroidGuestTransfer>& Transfers,
		const TArray<FDroidReturnReceipt>& Receipts, const TArray<F_InventoryItem>& WorldItems,
		const FGeneratedDroidSave& Guest, const FString& GuestCatalogHash, const FGuid& ProfileId, const FGuid& TransferId, int32 Slot,
		const class UItemCatalog& Catalog, TArray<FGeneratedDroidSave>& OutActive,
		TArray<FDroidGuestTransfer>& OutTransfers, FString& Error);
	static bool PrepareReturn(const TArray<FGeneratedDroidSave>& Active, const TArray<FDroidGuestTransfer>& Transfers,
		const TArray<FDroidReturnReceipt>& Receipts, const TArray<F_InventoryItem>& WorldItems,
		const class UItemCatalog& Catalog, const FGuid& TransferId,
		TArray<FGeneratedDroidSave>& OutActive, TArray<FDroidGuestTransfer>& OutTransfers,
		TArray<FDroidReturnReceipt>& OutReceipts, FDroidReturnReceipt& OutReceipt, FString& Error);
};
