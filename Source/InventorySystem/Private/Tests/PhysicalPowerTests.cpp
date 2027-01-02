#include "GeneratedCampaign.h"
#include "BaseInventoryComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
#include <limits>

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicalPowerTest, "Adventure.DroidPower.Physical",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPhysicalPowerTest::RunTest(const FString& Parameters)
{
	UItemEquipmentComponent* Items = NewObject<UItemEquipmentComponent>();
	UBaseInventoryComponent* Bag = NewObject<UBaseInventoryComponent>(); Bag->InitInventory(64);
	UItemCatalog* Catalog = UItemCatalog::CreateDefault(GetTransientPackage()); FString Error;
	TestEqual(TEXT("Expanded catalog retains all power models"), Catalog->Definitions.Num(), 330);
	TSet<FName> PowerLoot;
	FLevelRecipe LootRecipe; LootRecipe.Mission = 12; LootRecipe.Base = 11;
	for (int32 Placement = 0; Placement < 2048 && PowerLoot.Num() < 16; ++Placement)
	{
		F_InventoryItem Loot;
		if (!UItemisationLibrary::RollLoot(Catalog, LootRecipe, Placement, Loot, Error)) { AddError(Error); return false; }
		if (UItemisationLibrary::PowerKind(Loot) >= 0) { PowerLoot.Add(Loot.ID); }
	}
	TestEqual(TEXT("All sixteen power models obtainable through real loot selection"), PowerLoot.Num(), 16);
	if (!TestTrue(TEXT("Migrate legacy exact energy"), Items->InitializePower(1, 23, false))) { return false; }
	TestEqual(TEXT("Migration never refills energy"), Items->Energy, 23.f);
	TestEqual(TEXT("Migration grants no fuel"), Items->PowerEquipment[1].Instance.StoredFuel, 0.f);
	Items->TickPower(10); TestEqual(TEXT("No free charging without fuel"), Items->Energy, 23.f);
	Items->Supply(); TestEqual(TEXT("Supply no longer conjures battery energy"), Items->Energy, 23.f);
	F_InventoryItem External, Fuel, Battery;
	if (!UItemisationLibrary::RollItem(Catalog, TEXT("Power.ExternalBattery.0"), 2, 1, E_Quality::Q_Common, External, Error) ||
		!UItemisationLibrary::RollItem(Catalog, TEXT("Power.Fuel.0"), 3, 1, E_Quality::Q_Common, Fuel, Error) ||
		!UItemisationLibrary::RollItem(Catalog, TEXT("Power.Battery.1"), 4, 9, E_Quality::Q_Common, Battery, Error)) { AddError(Error); return false; }
	External.Instance.StoredEnergy = 50; Bag->SetInventoryItem(0, External);
	TestTrue(TEXT("Portable battery recharges droid"), Items->TransferBattery(Bag, 0, false));
	TestEqual(TEXT("Transferred charge"), Items->Energy, 73.f);
	TestEqual(TEXT("Spent external battery retained"), Bag->Inventory[0].Instance.StoredEnergy, 0.f);
	TestTrue(TEXT("Droid can charge portable battery"), Items->TransferBattery(Bag, 0, true));
	TestEqual(TEXT("Exact reverse transfer"), Items->Energy, 0.f);
	TestEqual(TEXT("Energy conserved"), Bag->Inventory[0].Instance.StoredEnergy, 73.f);
	TestTrue(TEXT("Spent external instance remains valid"), UItemisationLibrary::ValidateItem(Bag->Inventory[0], *Catalog, Error));
	Bag->SetInventoryItem(1, Fuel);
	TestTrue(TEXT("Load finite fuel"), Items->LoadFuel(Bag, 1));
	TestEqual(TEXT("Fuel canister emptied, not duplicated"), Bag->Inventory[1].Instance.StoredFuel, 0.f);
	Items->TickPower(2); TestEqual(TEXT("Generator rate"), Items->Energy, 10.f);
	TestEqual(TEXT("Fuel spent one-to-one"), Items->PowerEquipment[1].Instance.StoredFuel, 90.f);
	Items->TickPower(100); TestEqual(TEXT("Battery stops at full capacity"), Items->Energy, 100.f);
	TestEqual(TEXT("Generator uses only required fuel"), Items->PowerEquipment[1].Instance.StoredFuel, 0.f);
	Items->PowerEquipment[1].Instance.StoredFuel = 20; Items->TickPower(10);
	TestEqual(TEXT("Full battery burns no fuel"), Items->PowerEquipment[1].Instance.StoredFuel, 20.f);
	Items->ConsumeMovementPower(1000); TestEqual(TEXT("Movement spends charge"), Items->Energy, 99.f);
	Items->Equipment[0].ID = TEXT("BodyPart"); Items->ConsumeMovementPower(1000);
	TestTrue(TEXT("Equipped body parts increase action costs"), FMath::IsNearlyEqual(Items->Energy, 97.9f)); Items->Equipment[0] = F_InventoryItem();
	Battery.Instance.StoredEnergy = 12; Bag->SetInventoryItem(2, Battery);
	const float OldCharge = Items->Energy;
	TestTrue(TEXT("Battery replacement exact"), Items->ExchangePower(Bag, 2, 0));
	TestEqual(TEXT("Replacement never fills new battery"), Items->Energy, 12.f);
	TestEqual(TEXT("Old charge remains on removed physical battery"), Bag->Inventory[2].Instance.StoredEnergy, OldCharge);
	TestFalse(TEXT("Wrong power slot rejected"), Items->ExchangePower(Bag, 2, 1));
	TestEqual(TEXT("Wrong-slot rejection retains item"), Bag->Inventory[2].Instance.StoredEnergy, OldCharge);
	Bag->SetInventoryItem(3, Items->PowerEquipment[0]);
	TestFalse(TEXT("Duplicate installed exact power identity rejected"), Items->ExchangePower(Bag, 3, 0));
	TestEqual(TEXT("Duplicate rejection preserves charge"), Items->Energy, 12.f); Bag->ClearInventoryItem(3);
	TestTrue(TEXT("Spent battery validates"), UItemisationLibrary::ValidateItem(Items->PowerEquipment[0], *Catalog, Error));
	F_InventoryItem Forged = External; Forged.Instance.StoredEnergy = 1000;
	TestFalse(TEXT("Overcharged physical store rejected"), UItemisationLibrary::ValidateItem(Forged, *Catalog, Error));
	Items->ConsumeMovementPower(100000); TestEqual(TEXT("Power never negative"), Items->Energy, 0.f);
	Items->Energy = 97.9f; Items->PowerEquipment[1].Instance.StoredFuel = .003f; Items->SyncPower();
	const double FractionalTotal = double(Items->Energy) + Items->PowerEquipment[1].Instance.StoredFuel;
	Items->TickPower(1);
	TestTrue(TEXT("Fractional fuel charges without rounding overdraw"), Items->Energy > 97.9f && Items->PowerEquipment[1].Instance.StoredFuel >= 0);
	TestTrue(TEXT("Fractional charging conserves energy within float storage precision"), FMath::Abs(double(Items->Energy) + Items->PowerEquipment[1].Instance.StoredFuel - FractionalTotal) < .00001);

	UItemEquipmentComponent* Source = NewObject<UItemEquipmentComponent>();
	UItemEquipmentComponent* Target = NewObject<UItemEquipmentComponent>();
	if (!TestTrue(TEXT("Initialize source battery"), Source->InitializePower(500, 60, false)) ||
		!TestTrue(TEXT("Initialize target battery"), Target->InitializePower(501, 90, false))) { return false; }
	const FGuid SourceId = Source->PowerEquipment[0].Instance.Identity, TargetId = Target->PowerEquipment[0].Instance.Identity;
	float Transferred = 0;
	TestTrue(TEXT("Droid transfer limited by target capacity"), Source->TransferToDroid(Target, 25, Transferred));
	TestEqual(TEXT("Exact transferred energy"), Transferred, 10.f);
	TestEqual(TEXT("Source charge reduced"), Source->Energy, 50.f);
	TestEqual(TEXT("Target charge increased"), Target->Energy, 100.f);
	TestTrue(TEXT("Exact battery identities and stored charges retained"), Source->PowerEquipment[0].Instance.Identity == SourceId && Target->PowerEquipment[0].Instance.Identity == TargetId &&
		Source->PowerEquipment[0].Instance.StoredEnergy == 50 && Target->PowerEquipment[0].Instance.StoredEnergy == 100);
	TestFalse(TEXT("Full target rejected"), Source->TransferToDroid(Target, 25, Transferred));
	TestTrue(TEXT("Rejected transfer preserves charge"), Transferred == 0 && Source->Energy == 50 && Target->Energy == 100);
	TestFalse(TEXT("Self transfer rejected"), Source->TransferToDroid(Source, 25, Transferred));
	TestFalse(TEXT("Negative transfer rejected"), Source->TransferToDroid(Target, -1, Transferred));
	TestFalse(TEXT("Nonfinite request rejected"), Source->TransferToDroid(Target, std::numeric_limits<float>::infinity(), Transferred));
	Target->Energy = 101;
	TestFalse(TEXT("Overfull target rejected"), Source->TransferToDroid(Target, 25, Transferred));
	TestTrue(TEXT("Invalid target rejection retains source and target"), Source->Energy == 50 && Target->Energy == 101 && Transferred == 0);
	Target->Energy = 0; Target->SyncPower(); Source->Energy = 0; Source->SyncPower();
	TestFalse(TEXT("Empty source rejected"), Source->TransferToDroid(Target, 25, Transferred));
	TestTrue(TEXT("Empty-source rejection preserves both batteries"), Source->Energy == 0 && Target->Energy == 0 && Transferred == 0);
	Source->Energy = 40; Source->SyncPower(); Target->PowerEquipment[0].Instance.Identity = SourceId;
	TestFalse(TEXT("Duplicate battery identities rejected"), Source->TransferToDroid(Target, 25, Transferred));
	TestTrue(TEXT("Duplicate identity rejection preserves charge"), Source->Energy == 40 && Target->Energy == 0);
	Target->PowerEquipment[0].Instance.Identity = TargetId;
	Source->Energy = 96.45f; Target->Energy = 40.2f; Source->SyncPower(); Target->SyncPower();
	const double BeforeFractionalTransfer = double(Source->Energy) + double(Target->Energy);
	TestTrue(TEXT("Fractional batteries can transfer a smaller exactly representable amount"), Source->TransferToDroid(Target, 25, Transferred));
	TestEqual(TEXT("Retry chooses the next bounded half amount"), Transferred, 12.5f);
	TestEqual(TEXT("Fractional transfer conserves both stored floats exactly"), double(Source->Energy) + double(Target->Energy), BeforeFractionalTransfer);
	TestTrue(TEXT("Fractional transfer syncs both battery instances"), Source->PowerEquipment[0].Instance.StoredEnergy == Source->Energy && Target->PowerEquipment[0].Instance.StoredEnergy == Target->Energy);
	Source->Energy = std::numeric_limits<float>::infinity();
	TestFalse(TEXT("Nonfinite source energy rejected"), Source->TransferToDroid(Target, 25, Transferred));
	TestEqual(TEXT("Invalid source does not change target"), double(Target->Energy) + double(96.45f) - 12.5, BeforeFractionalTransfer);
	const float Levels[] = {0.f, .001f, 5.3f, 25.000002f, 40.2f, 63.999996f, 96.45f, 99.999992f, 100.f};
	for (float SourceBefore : Levels)
	{
		for (float TargetBefore : Levels)
		{
			Source->Energy = SourceBefore; Target->Energy = TargetBefore; Source->SyncPower(); Target->SyncPower();
			const bool Moved = Source->TransferToDroid(Target, 25, Transferred);
			const FString Label = FString::Printf(TEXT("source %.9g target %.9g"), SourceBefore, TargetBefore);
			if (Moved)
			{
				TestTrue(*FString::Printf(TEXT("Transfer bounded: %s"), *Label), Transferred > 0 && Transferred <= 25 && Source->Energy >= 0 && Target->Energy <= 100);
				TestTrue(*FString::Printf(TEXT("Transfer exact: %s"), *Label), double(SourceBefore) - double(Source->Energy) == double(Transferred) && double(Target->Energy) - double(TargetBefore) == double(Transferred));
			}
			else { TestTrue(*FString::Printf(TEXT("Rejected transfer unchanged: %s"), *Label), Transferred == 0 && Source->Energy == SourceBefore && Target->Energy == TargetBefore); }
			TestTrue(*FString::Printf(TEXT("Stored charges agree: %s"), *Label), Source->PowerEquipment[0].Instance.StoredEnergy == Source->Energy && Target->PowerEquipment[0].Instance.StoredEnergy == Target->Energy);
		}
	}
	Source->Energy = 40; Target->Energy = 0; Source->SyncPower(); Target->SyncPower();

	UGeneratedCampaignSave* Save = NewObject<UGeneratedCampaignSave>(); Save->Schema = 6; Save->Sequence = 1;
	Save->CampaignId = FGuid(4, 3, 2, 1); Save->LayoutHash = TEXT("1234567890123456789012345678901234567890");
	Save->ItemCatalogHash = Catalog->Fingerprint(); Save->Inventory.SetNum(64);
	for (int32 Slot = 0; Slot < 4; ++Slot)
	{
		UItemEquipmentComponent* Gear = NewObject<UItemEquipmentComponent>(); Gear->InitializePower(100 + Slot, 23 + Slot, false);
		Gear->PowerEquipment[1].Instance.StoredFuel = 11 + Slot;
		FGeneratedDroidSave State; State.Slot = Slot; State.DroidId = FGuid(1, 2, 3, Slot + 1);
		State.Inventory.SetNum(64); State.Equipment = Gear->Equipment; State.PowerEquipment = Gear->PowerEquipment; State.Energy = Gear->Energy;
		Save->Squad.Add(State);
	}
	Target->PowerEquipment[0].Instance.Identity = TargetId;
	if (!TestTrue(TEXT("Transfer before checkpoint"), Source->TransferToDroid(Target, 25, Transferred))) { return false; }
	Save->Squad[0].PowerEquipment = Source->PowerEquipment; Save->Squad[0].Energy = Source->Energy;
	Save->Squad[1].PowerEquipment = Target->PowerEquipment; Save->Squad[1].Energy = Target->Energy;
	Save->Squad[0].Inventory[0] = Bag->Inventory[0]; Save->Inventory = Save->Squad[0].Inventory;
	Save->PowerEquipment = Save->Squad[0].PowerEquipment; Save->Energy = Save->Squad[0].Energy;
	if (!TestTrue(TEXT("Seal physical squad"), Save->Seal(Error)) || !TestTrue(TEXT("Validate physical squad"), Save->Validate(Error))) { AddError(Error); return false; }
	TArray<uint8> Bytes; TestTrue(TEXT("Serialize power checkpoint"), UGameplayStatics::SaveGameToMemory(Save, Bytes));
	UGeneratedCampaignSave* Loaded = Cast<UGeneratedCampaignSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
	if (!TestNotNull(TEXT("Load power checkpoint"), Loaded) || !TestTrue(TEXT("Validate loaded power checkpoint"), Loaded->Validate(Error))) { AddError(Error); return false; }
	TestEqual(TEXT("Fourth droid exact battery charge"), Loaded->Squad[3].PowerEquipment[0].Instance.StoredEnergy, 26.f);
	TestEqual(TEXT("Fourth droid exact generator fuel"), Loaded->Squad[3].PowerEquipment[1].Instance.StoredFuel, 14.f);
	TestTrue(TEXT("Transferred battery charges and identities survive checkpoint"), Loaded->Squad[0].PowerEquipment[0].Instance.Identity == SourceId &&
		Loaded->Squad[1].PowerEquipment[0].Instance.Identity == TargetId && Loaded->Squad[0].Energy == 15 && Loaded->Squad[1].Energy == 25);
	TestEqual(TEXT("Bag portable battery retains exact stored energy"), Loaded->Squad[0].Inventory[0].Instance.StoredEnergy, 73.f);
	Loaded->Squad[0].Inventory[0].Instance.StoredEnergy += 1;
	TestFalse(TEXT("Portable charge participates in checkpoint checksum"), Loaded->Validate(Error));
	Loaded->Squad[0].Inventory[0].Instance.StoredEnergy -= 1;
	Loaded->Squad[1].PowerEquipment[0].Instance.StoredEnergy += 1; Loaded->Seal(Error);
	TestFalse(TEXT("Battery/bridge disagreement rejected"), Loaded->Validate(Error));
	UItemCatalog* Previous = UItemCatalog::CreateVersion2Default(GetTransientPackage());
	F_InventoryItem Old;
	TestTrue(TEXT("Roll old backpack catalog item"), UItemisationLibrary::RollItem(Previous, TEXT("Weapon.Pistol"), 7, 6, E_Quality::Q_Common, Old, Error));
	TestTrue(TEXT("Old roll remains compatible"), UItemisationLibrary::ValidateItem(Old, *Catalog, Error));
	return !HasAnyErrors();
}
#endif
