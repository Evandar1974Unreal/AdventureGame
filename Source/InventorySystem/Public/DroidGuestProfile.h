#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "DroidGuestTransfer.h"
#include "DroidGuestProfile.generated.h"

// A profile remains locked while a transfer outcome is unresolved.
UCLASS()
class INVENTORYSYSTEM_API UGeneratedDroidProfile : public USaveGame
{
	GENERATED_BODY()
public:
	UPROPERTY() int32 Version = 1;
	UPROPERTY() int32 Sequence = 1;
	UPROPERTY() FGuid ProfileId;
	UPROPERTY() FString ItemCatalogHash;
	UPROPERTY() FGeneratedDroidSave Droid;
	UPROPERTY() FGuid PendingTransfer;
	UPROPERTY() TArray<FGuid> AppliedTransfers;
	UPROPERTY() FString Checksum;
	UPROPERTY() bool DispatchPrepared = false;
	UPROPERTY() FGuid BoundCampaignId;

	bool Seal(FString& Error);
	bool Validate(FString& Error);
	bool LockForTransfer(const FGuid& TransferId, FString& Error);
	bool PrepareDispatch(FString& Error);
	bool PrepareBoundDispatch(const FGuid& CampaignId, FString& Error);
	bool ApplyReturn(const FDroidReturnReceipt& Receipt, FString& Error);
	bool CompleteLocalExport(const FDroidReturnReceipt& Receipt, FString& Error);
	bool RetireLocalExport(const FDroidCancellationReceipt& Receipt, FString& Error);
	bool ApplyCancellation(const FDroidCancellationReceipt& Receipt, FString& Error);
	bool CancelRejectedTransfer(const FGuid& TransferId, FString& Error);
};

// Callers prepare a copy and retain the prior profile until Write succeeds.
struct INVENTORYSYSTEM_API FDroidGuestProfileStore
{
	static bool Load(const FGuid& ProfileId, UGeneratedDroidProfile*& OutProfile, FString& Error);
	static bool Write(UGeneratedDroidProfile* Candidate, int32 ExpectedSequence, const FString& ExpectedChecksum, FString& Error);
};
