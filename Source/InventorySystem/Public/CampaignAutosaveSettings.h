#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "CampaignAutosaveSettings.generated.h"

UCLASS()
class INVENTORYSYSTEM_API UCampaignAutosaveSettingsSave : public USaveGame
{
	GENERATED_BODY()
public:
	UPROPERTY() int32 Schema = 1;
	UPROPERTY() int32 Sequence = 0;
	UPROPERTY() int32 Minutes = 10;
	UPROPERTY() FString Checksum;
};

struct INVENTORYSYSTEM_API FCampaignAutosaveSettingsStore
{
	explicit FCampaignAutosaveSettingsStore(const FString& InSlot = TEXT("Adventure.Settings.Autosave")) : Slot(InSlot) {}
	bool Load(int32& Minutes, FString& Error);
	bool Save(int32 Minutes, FString& Error);

private:
	FString Slot;
	FString Observed[2];
	bool Initialized = false;
};
