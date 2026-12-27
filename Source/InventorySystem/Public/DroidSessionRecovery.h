#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Engine/EngineBaseTypes.h"
#include "DroidSessionRecovery.generated.h"

UCLASS()
class INVENTORYSYSTEM_API UDroidSessionRecovery : public UGameInstanceSubsystem
{
	GENERATED_BODY()
public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	void BeginJoin(const FString& SourceSlot);
	void BeginHost(const FString& SourceSlot);
	bool CanReturn(UWorld* World) const;
	bool RequestReturn(UWorld* World, const FString& Message, FString& Error);
	bool TakeFailure(UWorld* World, FString& OutMessage);
#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
	FGuid SmokeExportProfile;
	FGuid SmokeExportDroid;
	FGuid SmokeExportWeapon;
	FGuid SmokeExportChip;
#endif
private:
	void NetworkFailure(UWorld* World, class UNetDriver* Driver, ENetworkFailure::Type Type, const FString& Error);
	void TravelFailure(UWorld* World, ETravelFailure::Type Type, const FString& Error);
	void RecordFailure(UWorld* World, const FString& Error);
	bool ReturnToCampaign(float DeltaSeconds);
	FString Slot;
	FString Failure;
	TWeakObjectPtr<UWorld> FailedWorld;
	FTSTicker::FDelegateHandle RecoveryTicker;
	bool Armed = false;
	bool Returning = false;
};
