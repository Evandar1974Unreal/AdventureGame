#include "GeneratedCampaign.h"
#include "DroidInstructions.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDroidSquadSaveTest, "Adventure.Squad.Persistence",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FDroidSquadSaveTest::RunTest(const FString& Parameters)
{
	UGeneratedCampaignSave* Save = NewObject<UGeneratedCampaignSave>();
	Save->Schema = 3; Save->Sequence = 1; Save->Inventory.SetNum(64);
	Save->LayoutHash = TEXT("1234567890123456789012345678901234567890");
	Save->PlayerTransform = FTransform(FVector(0, 0, 90));
	UItemCatalog* Catalog = UItemCatalog::CreateDefault(Save);
	Save->ItemCatalogHash = Catalog->Fingerprint();
	FString Error;
	for (int32 Slot = 0; Slot < 4; ++Slot)
	{
		FGeneratedDroidSave State;
		State.DroidId = FGuid(1, 2, 3, Slot + 1); State.Slot = Slot;
		State.Health = Slot == 3 ? 0 : 100 - Slot * 10;
		State.Transform = FTransform(FVector(Slot * 140, 0, 90));
		State.Inventory.SetNum(64); State.Equipment.SetNum(int32(E_EquipmentSlot::ES_TotalCount));
		if (!TestTrue(TEXT("Roll unique processor"), UItemisationLibrary::RollItem(Catalog, TEXT("Internal.0"), Slot + 100, 1, E_Quality::Q_Common, State.Equipment[int32(E_EquipmentSlot::ES_Accessory)], Error))) { AddError(Error); return false; }
		if (!TestTrue(TEXT("Set program"), UDroidInstructions::SetProgram(State.Equipment[int32(E_EquipmentSlot::ES_Accessory)], UDroidInstructions::StarterProgram(), Error))) { AddError(Error); return false; }
		Save->Squad.Add(State);
	}
	F_InventoryItem Last;
	if (!TestTrue(TEXT("Roll last-slot item"), UItemisationLibrary::RollItem(Catalog, TEXT("Weapon.Pistol"), 909, 6, E_Quality::Q_Common, Last, Error))) { AddError(Error); return false; }
	Last.Instance.Ammo = 2; Save->Squad[1].Inventory[63] = Last;
	Save->Squad[1].Energy = 23; Save->Squad[1].ReloadWait = .5f; Save->Squad[1].Hold = true;
	if (!TestTrue(TEXT("Seal squad checkpoint"), Save->Seal(Error)) || !TestTrue(TEXT("Validate squad checkpoint"), Save->Validate(Error))) { AddError(Error); return false; }
	TArray<uint8> Bytes;
	TestTrue(TEXT("Serialize squad"), UGameplayStatics::SaveGameToMemory(Save, Bytes));
	UGeneratedCampaignSave* Loaded = Cast<UGeneratedCampaignSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
	if (!TestNotNull(TEXT("Load squad"), Loaded) || !TestTrue(TEXT("Validate loaded squad"), Loaded->Validate(Error))) { AddError(Error); return false; }
	TestEqual(TEXT("Four droids"), Loaded->Squad.Num(), 4);
	TestEqual(TEXT("Disabled member retained"), Loaded->Squad[3].Health, 0.f);
	TestEqual(TEXT("Last bag slot ammunition retained"), Loaded->Squad[1].Inventory[63].Instance.Ammo, 2);
	TestEqual(TEXT("Energy retained"), Loaded->Squad[1].Energy, 23.f);
	TestTrue(TEXT("Hold retained"), Loaded->Squad[1].Hold);
	TestEqual(TEXT("Exact program retained"), Loaded->Squad[1].Equipment[int32(E_EquipmentSlot::ES_Accessory)].Instance.Program.Rules.Num(), 2);
	Loaded->Squad[2].Inventory[0] = Loaded->Squad[1].Inventory[63]; Loaded->Seal(Error);
	TestFalse(TEXT("Duplicate instance across droids rejected"), Loaded->Validate(Error));
	Loaded->Squad[2].Inventory[0] = F_InventoryItem();
	Loaded->Squad[2].DroidId = Loaded->Squad[1].DroidId; Loaded->Seal(Error);
	TestFalse(TEXT("Duplicate droid identity rejected"), Loaded->Validate(Error));
	Loaded->Squad[2].DroidId = FGuid(1, 2, 3, 3);
	Loaded->ControlledSlot = 3; Loaded->Seal(Error);
	TestFalse(TEXT("Disabled controlled member rejected"), Loaded->Validate(Error));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDroidLegacyDigestTest, "Adventure.Squad.LegacyDigest",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FDroidLegacyDigestTest::RunTest(const FString& Parameters)
{
	UGeneratedCampaignSave* Save = NewObject<UGeneratedCampaignSave>();
	Save->Schema = 2; Save->Sequence = 1; Save->Inventory.SetNum(64);
	Save->LayoutHash = TEXT("1234567890123456789012345678901234567890");
	Save->PlayerTransform = FTransform(FVector(0, 0, 90));
	UItemCatalog* Catalog = UItemCatalog::CreateDefault(Save); Save->ItemCatalogHash = Catalog->Fingerprint();
	FString Error;
	F_InventoryItem& Chip = Save->Equipment[int32(E_EquipmentSlot::ES_Accessory)];
	if (!TestTrue(TEXT("Roll processor"), UItemisationLibrary::RollItem(Catalog, TEXT("Internal.0"), 44, 1, E_Quality::Q_Common, Chip, Error))) { AddError(Error); return false; }
	Save->Seal(Error); const FString Original = Save->Checksum;
	Chip.Instance.Program = UDroidInstructions::StarterProgram();
	TestTrue(TEXT("Seal old projection"), Save->Seal(Error));
	TestEqual(TEXT("Schema two digest excludes additive program"), Save->Checksum, Original);
	TestTrue(TEXT("Old projection validates"), Save->Validate(Error));
	return true;
}
#endif
