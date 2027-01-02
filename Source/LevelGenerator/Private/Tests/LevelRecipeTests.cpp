#include "LevelRecipe.h"
#include "Misc/AutomationTest.h"
#include "Algo/Reverse.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelNumberingTest, "Adventure.LevelGenerator.Numbering",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FLevelNumberingTest::RunTest(const FString& Parameters)
{
	FLevelRecipe Recipe;
	FString Error;
	int32 Seed = 0;
	TestTrue(TEXT("1.1 accepted"), Recipe.GetSeed(Seed, Error)); TestEqual(TEXT("1.1"), Seed, 1);
	Recipe.Base = 11; TestTrue(TEXT("1.11 accepted"), Recipe.GetSeed(Seed, Error)); TestEqual(TEXT("1.11"), Seed, 11);
	Recipe.Mission = 2; Recipe.Base = 1; TestTrue(TEXT("2.1 accepted"), Recipe.GetSeed(Seed, Error)); TestEqual(TEXT("2.1"), Seed, 12);
	Recipe.Mission = 17; Recipe.Base = 3; TestTrue(TEXT("17.3 accepted"), Recipe.GetSeed(Seed, Error)); TestEqual(TEXT("17.3"), Seed, 179);
	Recipe.Base = 12; TestFalse(TEXT("Base overflow rejected"), Recipe.GetSeed(Seed, Error));
	Recipe.Base = 1; Recipe.Mission = 0; TestFalse(TEXT("Mission zero rejected"), Recipe.GetSeed(Seed, Error));
	Recipe.Mission = MAX_int32; TestFalse(TEXT("Seed overflow rejected"), Recipe.GetSeed(Seed, Error));
	Recipe.Mission = 1; Recipe.GeneratorVersion = 2; TestTrue(TEXT("Generator version two accepted"), Recipe.GetSeed(Seed, Error));
	Recipe.GeneratorVersion = 3; TestFalse(TEXT("Unknown generator rejected"), Recipe.GetSeed(Seed, Error));
	FLevelRandom Random(1);
	TestEqual(TEXT("RNG vector 1"), Random.Next(), 270369u);
	TestEqual(TEXT("RNG vector 2"), Random.Next(), 67634689u);
	TestEqual(TEXT("RNG vector 3"), Random.Next(), 2647435461u);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelDeterminismTest, "Adventure.LevelGenerator.Determinism",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FLevelDeterminismTest::RunTest(const FString& Parameters)
{
	ULevelModuleCatalog* Catalog = ULevelModuleCatalog::CreatePrototype(GetTransientPackage());
	FString Error;
	TArray<FLevelLayout> Mission, Repeated;
	if (!TestTrue(TEXT("Approve all eleven bases"), FLevelArchitect::ApproveMission(17, FLevelSettings(), *Catalog, Mission, Error)))
	{
		AddError(Error); return false;
	}
	TestEqual(TEXT("Complete mission"), Mission.Num(), 11);
	Algo::Reverse(Catalog->Modules);
	if (!TestTrue(TEXT("Approve reordered catalog"), FLevelArchitect::ApproveMission(17, FLevelSettings(), *Catalog, Repeated, Error)))
	{
		AddError(Error); return false;
	}
	for (int32 I = 0; I < Mission.Num(); ++I)
	{
		TestEqual(TEXT("Canonical records independent of asset ordering"), Mission[I].Canonical(), Repeated[I].Canonical());
		TestEqual(TEXT("Checksum repeatable"), Mission[I].Hash, Repeated[I].Hash);
		FLevelLayout Layout;
		TestTrue(TEXT("Approved attempt regenerates directly"), FLevelArchitect::Generate(Mission[I].Recipe, *Catalog, Layout, Error));
		TestEqual(TEXT("Approved hash reproduced"), Layout.Hash, Mission[I].Hash);
	}
	TestNotEqual(TEXT("Different numbers change layout identity"), Mission[0].Hash, Mission[1].Hash);
	for (FLevelModule& Module : Catalog->Modules)
	{
		Module.Sockets = Module.GetSockets();
		for (FLevelSocket& Socket : Module.Sockets)
		{
			if (Socket.Direction.X) { Socket.Offset.Y = 100; }
		}
	}
	TestTrue(TEXT("Off-centre authored sockets supported"), FLevelArchitect::ApproveMission(1, FLevelSettings(), *Catalog, Repeated, Error));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomRoleTest, "Adventure.LevelGenerator.VersionedRoomRoles",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FLevelRoomRoleTest::RunTest(const FString& Parameters)
{
	ULevelModuleCatalog* Catalog = ULevelModuleCatalog::CreatePrototype(GetTransientPackage());
	FString Error;
	TArray<FLevelLayout> Legacy, Modern, Repeat;
	if (!TestTrue(TEXT("Approve legacy mission"), FLevelArchitect::ApproveMission(1, FLevelSettings(), *Catalog, Legacy, Error)) ||
		!TestTrue(TEXT("Approve version two mission"), FLevelArchitect::ApproveMission(1, FLevelSettings(), *Catalog, Modern, Error, 2)) ||
		!TestTrue(TEXT("Reapprove version two mission"), FLevelArchitect::ApproveMission(1, FLevelSettings(), *Catalog, Repeat, Error, 2)))
	{ AddError(Error); return false; }
	if (!TestEqual(TEXT("Eleven version two bases"), Modern.Num(), 11)) { return false; }
	for (int32 Index = 0; Index < Modern.Num(); ++Index)
	{
		const FLevelLayout& Layout = Modern[Index];
		TestEqual(TEXT("Version two recipe retained"), Layout.Recipe.GeneratorVersion, 2);
		TestEqual(TEXT("Entrance is explicit"), Layout.Rooms[0].Role, ELevelRoomRole::Entrance);
		TestEqual(TEXT("Generator is explicit"), Layout.Rooms[3].Role, ELevelRoomRole::Generator);
		TestEqual(TEXT("Role layout deterministic"), Layout.Hash, Repeat[Index].Hash);
		TestFalse(TEXT("Legacy canonical text contains no room role"), Legacy[Index].Canonical().Contains(TEXT("ROLE:")));
		TestEqual(TEXT("Legacy entrance remains unassigned"), Legacy[Index].Rooms[0].Role, ELevelRoomRole::Unassigned);
		TestEqual(TEXT("Unchanged topology"), Layout.Rooms[3].Center, Legacy[Index].Rooms[3].Center);
		TestNotEqual(TEXT("Version affects identity"), Layout.Hash, Legacy[Index].Hash);
		FLevelLayout Regenerated;
		TestTrue(TEXT("Version two regenerates"), FLevelArchitect::Generate(Layout.Recipe, *Catalog, Regenerated, Error));
		TestEqual(TEXT("Version two canonical round trip"), Regenerated.Canonical(), Layout.Canonical());
	}
	Algo::Reverse(Catalog->Modules);
	TArray<FLevelLayout> Reordered;
	if (TestTrue(TEXT("Version two accepts reordered catalog"), FLevelArchitect::ApproveMission(1, FLevelSettings(), *Catalog, Reordered, Error, 2)) &&
		TestEqual(TEXT("Reordered version two mission size"), Reordered.Num(), Modern.Num()))
	{
		for (int32 Index = 0; Index < Modern.Num(); ++Index)
		{ TestEqual(TEXT("Version two catalog order does not change hash"), Reordered[Index].Hash, Modern[Index].Hash); }
	}
	FLevelLayout Changed = Modern[0]; Changed.Hash.Empty(); Changed.Rooms[3].Role = ELevelRoomRole::Unassigned;
	TestFalse(TEXT("Missing generator role rejected"), FLevelArchitect::Validate(Changed, Error));
	Changed = Modern[0]; Changed.Hash.Empty(); Changed.Rooms[2].Role = ELevelRoomRole::Generator;
	TestFalse(TEXT("Duplicate generator role rejected"), FLevelArchitect::Validate(Changed, Error));
	Changed = Modern[0]; Changed.Hash.Empty(); Changed.Rooms[0].Role = static_cast<ELevelRoomRole>(255);
	TestFalse(TEXT("Invalid role value rejected"), FLevelArchitect::Validate(Changed, Error));
	Changed = Modern[0]; Changed.Hash.Empty(); Changed.Placements[2].Room = 2;
	TestFalse(TEXT("Power source outside generator rejected"), FLevelArchitect::Validate(Changed, Error));
	Changed = Modern[0]; Changed.Hash.Empty();
	FLevelPlacement ExtraSource = Changed.Placements[2]; ExtraSource.Id = Changed.Placements.Num();
	Changed.Placements.Add(ExtraSource);
	TestFalse(TEXT("Duplicate power source rejected"), FLevelArchitect::Validate(Changed, Error));
	Changed = Modern[0]; Changed.Hash.Empty(); Changed.Links[0].RequiredFlags = 0;
	TestFalse(TEXT("Version two key gate bypass rejected"), FLevelArchitect::Validate(Changed, Error));
	Changed = Legacy[0]; Changed.Hash.Empty(); Changed.Rooms[3].Role = ELevelRoomRole::Generator;
	TestFalse(TEXT("Legacy cannot silently gain a role"), FLevelArchitect::Validate(Changed, Error));
	const int32 Before = Modern.Num();
	TestFalse(TEXT("Unknown mission version rejected"), FLevelArchitect::ApproveMission(1, FLevelSettings(), *Catalog, Modern, Error, 3));
	TestEqual(TEXT("Failed approval leaves output intact"), Modern.Num(), Before);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelValidationTest, "Adventure.LevelGenerator.InvalidLayouts",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FLevelValidationTest::RunTest(const FString& Parameters)
{
	ULevelModuleCatalog* Catalog = ULevelModuleCatalog::CreatePrototype(GetTransientPackage());
	FString Error;
	TArray<FLevelLayout> Mission;
	if (!TestTrue(TEXT("Approve fixture"), FLevelArchitect::ApproveMission(1, FLevelSettings(), *Catalog, Mission, Error))) { AddError(Error); return false; }
	FLevelLayout Changed = Mission[0];
	Changed.Hash.Empty(); Changed.Rooms[1].Center = Changed.Rooms[0].Center;
	TestFalse(TEXT("Overlaps rejected"), FLevelArchitect::Validate(Changed, Error));
	Changed = Mission[0]; Changed.Hash.Empty(); Changed.Links[0].RequiredFlags = 0;
	TestFalse(TEXT("Key gate bypass rejected"), FLevelArchitect::Validate(Changed, Error));
	Changed = Mission[0]; Changed.Hash.Empty();
	Changed.Placements[0].RequiredFlags = 8;
	TestFalse(TEXT("Key behind objective cycle rejected"), FLevelArchitect::Validate(Changed, Error));
	Changed = Mission[0]; Changed.Hash.Empty();
	Changed.Placements.RemoveAt(3);
	for (int32 I = 0; I < Changed.Placements.Num(); ++I) { Changed.Placements[I].Id = I; }
	TestFalse(TEXT("Broken power circuit rejected"), FLevelArchitect::Validate(Changed, Error));
	Changed = Mission[0]; Changed.Hash.Empty(); Changed.Links[0].B = 1000;
	TestFalse(TEXT("Dangling connection rejected"), FLevelArchitect::Validate(Changed, Error));
	Changed = Mission[0]; Changed.Rooms[0].QuarterTurns = 1;
	TestFalse(TEXT("Tampered canonical output rejected"), FLevelArchitect::Validate(Changed, Error));
	FLevelRecipe Recipe = Mission[0].Recipe; Recipe.CatalogHash = TEXT("mismatch");
	TestFalse(TEXT("Wrong catalog rejected"), FLevelArchitect::Generate(Recipe, *Catalog, Changed, Error));
	const FLevelModule Duplicate = Catalog->Modules[0];
	Catalog->Modules.Add(Duplicate);
	TestFalse(TEXT("Duplicate module IDs rejected"), Catalog->Validate(Error));
	return true;
}
#endif
