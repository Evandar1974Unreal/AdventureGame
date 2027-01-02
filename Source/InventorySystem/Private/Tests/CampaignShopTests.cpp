#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "GeneratedCampaign.h"
#include "GeneratedShop.h"
#include "GeneratedLevel.h"
#include "LevelBuilder.h"
#include "BaseInventoryComponent.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Engine/DamageEvents.h"
#include "GameFramework/WorldSettings.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCampaignShopTest, "Adventure.Campaign.ShopTransactions", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCampaignShopTest::RunTest(const FString& Parameters)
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
	Mode->ItemCatalog = UItemCatalog::CreateDefault(Mode);
	Mode->Builder = World->SpawnActor<ALevelBuilder>();
	AGeneratedLevel* Level = World->SpawnActor<AGeneratedLevel>(); Mode->Builder->CurrentLevel = Level;
	AGeneratedCampaignController* PC = World->SpawnActor<AGeneratedCampaignController>(); PC->SetAsLocalPlayerController();
	FActorSpawnParameters Spawn; Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AGeneratedCampaignPlayer* Droid = World->SpawnActor<AGeneratedCampaignPlayer>(FVector(0, 0, 100), FRotator::ZeroRotator, Spawn);
	PC->Possess(Droid); Droid->Bag->InitInventory(64); Mode->Squad.Add(Droid);
	AGeneratedShopTerminal* Shop = World->SpawnActor<AGeneratedShopTerminal>(FVector(150, 0, 100), FRotator::ZeroRotator, Spawn); Shop->Level = Level;
	FString Error; FLevelRecipe Recipe;
	if (!TestTrue(TEXT("Generate stock"), Shop->InitializeStock(Mode->ItemCatalog, Recipe, Error))) { AddError(Error); return false; }
	TestEqual(TEXT("Finite starting stock"), Shop->Stock.Num(), 8);
	TestEqual(TEXT("Starter weapon guaranteed"), Shop->Stock[0].Item.ID, FName(TEXT("Weapon.Knuckle-Duster")));
	TestEqual(TEXT("Fuel guaranteed"), Shop->Stock[1].Item.ID, FName(TEXT("Power.Fuel.0")));
	TestEqual(TEXT("Battery guaranteed"), Shop->Stock[2].Item.ID, FName(TEXT("Power.Battery.0")));
	TestEqual(TEXT("Backpack guaranteed"), Shop->Stock[3].Item.ID, FName(TEXT("Backpack.0")));
	TestTrue(TEXT("Fuel is not free"), Shop->Stock[1].Price > 0 && Shop->Stock[1].Item.Instance.StoredFuel > 0);
	UGeneratedShopWidget* Widget = CreateWidget<UGeneratedShopWidget>(World, UGeneratedShopWidget::StaticClass());
	if (!TestNotNull(TEXT("Native shop created"), Widget)) { return false; }
	Widget->InitializeShop(Shop); Widget->TakeWidget();
	TestNotNull(TEXT("Shop builds its root before native construction"), Widget->WidgetTree->RootWidget.Get());
	TArray<UWidget*> Widgets; Widget->WidgetTree->GetAllWidgets(Widgets);
	int32 Buttons = 0; for (UWidget* Item : Widgets) { if (Item->IsA<UButton>()) { ++Buttons; } }
	TestEqual(TEXT("Shop exposes buy, sell, navigation and close buttons"), Buttons, 7);
	AGeneratedShopTerminal* Other = World->SpawnActor<AGeneratedShopTerminal>();
	TestTrue(TEXT("Regenerate stock for determinism"), Other->InitializeStock(Mode->ItemCatalog, Recipe, Error));
	TestEqual(TEXT("Stock identity deterministic"), Shop->Stock[0].Item.Instance.Identity, Other->Stock[0].Item.Instance.Identity);
	for (const FGeneratedShopEntry& Entry : Shop->Stock) { TestTrue(TEXT("Basic shop rarity is bounded"), Entry.Item.Quality == E_Quality::Q_Common || Entry.Item.Quality == E_Quality::Q_Uncommon); }
	FLevelRecipe LaterRecipe = Recipe; LaterRecipe.Mission = 10;
	if (!TestTrue(TEXT("Generate later essentials"), Other->InitializeStock(Mode->ItemCatalog, LaterRecipe, Error))) { AddError(Error); return false; }
	TestEqual(TEXT("Later fuel model"), Other->Stock[1].Item.ID, FName(TEXT("Power.Fuel.3")));
	TestEqual(TEXT("Later battery model"), Other->Stock[2].Item.ID, FName(TEXT("Power.Battery.3")));
	TestEqual(TEXT("Later backpack model"), Other->Stock[3].Item.ID, FName(TEXT("Backpack.3")));
	F_InventoryItem EnemyItem;
	TestTrue(TEXT("Generate enemy reward"), FGeneratedEconomy::Roll(Recipe, Mode->ItemCatalog, TEXT("enemy"), 0, EnemyItem, Error));
	TestNotEqual(TEXT("Enemy and shop streams are independent"), EnemyItem.Instance.Identity, Shop->Stock[0].Item.Instance.Identity);
	int32 BossHigh = 0, SmallHigh = 0, BossLegendary = 0;
	for (int32 I = 0; I < 256; ++I)
	{
		F_InventoryItem Small, Boss;
		if (!FGeneratedEconomy::Roll(Recipe, Mode->ItemCatalog, TEXT("enemy"), 4 * I, Small, Error) || !FGeneratedEconomy::Roll(Recipe, Mode->ItemCatalog, TEXT("enemy"), 4 * I + 3, Boss, Error)) { AddError(Error); return false; }
		SmallHigh += Small.Quality == E_Quality::Q_Rare || Small.Quality == E_Quality::Q_Epic || Small.Quality == E_Quality::Q_Legendary;
		BossHigh += Boss.Quality == E_Quality::Q_Rare || Boss.Quality == E_Quality::Q_Epic || Boss.Quality == E_Quality::Q_Legendary;
		BossLegendary += Boss.Quality == E_Quality::Q_Legendary;
	}
	TestTrue(TEXT("Boss has more high-rank rewards in deterministic sample"), BossHigh > SmallHigh);
	TestTrue(TEXT("Legendary boss rewards are possible"), BossLegendary > 0);
	F_InventoryItem Repeat;
	TestTrue(TEXT("Repeat enemy roll"), FGeneratedEconomy::Roll(Recipe, Mode->ItemCatalog, TEXT("enemy"), 0, Repeat, Error));
	TestEqual(TEXT("Enemy reward identity deterministic"), Repeat.Instance.Identity, EnemyItem.Instance.Identity);
	TestEqual(TEXT("Enemy reward rarity deterministic"), int32(Repeat.Quality), int32(EnemyItem.Quality));
	const FGuid Id = Shop->Stock[0].Item.Instance.Identity; const int32 Price = Shop->Stock[0].Price;
	Mode->Gold = -1;
	TestFalse(TEXT("Negative wallet rejected"), Shop->Buy(PC, 0, Id, Error));
	TestEqual(TEXT("Invalid wallet unchanged"), Mode->Gold, -1);
	TestEqual(TEXT("Invalid wallet retains stock"), Shop->Stock.Num(), 8);
	Mode->Gold = Price - 1;
	TestFalse(TEXT("Insufficient funds rejected"), Shop->Buy(PC, 0, Id, Error));
	TestEqual(TEXT("Failed purchase retains stock"), Shop->Stock.Num(), 8);
	Mode->Gold = Price;
	TestFalse(TEXT("Stale selection rejected"), Shop->Buy(PC, 0, FGuid::NewGuid(), Error));
	for (F_InventoryItem& Item : Droid->Bag->Inventory) { Item = EnemyItem; }
	TestFalse(TEXT("Full bag purchase rejected"), Shop->Buy(PC, 0, Id, Error));
	TestEqual(TEXT("Full bag leaves balance unchanged"), Mode->Gold, Price);
	TestEqual(TEXT("Full bag leaves stock unchanged"), Shop->Stock.Num(), 8);
	Droid->Bag->InitInventory(64); Error.Empty();
	if (!TestTrue(TEXT("Buy exact stock"), Shop->Buy(PC, 0, Id, Error))) { AddError(Error); return false; }
	TestEqual(TEXT("Purchase debits exactly"), Mode->Gold, 0);
	TestEqual(TEXT("Purchase moves exact item"), Droid->Bag->Inventory[0].Instance.Identity, Id);
	TestEqual(TEXT("Purchase removes stock"), Shop->Stock.Num(), 7);
	TestFalse(TEXT("Stale buy cannot duplicate"), Shop->Buy(PC, 0, Id, Error));
	Error.Empty();
	if (!TestTrue(TEXT("Sell exact item"), Shop->Sell(PC, 0, Id, Error))) { AddError(Error); return false; }
	TestEqual(TEXT("Sale credit"), Mode->Gold, Price / 2);
	TestTrue(TEXT("Sold bag slot empty"), Droid->Bag->Inventory[0].ID.IsNone());
	TestTrue(TEXT("Sale marked buyback"), Shop->Stock.Last().Buyback);
	TestEqual(TEXT("Buyback retains identity"), Shop->Stock.Last().Item.Instance.Identity, Id);
	Error.Empty();
	if (!TestTrue(TEXT("Buy back exact item"), Shop->Buy(PC, Shop->Stock.Num() - 1, Id, Error))) { AddError(Error); return false; }
	TestEqual(TEXT("Buyback identity retained"), Droid->Bag->Inventory[0].Instance.Identity, Id);
	TestEqual(TEXT("Buyback debits sale price"), Mode->Gold, 0);
	FGeneratedShopEntry Charge;
	if (!TestTrue(TEXT("Create shop charge fixture"), FGeneratedEconomy::DemolitionCharge(Recipe, TEXT("shop"), 0, Charge.Item, Error))) { AddError(Error); return false; }
	Charge.Price = FGeneratedEconomy::BuyPrice(Charge.Item); const FGuid ChargeId = Charge.Item.Instance.Identity;
	Shop->Stock.Add(Charge); Mode->Gold = Charge.Price;
	if (!TestTrue(TEXT("Buy exact demolition charge"), Shop->Buy(PC, Shop->Stock.Num() - 1, ChargeId, Error))) { AddError(Error); return false; }
	TestEqual(TEXT("Charge purchase preserves identity"), Droid->Bag->Inventory[1].Instance.Identity, ChargeId);
	TestEqual(TEXT("Charge purchase debits exact price"), Mode->Gold, 0);
	if (!TestTrue(TEXT("Sell exact demolition charge"), Shop->Sell(PC, 1, ChargeId, Error))) { AddError(Error); return false; }
	TestTrue(TEXT("Charge buyback preserves exact identity"), Shop->Stock.Last().Buyback && Shop->Stock.Last().Item.Instance.Identity == ChargeId);
	if (!TestTrue(TEXT("Buy back demolition charge"), Shop->Buy(PC, Shop->Stock.Num() - 1, ChargeId, Error))) { AddError(Error); return false; }
	TestEqual(TEXT("Charge buyback keeps identity"), Droid->Bag->Inventory[1].Instance.Identity, ChargeId);
	Droid->SetActorLocation(FVector(1000, 0, 100)); Error.Empty();
	TestFalse(TEXT("Out-of-range sale rejected"), Shop->Sell(PC, 0, Id, Error));
	TestEqual(TEXT("Rejected sale retains item"), Droid->Bag->Inventory[0].Instance.Identity, Id);
	return !HasAnyErrors();
}
#endif
