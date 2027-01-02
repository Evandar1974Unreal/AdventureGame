#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "GeneratedCampaign.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/Engine.h"
#include "Engine/DamageEvents.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/WorldSettings.h"
#include "Misc/ScopeExit.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCampaignGoldSaveTest, "Adventure.Campaign.GoldSave", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCampaignGoldSaveTest::RunTest(const FString& Parameters)
{
	FString Error;
	UItemCatalog* Catalog = UItemCatalog::CreateDefault(GetTransientPackage());
	UGeneratedCampaignSave* Save = NewObject<UGeneratedCampaignSave>();
	Save->Schema = 6; Save->Sequence = 1; Save->CampaignId = FGuid(4, 3, 2, 1);
	Save->LayoutHash = TEXT("1234567890123456789012345678901234567890");
	Save->ItemCatalogHash = Catalog->Fingerprint(); Save->Inventory.SetNum(64);
	for (int32 Slot = 0; Slot < 4; ++Slot)
	{
		UItemEquipmentComponent* Gear = NewObject<UItemEquipmentComponent>();
		if (!Gear->InitializePower(100 + Slot, 23 + Slot, false)) { AddError(Gear->LastError); return false; }
		FGeneratedDroidSave State; State.Slot = Slot; State.DroidId = FGuid(1, 2, 3, Slot + 1);
		State.Inventory.SetNum(64); State.Equipment = Gear->Equipment; State.PowerEquipment = Gear->PowerEquipment; State.Energy = Gear->Energy;
		Save->Squad.Add(State);
	}
	Save->PowerEquipment = Save->Squad[0].PowerEquipment; Save->Energy = Save->Squad[0].Energy;
	if (!TestTrue(TEXT("Seal legacy schema"), Save->Seal(Error)) || !TestTrue(TEXT("Validate legacy schema"), Save->Validate(Error))) { AddError(Error); return false; }
	const FString LegacyDigest = Save->Checksum;
	Save->Gold = 10;
	TestTrue(TEXT("Seal legacy projection"), Save->Seal(Error));
	TestEqual(TEXT("Legacy digest excludes additive gold"), Save->Checksum, LegacyDigest);
	TestFalse(TEXT("Legacy save rejects gold"), Save->Validate(Error));
	Save->Schema = 7; Save->Gold = 123;
	FGeneratedShopEntry Entry;
	if (!FGeneratedEconomy::Roll(Save->Recipe, Catalog, TEXT("shop"), 0, Entry.Item, Error)) { AddError(Error); return false; }
	Entry.Buyback = true; Entry.Price = FGeneratedEconomy::BuyPrice(Entry.Item) / 2; Save->ShopStock.Add(Entry);
	if (!TestTrue(TEXT("Seal wallet"), Save->Seal(Error)) || !TestTrue(TEXT("Validate wallet"), Save->Validate(Error))) { AddError(Error); return false; }
	TArray<uint8> Bytes;
	TestTrue(TEXT("Serialize wallet"), UGameplayStatics::SaveGameToMemory(Save, Bytes));
	UGeneratedCampaignSave* Loaded = Cast<UGeneratedCampaignSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
	if (!TestNotNull(TEXT("Load wallet"), Loaded) || !TestTrue(TEXT("Validate restored wallet"), Loaded->Validate(Error))) { AddError(Error); return false; }
	TestEqual(TEXT("Balance round trips"), Loaded->Gold, 123);
	TestEqual(TEXT("Buyback identity round trips"), Loaded->ShopStock[0].Item.Instance.Identity, Entry.Item.Instance.Identity);
	TestTrue(TEXT("Buyback state round trips"), Loaded->ShopStock[0].Buyback);
	const FString SchemaSevenDigest = Loaded->Checksum;
	FGeneratedChestSave Chest; Chest.Id = 7; Chest.Items.SetNum(16);
	if (!FGeneratedEconomy::Roll(Loaded->Recipe, Catalog, TEXT("chest-v1"), 14, Chest.Items[0], Error)) { AddError(Error); return false; }
	Loaded->Chests.Add(Chest); Loaded->Seal(Error);
	TestEqual(TEXT("Schema 7 digest excludes chest field"), Loaded->Checksum, SchemaSevenDigest);
	TestFalse(TEXT("Schema 7 rejects chest state"), Loaded->Validate(Error));
	Loaded->Schema = 8; Loaded->Seal(Error);
	TestTrue(TEXT("Schema 8 accepts exact chest state"), Loaded->Validate(Error));
	TArray<uint8> ChestBytes; TestTrue(TEXT("Serialize chest checkpoint"), UGameplayStatics::SaveGameToMemory(Loaded, ChestBytes));
	UGeneratedCampaignSave* ChestLoaded = Cast<UGeneratedCampaignSave>(UGameplayStatics::LoadGameFromMemory(ChestBytes));
	if (!TestNotNull(TEXT("Deserialize chest checkpoint"), ChestLoaded) || !TestTrue(TEXT("Validate deserialized chest"), ChestLoaded->Validate(Error))) { AddError(Error); return false; }
	TestEqual(TEXT("Chest item identity survives serialization"), ChestLoaded->Chests[0].Items[0].Instance.Identity, Chest.Items[0].Instance.Identity);
	F_InventoryItem Charge;
	if (!TestTrue(TEXT("Create exact demolition charge"), UItemisationLibrary::RollItem(UItemCatalog::CreateDemolitionDefault(GetTransientPackage()), TEXT("Utility.DemolitionCharge"), 444, 1, E_Quality::Q_Common, Charge, Error))) { AddError(Error); return false; }
	ChestLoaded->Chests[0].Items[1] = Charge; ChestLoaded->Seal(Error);
	TestFalse(TEXT("Schema 8 rejects new charge content"), ChestLoaded->Validate(Error));
	ChestLoaded->Schema = 9; ChestLoaded->Seal(Error);
	TestTrue(TEXT("Schema 9 accepts exact charge in chest"), ChestLoaded->Validate(Error));
	TArray<uint8> ChargeBytes; TestTrue(TEXT("Serialize charge checkpoint"), UGameplayStatics::SaveGameToMemory(ChestLoaded, ChargeBytes));
	UGeneratedCampaignSave* ChargeLoaded = Cast<UGeneratedCampaignSave>(UGameplayStatics::LoadGameFromMemory(ChargeBytes));
	if (!TestNotNull(TEXT("Deserialize charge checkpoint"), ChargeLoaded) || !TestTrue(TEXT("Validate deserialized charge"), ChargeLoaded->Validate(Error))) { AddError(Error); return false; }
	TestEqual(TEXT("Charge identity survives checkpoint"), ChargeLoaded->Chests[0].Items[1].Instance.Identity, Charge.Instance.Identity);
	ChargeLoaded->Squad[0].Inventory[0] = Charge; ChargeLoaded->Seal(Error);
	TestFalse(TEXT("Duplicate charge across bag and chest rejected"), ChargeLoaded->Validate(Error));
	ChargeLoaded->Chests[0].Items[1] = F_InventoryItem(); ChargeLoaded->Seal(Error);
	TestTrue(TEXT("Schema 9 accepts charge in squad bag"), ChargeLoaded->Validate(Error));
	ChargeLoaded->Schema = 8; ChargeLoaded->Seal(Error);
	TestFalse(TEXT("Schema 8 rejects charge in squad bag"), ChargeLoaded->Validate(Error));
	ChargeLoaded->Squad[0].Inventory[0] = F_InventoryItem();
	FGeneratedShopEntry ChargeEntry; ChargeEntry.Item = Charge; ChargeEntry.Price = FGeneratedEconomy::BuyPrice(Charge);
	ChargeLoaded->ShopStock.Add(ChargeEntry); ChargeLoaded->Seal(Error);
	TestFalse(TEXT("Schema 8 rejects charge in shop"), ChargeLoaded->Validate(Error));
	ChargeLoaded->Schema = 9; ChargeLoaded->Seal(Error);
	TestTrue(TEXT("Schema 9 accepts charge in shop"), ChargeLoaded->Validate(Error));
	ChestLoaded->Chests[0].Items[1] = Chest.Items[0]; ChestLoaded->Seal(Error);
	TestFalse(TEXT("Duplicate chest item identity rejected"), ChestLoaded->Validate(Error));
	ChestLoaded->Chests[0].Items[1] = F_InventoryItem(); ChestLoaded->Chests[0].Items.Pop(); ChestLoaded->Seal(Error);
	TestFalse(TEXT("Wrong chest capacity rejected"), ChestLoaded->Validate(Error));
	Loaded->ShopStock[0].Price += 1; Loaded->Seal(Error);
	TestFalse(TEXT("Forged shop price rejected"), Loaded->Validate(Error));
	Loaded->ShopStock[0].Price = Entry.Price; Loaded->Seal(Error);
	++Loaded->Gold;
	TestFalse(TEXT("Changed balance fails checksum"), Loaded->Validate(Error));
	Loaded->Gold = -1; Loaded->Seal(Error);
	TestFalse(TEXT("Negative balance rejected"), Loaded->Validate(Error));
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCampaignGoldDeathTest, "Adventure.Campaign.GoldDeath", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCampaignGoldDeathTest::RunTest(const FString& Parameters)
{
	UWorld::InitializationValues Settings; Settings.CreateNavigation(false);
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr, true, ERHIFeatureLevel::Num, &Settings);
	GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
	UGameInstance* Instance = NewObject<UGameInstance>(GEngine); World->SetGameInstance(Instance);
	World->GetWorldSettings()->DefaultGameMode = AGeneratedCampaignGameMode::StaticClass();
	ON_SCOPE_EXIT { World->DestroyWorld(false); GEngine->DestroyWorldContext(World); };
	FURL URL;
	if (!TestTrue(TEXT("Install campaign mode"), World->SetGameMode(URL))) { return false; }
	World->InitializeActorsForPlay(URL);
	AGeneratedCampaignGameMode* Mode = World->GetAuthGameMode<AGeneratedCampaignGameMode>();
	AGeneratedLevelEnemy* Enemy = World->SpawnActor<AGeneratedLevelEnemy>();
	if (!TestNotNull(TEXT("Campaign mode"), Mode) || !TestNotNull(TEXT("Enemy"), Enemy)) { return false; }
	Enemy->GoldReward = 20;
	FDamageEvent Event;
	TestEqual(TEXT("Nonlethal damage applied"), Enemy->TakeDamage(5, Event, nullptr, nullptr), 5.f);
	TestEqual(TEXT("Nonlethal damage gives no reward"), Mode->Gold, 0);
	TestEqual(TEXT("Lethal damage applied"), Enemy->TakeDamage(100, Event, nullptr, nullptr), 25.f);
	TestEqual(TEXT("Lethal damage credits reward"), Mode->Gold, 20);
	TestEqual(TEXT("Dead enemy ignores damage"), Enemy->TakeDamage(100, Event, nullptr, nullptr), 0.f);
	Enemy->RestoreHealth(0);
	TestEqual(TEXT("Restoring death does not credit twice"), Mode->Gold, 20);
	FString Error; Mode->Gold = MAX_int32;
	TestFalse(TEXT("Overflow rejected"), Mode->CreditGold(1, Error));
	TestEqual(TEXT("Overflow preserves wallet"), Mode->Gold, MAX_int32);
	return !HasAnyErrors();
}
#endif
