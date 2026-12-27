#include "GeneratedCampaign.h"
#include "BaseInventoryComponent.h"
#include "CharacterInventoryComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBackpackTest, "Adventure.Itemisation.Backpacks",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBackpackTest::RunTest(const FString& Parameters)
{
	UItemCatalog* Catalog = UItemCatalog::CreateDefault(GetTransientPackage());
	UItemCatalog* Legacy = UItemCatalog::CreateLegacyDefault(GetTransientPackage());
	UItemCatalog* Version2 = UItemCatalog::CreateVersion2Default(GetTransientPackage());
	FString Error;
	TestEqual(TEXT("Original catalog projection"), Legacy->Definitions.Num(), 237);
	TestEqual(TEXT("Version-2 catalog projection"), Version2->Definitions.Num(), 241);
	TestNotEqual(TEXT("Power catalog explicitly differs from version 2"), Catalog->Fingerprint(), Version2->Fingerprint());
	TestTrue(TEXT("Original catalog accepted explicitly"), Catalog->AcceptsFingerprint(Legacy->Fingerprint()));
	TestTrue(TEXT("Version-2 catalog accepted explicitly"), Catalog->AcceptsFingerprint(Version2->Fingerprint()));
	TestFalse(TEXT("Unknown catalog rejected"), Catalog->AcceptsFingerprint(TEXT("unknown")));
	F_InventoryItem OldWeapon;
	if (!UItemisationLibrary::RollItem(Legacy, TEXT("Weapon.Pistol"), 4242, 6, E_Quality::Q_Rare, OldWeapon, Error)) { AddError(Error); return false; }
	OldWeapon.Instance.Ammo = 2; OldWeapon.Instance.Reserve = 7;
	TestTrue(TEXT("Original exact roll and spent ammunition accepted"), UItemisationLibrary::ValidateItem(OldWeapon, *Catalog, Error));
	F_InventoryItem Version2Weapon;
	if (!UItemisationLibrary::RollItem(Version2, TEXT("Weapon.Pistol"), 4242, 6, E_Quality::Q_Rare, Version2Weapon, Error)) { AddError(Error); return false; }
	Version2Weapon.Instance.Ammo = 1; Version2Weapon.Instance.Reserve = 3;
	TestTrue(TEXT("Version-2 exact roll and spent ammunition accepted"), UItemisationLibrary::ValidateItem(Version2Weapon, *Catalog, Error));
	TestEqual(TEXT("Version-2 validation preserves ammunition"), Version2Weapon.Instance.Ammo, 1);
	UItemCatalog* Changed = DuplicateObject<UItemCatalog>(Catalog, GetTransientPackage());
	Changed->Definitions[0].Damage += 1;
	TestFalse(TEXT("Changed catalog cannot claim original compatibility"), Changed->AcceptsFingerprint(Legacy->Fingerprint()));
	TestFalse(TEXT("Changed catalog cannot claim version-2 compatibility"), Changed->AcceptsFingerprint(Version2->Fingerprint()));

	TSet<FName> LootPacks;
	FLevelRecipe LootRecipe; LootRecipe.Mission = 12; LootRecipe.Base = 11;
	for (int32 Placement = 0; Placement < 512 && LootPacks.Num() < 4; ++Placement)
	{
		F_InventoryItem Loot;
		if (!UItemisationLibrary::RollLoot(Catalog, LootRecipe, Placement, Loot, Error)) { AddError(Error); return false; }
		if (UItemisationLibrary::BackpackCapacity(Loot) > 0) { LootPacks.Add(Loot.ID); }
	}
	TestEqual(TEXT("Every pack is obtainable through real loot selection"), LootPacks.Num(), 4);
	UItemEquipmentComponent* Gear = NewObject<UItemEquipmentComponent>();
	UBaseInventoryComponent* Bag = NewObject<UBaseInventoryComponent>(); Bag->InitInventory(64);
	TestEqual(TEXT("Unupgraded baseline preserved"), UItemisationLibrary::BagCapacity(Gear->Equipment), 64);
	F_InventoryItem Packs[4];
	for (int32 Pack = 0; Pack < 4; ++Pack)
	{
		if (!UItemisationLibrary::RollItem(Catalog, FName(*FString::Printf(TEXT("Backpack.%d"), Pack)), 100 + Pack, 1 + Pack * 8, E_Quality::Q_Common, Packs[Pack], Error)) { AddError(Error); return false; }
		TestEqual(TEXT("Exact backpack capacity"), UItemisationLibrary::BackpackCapacity(Packs[Pack]), 80 + 16 * Pack);
		TestTrue(TEXT("Pack validates"), UItemisationLibrary::ValidateItem(Packs[Pack], *Catalog, Error));
		TestTrue(TEXT("Capacity tooltip"), UItemisationLibrary::DescribeItem(Packs[Pack]).ToString().Contains(FString::Printf(TEXT("%d bag slots"), 80 + 16 * Pack)));
		TestFalse(TEXT("Packs do not stack"), UItemisationLibrary::CanStack(Packs[Pack], Packs[Pack]));
		Bag->SetInventoryItem(0, Packs[Pack]);
		TestTrue(TEXT("Equip backpack upgrade"), Gear->EquipFromBag(Bag, 0));
		TestEqual(TEXT("Bag grows to exact pack capacity"), Bag->Inventory.Num(), 80 + 16 * Pack);
		TestEqual(TEXT("Exact equipped pack identity"), Gear->Equipment[25].Instance.Identity, Packs[Pack].Instance.Identity);
		if (Pack > 0) { TestEqual(TEXT("Previous pack retained in source slot"), Bag->Inventory[0].Instance.Identity, Packs[Pack - 1].Instance.Identity); }
	}
	Bag->SetInventoryItem(127, OldWeapon);
	Bag->SetInventoryItem(0, Packs[0]);
	TestFalse(TEXT("Occupied tail rejects downgrade"), Gear->EquipFromBag(Bag, 0));
	TestEqual(TEXT("Rejected downgrade preserves capacity"), Bag->Inventory.Num(), 128);
	TestEqual(TEXT("Rejected downgrade preserves equipped identity"), Gear->Equipment[25].Instance.Identity, Packs[3].Instance.Identity);
	TestEqual(TEXT("Rejected downgrade preserves source"), Bag->Inventory[0].Instance.Identity, Packs[0].Instance.Identity);
	TestEqual(TEXT("Rejected downgrade preserves last-slot ammunition"), Bag->Inventory[127].Instance.Ammo, 2);
	TestFalse(TEXT("Occupied tail rejects unequip"), Gear->UnequipToBagSlot(Bag, 25, 1));
	Bag->ClearInventoryItem(127);
	TestFalse(TEXT("Pack cannot be unequipped into a removed tail slot"), Gear->UnequipToBagSlot(Bag, 25, 127));
	TestTrue(TEXT("Safe downgrade succeeds"), Gear->EquipFromBag(Bag, 0));
	TestEqual(TEXT("Downgraded capacity"), Bag->Inventory.Num(), 80);
	TestEqual(TEXT("Old larger pack retained"), Bag->Inventory[0].Instance.Identity, Packs[3].Instance.Identity);
	TestTrue(TEXT("Safe unequip into retained slot"), Gear->UnequipToBagSlot(Bag, 25, 1));
	TestEqual(TEXT("Removing backpack restores baseline"), Bag->Inventory.Num(), 64);
	TestEqual(TEXT("Removed exact pack retained"), Bag->Inventory[1].Instance.Identity, Packs[0].Instance.Identity);
	Bag->SetInventoryItem(2, Packs[3]); Gear->EquipFromBag(Bag, 2);
	Bag->SetInventoryItem(127, Packs[0]);
	TestFalse(TEXT("Removing pack rejects occupied tail even with retained destination"), Gear->UnequipToBagSlot(Bag, 25, 3));
	TestFalse(TEXT("Tail-sourced downgrade cannot discard displaced larger pack"), Gear->EquipFromBag(Bag, 127));
	Bag->ClearInventoryItem(0); Bag->ClearInventoryItem(1); Bag->SetInventoryItem(127, OldWeapon);
	F_InventoryItem Forged = Packs[3]; Forged.ID = TEXT("Backpack.99");
	TestFalse(TEXT("Forged capacity definition rejected"), UItemisationLibrary::ValidateItem(Forged, *Catalog, Error));

	UGeneratedCampaignSave* Save = NewObject<UGeneratedCampaignSave>();
	Save->Schema = 5; Save->Sequence = 1; Save->CampaignId = FGuid(9, 8, 7, 6);
	Save->LayoutHash = TEXT("1234567890123456789012345678901234567890");
	Save->ItemCatalogHash = Catalog->Fingerprint();
	Save->Inventory = Bag->Inventory; Save->Equipment = Gear->Equipment;
	for (int32 Slot = 0; Slot < 4; ++Slot)
	{
		FGeneratedDroidSave State; State.Slot = Slot; State.DroidId = FGuid(5, 6, 7, Slot + 1);
		State.Equipment.SetNum(26);
		State.Equipment[25] = Packs[(Slot + 3) % 4];
		State.Inventory.SetNum(UItemisationLibrary::BagCapacity(State.Equipment));
		if (Slot == 0) { State.Inventory[127] = OldWeapon; }
		State.Energy = 23 + Slot; Save->Squad.Add(State);
	}
	if (!TestTrue(TEXT("Seal variable-capacity checkpoint"), Save->Seal(Error)) || !TestTrue(TEXT("Validate all four pack capacities"), Save->Validate(Error))) { AddError(Error); return false; }
	TArray<uint8> Bytes; TestTrue(TEXT("Serialize expanded squad"), UGameplayStatics::SaveGameToMemory(Save, Bytes));
	UGeneratedCampaignSave* Loaded = Cast<UGeneratedCampaignSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
	if (!TestNotNull(TEXT("Load expanded squad"), Loaded) || !TestTrue(TEXT("Validate loaded expanded squad"), Loaded->Validate(Error))) { AddError(Error); return false; }
	TestEqual(TEXT("Last upgraded bag slot exact identity"), Loaded->Squad[0].Inventory[127].Instance.Identity, OldWeapon.Instance.Identity);
	TestEqual(TEXT("Last upgraded bag slot exact ammo"), Loaded->Squad[0].Inventory[127].Instance.Ammo, 2);
	TestEqual(TEXT("Restore exact energy"), Loaded->Squad[0].Energy, 23.f);
	Loaded->Squad[1].Inventory.SetNum(128); Loaded->Seal(Error);
	TestFalse(TEXT("Capacity inconsistent with equipped backpack rejected"), Loaded->Validate(Error));

	UGeneratedCampaignSave* OldSave = NewObject<UGeneratedCampaignSave>();
	OldSave->Schema = 2; OldSave->Sequence = 1; OldSave->Inventory.SetNum(64);
	OldSave->Equipment[21] = OldWeapon; OldSave->ItemCatalogHash = Legacy->Fingerprint(); OldSave->LayoutHash = Save->LayoutHash;
	TestTrue(TEXT("Seal original catalog checkpoint"), OldSave->Seal(Error));
	TestTrue(TEXT("Original checkpoint retains hash and exact item under new catalog"), OldSave->Validate(Error));
	TestEqual(TEXT("Old hash never rewritten during validation"), OldSave->ItemCatalogHash, Legacy->Fingerprint());
	UCharacterInventoryComponent* PrefixBag = NewObject<UCharacterInventoryComponent>(); PrefixBag->InitInventory(2);
	UItemEquipmentComponent* PrefixGear = NewObject<UItemEquipmentComponent>(); PrefixGear->BindEquipmentInventory(PrefixBag);
	PrefixBag->SetInventoryItem(26, OldWeapon);
	TestTrue(TEXT("Legacy prefix normal equip remains supported"), PrefixGear->EquipFromBag(PrefixBag, 26));
	TestEqual(TEXT("Normal equipment does not resize legacy bag"), PrefixBag->Inventory.Num(), 28);
	return !HasAnyErrors();
}
#endif
