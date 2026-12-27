#include "GeneratedCampaign.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDroidLegacyLootTest, "Adventure.Squad.LegacyLoot", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FDroidLegacyLootTest::RunTest(const FString& Parameters)
{
	UWorld::InitializationValues Settings; Settings.CreateNavigation(false);
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr, true, ERHIFeatureLevel::Num, &Settings);
	GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
	ON_SCOPE_EXIT { World->DestroyWorld(false); GEngine->DestroyWorldContext(World); };
	World->InitializeActorsForPlay(FURL()); World->BeginPlay();
	AGeneratedLevelLoot* Loot = World->SpawnActor<AGeneratedLevelLoot>();
	if (!TestNotNull(TEXT("Spawn legacy pickup fixture"), Loot)) { return false; }
	ULevelModuleCatalog* Modules = ULevelModuleCatalog::CreatePrototype(World);
	UItemCatalog* Items = UItemCatalog::CreateDefault(World);
	FLevelRecipe Recipe; Recipe.CatalogHash = Modules->Fingerprint();
	FString Error;
	for (int32 Variant = 0; Variant < 3; ++Variant)
	{
		if (!TestTrue(TEXT("Populate a rolled pickup first"), Loot->ConfigureItem(Items, Recipe, Variant + 10, Error)))
		{ AddError(Error); return false; }
		TestTrue(TEXT("Initial pickup is rolled"), Loot->InventoryItem.Instance.Version != 0);
		Loot->Configure(Variant);
		const F_InventoryItem& Supply = Loot->InventoryItem;
		TestEqual(TEXT("Legacy supply has expected definition"), Supply.ID, FName(*FString::Printf(TEXT("GeneratedSupplies%d"), Variant)));
		TestEqual(TEXT("Legacy supply clears the rolled instance"), Supply.Instance.Version, 0);
		TestEqual(TEXT("Legacy supply preserves the misc type"), Supply.ItemType, E_ItemType::IT_Misc);
		TestTrue(TEXT("Legacy supply has its native icon and mesh"), Supply.Icon != nullptr && Supply.WorldMesh != nullptr);
		Error.Empty();
		if (!TestTrue(TEXT("Legacy supply passes item validation"), UItemisationLibrary::ValidateItem(Supply, *Items, Error)))
		{ AddError(Error); return false; }
	}
	return true;
}
#endif
