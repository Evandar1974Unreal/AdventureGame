#include "GeneratedCampaign.h"
#include "Misc/AutomationTest.h"
#include "Kismet/GameplayStatics.h"

#if WITH_DEV_AUTOMATION_TESTS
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
