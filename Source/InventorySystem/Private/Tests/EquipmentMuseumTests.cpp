#include "EquipmentMuseum.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEquipmentMuseumTest, "Adventure.Itemisation.EquipmentMuseum",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FEquipmentMuseumTest::RunTest(const FString& Parameters)
{
	UItemCatalog* Catalog = UItemCatalog::CreateDefault(GetTransientPackage());
	UItemCatalog* Previous = UItemCatalog::CreateVersion3Default(GetTransientPackage());
	FString Error;
	TestEqual(TEXT("Preserved power catalog"), Previous->Definitions.Num(), 257);
	TestTrue(TEXT("Version3 compatibility explicitly accepted"), Catalog->AcceptsFingerprint(Previous->Fingerprint()));
	for (const FItemDefinition& Definition : Previous->Definitions)
	{
		F_InventoryItem Item;
		if (!UItemisationLibrary::RollItem(Previous, Definition.Id, 700, Definition.UnlockTier, E_Quality::Q_Epic, Item, Error))
		{ AddError(Error); return false; }
		Item.Instance.Ammo = 0; Item.Instance.Reserve = 1;
		TestTrue(TEXT("Previous exact roll validates without reroll"), UItemisationLibrary::ValidateItem(Item, *Catalog, Error));
	}
	TSet<FName> NewWeapons;
	for (const FItemDefinition& Definition : Catalog->Definitions)
	{
		if (Definition.Family == EItemWeaponFamily::None || Previous->Definitions.ContainsByPredicate(
			[&](const FItemDefinition& Old) { return Old.Id == Definition.Id; })) { continue; }
		FLevelRecipe Recipe;
		const int32 Seed = 2 * Definition.UnlockTier - 1;
		Recipe.Mission = 1 + (Seed - 1) / 11; Recipe.Base = 1 + (Seed - 1) % 11;
		for (int32 Placement = 0; Placement < 1024; ++Placement)
		{
			F_InventoryItem Loot;
			if (!UItemisationLibrary::RollLoot(Catalog, Recipe, Placement, Loot, Error)) { AddError(Error); return false; }
			if (Loot.ID == Definition.Id) { NewWeapons.Add(Loot.ID); break; }
		}
		TestTrue(TEXT("New base weapon obtainable through actual loot selection at unlock"), NewWeapons.Contains(Definition.Id));
	}
	TestEqual(TEXT("Ten new weapon templates selected by real loot"), NewWeapons.Num(), 10);
	UWorld::InitializationValues Settings; Settings.CreateNavigation(false);
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr, true, ERHIFeatureLevel::Num, &Settings);
	if (!TestNotNull(TEXT("Museum test world"), World)) { return false; }
	GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
	AEquipmentMuseumGameMode* Museum = World->SpawnActor<AEquipmentMuseumGameMode>();
	if (!TestNotNull(TEXT("Museum mode"), Museum)) { World->DestroyWorld(false); GEngine->DestroyWorldContext(World); return false; }
	Museum->Catalog = Catalog;
	TestTrue(TEXT("Every base has an exhibit"), Museum->BuildExhibits());
	TestEqual(TEXT("Exact pedestal count"), Museum->Pedestals.Num(), 330);
	TSet<FName> Ids;
	for (const AEquipmentPedestal* Pedestal : Museum->Pedestals)
	{
		TestFalse(TEXT("No duplicate base pedestal"), Ids.Contains(Pedestal->DefinitionId));
		Ids.Add(Pedestal->DefinitionId);
		TestNotNull(TEXT("Pickup display mesh"), Pedestal->DisplayMesh->GetStaticMesh().Get());
		TestEqual(TEXT("Display mesh does not block inspection"), Pedestal->DisplayMesh->GetCollisionEnabled(), ECollisionEnabled::NoCollision);
		const FBox DisplayBounds = Pedestal->DisplayMesh->Bounds.GetBox();
		TestTrue(TEXT("Display sits above pedestal"), DisplayBounds.Min.Z >= Pedestal->GetActorLocation().Z + 40);
	}
	TestFalse(TEXT("Cannot duplicate museum exhibits"), Museum->BuildExhibits());
	TestEqual(TEXT("Duplicate build preserves all exhibits"), Museum->Pedestals.Num(), 330);
	UItemCatalog* Authored = DuplicateObject<UItemCatalog>(Catalog, GetTransientPackage());
	Authored->Definitions.SetNum(1);
	Authored->Definitions[0].Id = TEXT("Museum.ManualBase");
	Authored->Definitions[0].Name = FText::FromString(TEXT("Manually authored inspection base"));
	AEquipmentMuseumGameMode* CustomMuseum = World->SpawnActor<AEquipmentMuseumGameMode>();
	CustomMuseum->Catalog = Authored;
	TestTrue(TEXT("Authored catalog can build a museum"), CustomMuseum->BuildExhibits());
	TestEqual(TEXT("Only authored bases exhibited"), CustomMuseum->Pedestals.Num(), 1);
	TestEqual(TEXT("Manual definition identity on pedestal"), CustomMuseum->Pedestals[0]->DefinitionId, FName(TEXT("Museum.ManualBase")));
	F_InventoryItem ManualExample;
	TestTrue(TEXT("Manual base has a valid inspectable example"), UItemisationLibrary::RollItem(Authored, TEXT("Museum.ManualBase"), 0, 1, E_Quality::Q_Common, ManualExample, Error));
	TestEqual(TEXT("Manual example keeps definition"), ManualExample.ID, FName(TEXT("Museum.ManualBase")));
	World->DestroyWorld(false); GEngine->DestroyWorldContext(World);
	return true;
}
#endif
