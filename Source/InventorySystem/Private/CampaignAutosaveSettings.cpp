#include "CampaignAutosaveSettings.h"
#include "Kismet/GameplayStatics.h"
#include "LevelRecipe.h"

namespace
{
	bool ValidMinutes(int32 Minutes)
	{
		return Minutes == 5 || Minutes == 10 || Minutes == 15 || Minutes == 30;
	}

	FString SettingsChecksum(const UCampaignAutosaveSettingsSave& Save)
	{
		return FLevelArchitect::Digest(FString::Printf(TEXT("%d:%d:%d"), Save.Schema, Save.Sequence, Save.Minutes));
	}

	bool ReadSettings(const FString& Base, UCampaignAutosaveSettingsSave* (&Saves)[2], FString (&Observed)[2], FString& Error)
	{
		for (int32 Index = 0; Index < 2; ++Index)
		{
			Saves[Index] = nullptr;
			Observed[Index].Empty();
			const FString Name = Base + (Index == 0 ? TEXT(".A") : TEXT(".B"));
			if (!UGameplayStatics::DoesSaveGameExist(Name, 0)) { continue; }
			UCampaignAutosaveSettingsSave* Save = Cast<UCampaignAutosaveSettingsSave>(UGameplayStatics::LoadGameFromSlot(Name, 0));
			if (!Save || Save->Schema != 1 || Save->Sequence < 1 || !ValidMinutes(Save->Minutes) || Save->Checksum != SettingsChecksum(*Save))
			{ Error = TEXT("Autosave settings are damaged or unsupported; settings were not overwritten."); return false; }
			Saves[Index] = Save;
			Observed[Index] = FString::Printf(TEXT("%d:%s"), Save->Sequence, *Save->Checksum);
		}
		if (Saves[0] && Saves[1] && Saves[0]->Sequence == Saves[1]->Sequence)
		{ Error = TEXT("Autosave settings generations conflict; settings were not overwritten."); return false; }
		return true;
	}
}

bool FCampaignAutosaveSettingsStore::Load(int32& Minutes, FString& Error)
{
	Initialized = false;
	Error.Empty();
	UCampaignAutosaveSettingsSave* Saves[2];
	FString Current[2];
	if (!ReadSettings(Slot, Saves, Current, Error)) { return false; }
	const UCampaignAutosaveSettingsSave* Latest = !Saves[0] ? Saves[1] : !Saves[1] || Saves[0]->Sequence > Saves[1]->Sequence ? Saves[0] : Saves[1];
	Minutes = Latest ? Latest->Minutes : 10;
	Observed[0] = Current[0]; Observed[1] = Current[1];
	Initialized = true;
	return true;
}

bool FCampaignAutosaveSettingsStore::Save(int32 Minutes, FString& Error)
{
	Error.Empty();
	if (!Initialized) { Error = TEXT("Autosave settings could not be loaded; restart after resolving the settings error."); return false; }
	if (!ValidMinutes(Minutes)) { Error = TEXT("Unsupported autosave interval."); return false; }
	UCampaignAutosaveSettingsSave* Saves[2];
	FString Current[2];
	if (!ReadSettings(Slot, Saves, Current, Error)) { return false; }
	if (Current[0] != Observed[0] || Current[1] != Observed[1])
	{ Error = TEXT("Autosave settings changed externally; restart before changing the interval."); return false; }
	const int32 Sequence = FMath::Max(Saves[0] ? Saves[0]->Sequence : 0, Saves[1] ? Saves[1]->Sequence : 0);
	if (Sequence == MAX_int32) { Error = TEXT("Autosave settings sequence is exhausted."); return false; }
	const int32 Target = !Saves[0] ? 0 : !Saves[1] ? 1 : Saves[0]->Sequence < Saves[1]->Sequence ? 0 : 1;
	UCampaignAutosaveSettingsSave* NewSave = NewObject<UCampaignAutosaveSettingsSave>();
	NewSave->Sequence = Sequence + 1;
	NewSave->Minutes = Minutes;
	NewSave->Checksum = SettingsChecksum(*NewSave);
	const FString Name = Slot + (Target == 0 ? TEXT(".A") : TEXT(".B"));
	if (!UGameplayStatics::SaveGameToSlot(NewSave, Name, 0))
	{ Error = TEXT("Could not write autosave settings; the interval was not changed."); return false; }
	UCampaignAutosaveSettingsSave* Verified = Cast<UCampaignAutosaveSettingsSave>(UGameplayStatics::LoadGameFromSlot(Name, 0));
	if (!Verified || Verified->Schema != NewSave->Schema || Verified->Sequence != NewSave->Sequence || Verified->Minutes != Minutes || Verified->Checksum != NewSave->Checksum || Verified->Checksum != SettingsChecksum(*Verified))
	{ Initialized = false; Error = TEXT("Could not verify autosave settings; the interval was not changed."); return false; }
	Observed[Target] = FString::Printf(TEXT("%d:%s"), Verified->Sequence, *Verified->Checksum);
	return true;
}
