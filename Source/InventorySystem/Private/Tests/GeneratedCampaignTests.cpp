#include "GeneratedCampaign.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "Kismet/GameplayStatics.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFreshCampaignSlotTest, "Adventure.Campaign.FreshSlot",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FFreshCampaignSlotTest::RunTest(const FString& Parameters)
{
	const FString Slot = TEXT("FreshCampaignTest_") + FGuid::NewGuid().ToString(EGuidFormats::Digits);
	ON_SCOPE_EXIT
	{
		UGameplayStatics::DeleteGameInSlot(Slot + TEXT(".A"), 0);
		UGameplayStatics::DeleteGameInSlot(Slot + TEXT(".B"), 0);
		UGameplayStatics::DeleteGameInSlot(Slot + TEXT(".Manual10.B"), 0);
		UGameplayStatics::DeleteGameInSlot(Slot + TEXT(".Auto03.A"), 0);
	};
	FString Error;
	TestFalse(TEXT("Explicit slot required"), AGeneratedCampaignGameMode::ValidateFreshCampaignSlot(TEXT(""), Error));
	TestFalse(TEXT("Invalid slot rejected"), AGeneratedCampaignGameMode::ValidateFreshCampaignSlot(TEXT("bad/slot"), Error));
	TestFalse(TEXT("Oversized slot rejected"), AGeneratedCampaignGameMode::ValidateFreshCampaignSlot(FString::ChrN(81, TEXT('x')), Error));
	TestTrue(TEXT("Unused slot accepted"), AGeneratedCampaignGameMode::ValidateFreshCampaignSlot(Slot, Error));
	TestTrue(TEXT("Successful validation clears previous error"), Error.IsEmpty());
	UGeneratedCampaignSave* Existing = NewObject<UGeneratedCampaignSave>();
	if (!TestTrue(TEXT("Create existing A checkpoint"), UGameplayStatics::SaveGameToSlot(Existing, Slot + TEXT(".A"), 0))) { return false; }
	TestFalse(TEXT("Existing A checkpoint rejected"), AGeneratedCampaignGameMode::ValidateFreshCampaignSlot(Slot, Error));
	TestTrue(TEXT("Existing A preserved"), UGameplayStatics::DoesSaveGameExist(Slot + TEXT(".A"), 0));
	if (!TestTrue(TEXT("Remove test A checkpoint"), UGameplayStatics::DeleteGameInSlot(Slot + TEXT(".A"), 0))) { return false; }
	if (!TestTrue(TEXT("Create existing B checkpoint"), UGameplayStatics::SaveGameToSlot(Existing, Slot + TEXT(".B"), 0))) { return false; }
	TestFalse(TEXT("Existing B checkpoint rejected"), AGeneratedCampaignGameMode::ValidateFreshCampaignSlot(Slot, Error));
	TestTrue(TEXT("Existing B preserved"), UGameplayStatics::DoesSaveGameExist(Slot + TEXT(".B"), 0));
	if (!TestTrue(TEXT("Remove test B checkpoint"), UGameplayStatics::DeleteGameInSlot(Slot + TEXT(".B"), 0))) { return false; }
	if (!TestTrue(TEXT("Create orphaned manual save"), UGameplayStatics::SaveGameToSlot(Existing, Slot + TEXT(".Manual10.B"), 0))) { return false; }
	TestFalse(TEXT("Orphaned manual save rejects fresh campaign"), AGeneratedCampaignGameMode::ValidateFreshCampaignSlot(Slot, Error));
	TestTrue(TEXT("Orphaned manual save preserved"), UGameplayStatics::DoesSaveGameExist(Slot + TEXT(".Manual10.B"), 0));
	if (!TestTrue(TEXT("Remove manual fixture"), UGameplayStatics::DeleteGameInSlot(Slot + TEXT(".Manual10.B"), 0))) { return false; }
	if (!TestTrue(TEXT("Create orphaned autosave"), UGameplayStatics::SaveGameToSlot(Existing, Slot + TEXT(".Auto03.A"), 0))) { return false; }
	TestFalse(TEXT("Orphaned autosave rejects fresh campaign"), AGeneratedCampaignGameMode::ValidateFreshCampaignSlot(Slot, Error));
	TestTrue(TEXT("Orphaned autosave preserved"), UGameplayStatics::DoesSaveGameExist(Slot + TEXT(".Auto03.A"), 0));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGeneratedSaveTest, "Adventure.LevelGenerator.CampaignSave",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FGeneratedSaveTest::RunTest(const FString& Parameters)
{
	UGeneratedCampaignSave* Save = NewObject<UGeneratedCampaignSave>();
	Save->Schema = 2;
	Save->Sequence = 1;
	Save->ItemCatalogHash = UItemCatalog::CreateDefault(Save)->Fingerprint();
	Save->LayoutHash = TEXT("1234567890123456789012345678901234567890");
	Save->Inventory.SetNum(64);
	Save->PlayerTransform = FTransform(FVector(0, 0, 90));
	FString Error;
	if (!TestTrue(TEXT("Seal supported save"), Save->Seal(Error))) { AddError(Error); return false; }
	if (!TestTrue(TEXT("Valid sealed save"), Save->Validate(Error))) { AddError(Error); }
	TArray<uint8> Memory;
	TestTrue(TEXT("Serialize full state"), UGameplayStatics::SaveGameToMemory(Save, Memory));
	UGeneratedCampaignSave* Loaded = Cast<UGeneratedCampaignSave>(UGameplayStatics::LoadGameFromMemory(Memory));
	if (!TestNotNull(TEXT("Typed round trip"), Loaded)) { return false; }
	if (!TestTrue(TEXT("Round-trip checksum"), Loaded->Validate(Error))) { AddError(Error); }
	TestEqual(TEXT("Inventory shape retained"), Loaded->Inventory.Num(), 64);
	Loaded->Flags = 1;
	TestFalse(TEXT("Corrupt state rejected"), Loaded->Validate(Error));
	Save->Schema = 3;
	TestFalse(TEXT("Unsupported schema rejected"), Save->Validate(Error));
	Save->Schema = 1;
	FGeneratedEntitySave Entity;
	Save->Entities.Add(Entity); Save->Entities.Add(Entity);
	TestTrue(TEXT("Can serialize duplicate fixture"), Save->Seal(Error));
	TestFalse(TEXT("Duplicate stable entity rejected"), Save->Validate(Error));
	return true;
}
#endif
