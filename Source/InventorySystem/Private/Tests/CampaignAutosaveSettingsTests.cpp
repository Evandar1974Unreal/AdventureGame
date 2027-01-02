#if WITH_DEV_AUTOMATION_TESTS
#include "CampaignAutosaveSettings.h"
#include "Kismet/GameplayStatics.h"
#include "LevelRecipe.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCampaignAutosaveSettingsTest, "Adventure.Campaign.AutosaveSettings", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCampaignAutosaveSettingsTest::RunTest(const FString& Parameters)
{
	const FString Slot = TEXT("AutosaveSettingsTest_") + FGuid::NewGuid().ToString(EGuidFormats::Digits);
	ON_SCOPE_EXIT { UGameplayStatics::DeleteGameInSlot(Slot + TEXT(".A"), 0); UGameplayStatics::DeleteGameInSlot(Slot + TEXT(".B"), 0); };
	FCampaignAutosaveSettingsStore Store(Slot);
	int32 Minutes = 0;
	FString Error;
	TestFalse(TEXT("Cannot save before loading"), Store.Save(15, Error));
	if (!TestTrue(TEXT("Empty settings load"), Store.Load(Minutes, Error))) { AddError(Error); return false; }
	TestEqual(TEXT("Empty settings default to ten minutes"), Minutes, 10);
	TestFalse(TEXT("Unsupported interval rejected"), Store.Save(11, Error));
	TestFalse(TEXT("Invalid request creates no settings"), UGameplayStatics::DoesSaveGameExist(Slot + TEXT(".A"), 0));
	if (!TestTrue(TEXT("Persist fifteen minutes"), Store.Save(15, Error))) { AddError(Error); return false; }
	if (!TestTrue(TEXT("Persist thirty minutes"), Store.Save(30, Error))) { AddError(Error); return false; }
	FCampaignAutosaveSettingsStore Restarted(Slot);
	if (!TestTrue(TEXT("Reload persisted settings"), Restarted.Load(Minutes, Error))) { AddError(Error); return false; }
	TestEqual(TEXT("Newest verified interval restored"), Minutes, 30);
	if (!TestTrue(TEXT("Other session changes settings"), Restarted.Save(5, Error))) { AddError(Error); return false; }
	TestFalse(TEXT("Stale session cannot overwrite settings"), Store.Save(10, Error));
	TestTrue(TEXT("External change is reported"), Error.Contains(TEXT("changed externally")));
	FCampaignAutosaveSettingsStore Reader(Slot);
	if (!TestTrue(TEXT("Load other session's setting"), Reader.Load(Minutes, Error))) { AddError(Error); return false; }
	TestEqual(TEXT("Other session's setting preserved"), Minutes, 5);
	UCampaignAutosaveSettingsSave* Damaged = Cast<UCampaignAutosaveSettingsSave>(UGameplayStatics::LoadGameFromSlot(Slot + TEXT(".A"), 0));
	if (!TestNotNull(TEXT("Settings fixture"), Damaged)) { return false; }
	Damaged->Minutes = 15;
	if (!TestTrue(TEXT("Write corrupt fixture"), UGameplayStatics::SaveGameToSlot(Damaged, Slot + TEXT(".A"), 0))) { return false; }
	TestFalse(TEXT("Corrupt settings prevent write"), Reader.Save(10, Error));
	FCampaignAutosaveSettingsStore Corrupt(Slot);
	Minutes = 30;
	TestFalse(TEXT("Corrupt settings prevent load"), Corrupt.Load(Minutes, Error));
	TestEqual(TEXT("Failed load leaves caller interval unchanged"), Minutes, 30);
	TestTrue(TEXT("Corrupt file retained"), UGameplayStatics::DoesSaveGameExist(Slot + TEXT(".A"), 0));
	Damaged->Sequence = MAX_int32;
	Damaged->Checksum = FLevelArchitect::Digest(FString::Printf(TEXT("%d:%d:%d"), Damaged->Schema, Damaged->Sequence, Damaged->Minutes));
	if (!TestTrue(TEXT("Write exhausted sequence fixture"), UGameplayStatics::SaveGameToSlot(Damaged, Slot + TEXT(".A"), 0))) { return false; }
	FCampaignAutosaveSettingsStore Exhausted(Slot);
	if (!TestTrue(TEXT("Load maximum sequence"), Exhausted.Load(Minutes, Error))) { AddError(Error); return false; }
	TestFalse(TEXT("Sequence overflow rejected"), Exhausted.Save(10, Error));
	TestTrue(TEXT("Sequence exhaustion reported"), Error.Contains(TEXT("exhausted")));
	return true;
}
#endif
