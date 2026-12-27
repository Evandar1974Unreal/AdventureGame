#include "DroidInstructions.h"
#include "Itemisation.h"
#include "BaseInventoryComponent.h"
#include "Serialization/MemoryWriter.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/ObjectAndNameAsStringProxyArchive.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDroidCapacityTest, "Adventure.DroidInstructions.Capacity", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FDroidCapacityTest::RunTest(const FString& Parameters)
{
	const int32 Limits[] = {2, 3, 4, 6, 8, 10, 12, 16};
	FString Error;
	for (int32 Mark = 1; Mark <= 8; ++Mark)
	{
		TestEqual(TEXT("Exact engineering mark budget"), UDroidInstructions::Capacity(Mark), Limits[Mark - 1]);
		FDroidProgram Program; Program.Rules.Init(FDroidInstruction(), Limits[Mark - 1]);
		TestTrue(TEXT("At capacity accepted"), UDroidInstructions::ValidateProgram(Program, Mark, Error));
		Program.Rules.Add(FDroidInstruction());
		for (FDroidInstruction& Rule : Program.Rules) { Rule.Enabled = false; }
		TestFalse(TEXT("Disabled extra rows still exceed capacity"), UDroidInstructions::ValidateProgram(Program, Mark, Error));
	}
	TestEqual(TEXT("Invalid low mark has no capacity"), UDroidInstructions::Capacity(0), 0);
	TestEqual(TEXT("Invalid high mark has no capacity"), UDroidInstructions::Capacity(9), 0);
	FDroidProgram Program = UDroidInstructions::StarterProgram();
	TestTrue(TEXT("Starter program fits basic chip"), UDroidInstructions::ValidateProgram(Program, 1, Error));
	Program.Version = 2; TestFalse(TEXT("Unknown program rejected"), UDroidInstructions::ValidateProgram(Program, 1, Error)); Program.Version = 1;
	Program.Rules[0].Action = EDroidAction(255); TestFalse(TEXT("Unknown action rejected"), UDroidInstructions::ValidateProgram(Program, 1, Error));
	Program = UDroidInstructions::StarterProgram(); Program.Rules[0].Target = EDroidTarget::Self;
	TestFalse(TEXT("Attack self rejected"), UDroidInstructions::ValidateProgram(Program, 1, Error));
	Program.Rules[0] = FDroidInstruction(); Program.Rules[0].Condition = EDroidCondition::HealthBelow;
	Program.Rules[0].Threshold = 0; TestFalse(TEXT("Zero percent threshold rejected"), UDroidInstructions::ValidateProgram(Program, 1, Error));
	Program.Rules[0].Threshold = 101; TestFalse(TEXT("Over 100 percent rejected"), UDroidInstructions::ValidateProgram(Program, 1, Error));
	Program.Rules[0].Threshold = 30; TestTrue(TEXT("Valid threshold accepted"), UDroidInstructions::ValidateProgram(Program, 1, Error));
	Program.Rules[0].Condition = EDroidCondition(255); TestFalse(TEXT("Unknown condition rejected"), UDroidInstructions::ValidateProgram(Program, 1, Error));
	Program.Rules[0] = FDroidInstruction(); Program.Rules[0].Target = EDroidTarget(255); TestFalse(TEXT("Unknown selector rejected"), UDroidInstructions::ValidateProgram(Program, 1, Error));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDroidPriorityTest, "Adventure.DroidInstructions.Priority", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FDroidPriorityTest::RunTest(const FString& Parameters)
{
	FDroidProgram Program;
	FDroidInstruction Heal; Heal.Condition = EDroidCondition::HealthBelow; Heal.Action = EDroidAction::Supply; Heal.Threshold = 30;
	FDroidInstruction Reload; Reload.Condition = EDroidCondition::MagazineEmpty; Reload.Action = EDroidAction::Reload;
	FDroidInstruction Attack; Attack.Condition = EDroidCondition::EnemyVisible; Attack.Target = EDroidTarget::NearestEnemy; Attack.Action = EDroidAction::Attack;
	FDroidInstruction Follow; Follow.Target = EDroidTarget::Leader; Follow.Action = EDroidAction::Follow;
	Program.Rules = {Heal, Reload, Attack, Follow};
	FDroidRuleContext C; C.HealthPercent = 20; C.CanSupply = true; C.MagazineEmpty = true; C.CanReload = true; C.EnemyVisible = true; C.CanAttack = true; C.LeaderAvailable = true;
	TestEqual(TEXT("First executable rule wins"), UDroidInstructions::SelectRule(Program, C), 0);
	C.CanSupply = false; TestEqual(TEXT("Unavailable supplies allow reload"), UDroidInstructions::SelectRule(Program, C), 1);
	C.CanReload = false; TestEqual(TEXT("Unavailable reload allows attack"), UDroidInstructions::SelectRule(Program, C), 2);
	C.CanAttack = false; C.CanPursue = true; TestEqual(TEXT("Cooldown pursuit does not thrash to follow"), UDroidInstructions::SelectRule(Program, C), 2);
	C.CanPursue = false; TestEqual(TEXT("Unreachable enemy allows follow"), UDroidInstructions::SelectRule(Program, C), 3);
	C.DirectControl = true; TestEqual(TEXT("Direct possession suspends entire program"), UDroidInstructions::SelectRule(Program, C), INDEX_NONE);
	C.DirectControl = false; C.Disabled = true; TestEqual(TEXT("Disabled droid cannot execute"), UDroidInstructions::SelectRule(Program, C), INDEX_NONE);
	C.Disabled = false; C.LeaderAvailable = false; TestEqual(TEXT("No executable target returns none"), UDroidInstructions::SelectRule(Program, C), INDEX_NONE);
	C.CanSupply = true; C.HealthPercent = 30; TestEqual(TEXT("Below comparison excludes threshold itself"), UDroidInstructions::SelectRule(Program, C), INDEX_NONE);
	C.HealthPercent = 29.99f; TestEqual(TEXT("Measured below threshold matches"), UDroidInstructions::SelectRule(Program, C), 0);
	Program.Rules[0].Enabled = false; TestEqual(TEXT("Disabled row skipped"), UDroidInstructions::SelectRule(Program, C), INDEX_NONE);
	Program.Rules = {Follow}; Program.Rules[0].Condition = EDroidCondition::LeaderDistant; Program.Rules[0].Threshold = 400;
	C.LeaderAvailable = true; C.LeaderDistance = 400; TestEqual(TEXT("At follow threshold waits"), UDroidInstructions::SelectRule(Program, C), INDEX_NONE);
	C.LeaderDistance = 401; TestEqual(TEXT("Beyond follow threshold matches"), UDroidInstructions::SelectRule(Program, C), 0);
	FDroidInstruction Restock; Restock.Condition = EDroidCondition::MagazineEmpty; Restock.Action = EDroidAction::Supply;
	Program.Rules = {Restock}; C.CanSupply = true; C.CanReload = false; C.MagazineEmpty = true;
	TestEqual(TEXT("Empty magazine can trigger supplies without reserve or during cooldown"), UDroidInstructions::SelectRule(Program, C), 0);
	C.MagazineEmpty = false; C.CanReload = true;
	TestEqual(TEXT("Reload availability does not imply an empty magazine"), UDroidInstructions::SelectRule(Program, C), INDEX_NONE);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDroidChipIdentityTest, "Adventure.DroidInstructions.ExactChip", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FDroidChipIdentityTest::RunTest(const FString& Parameters)
{
	UItemCatalog* Catalog = UItemCatalog::CreateDefault(GetTransientPackage());
	FString Error; F_InventoryItem Chip, Weapon;
	if (!TestTrue(TEXT("Roll chip"), UItemisationLibrary::RollItem(Catalog, TEXT("Internal.0"), 490, 1, E_Quality::Q_Common, Chip, Error)) ||
		!TestTrue(TEXT("Roll weapon"), UItemisationLibrary::RollItem(Catalog, TEXT("Weapon.Knuckle-Duster"), 491, 1, E_Quality::Q_Common, Weapon, Error))) { return false; }
	const FGuid Identity = Chip.Instance.Identity; const FString CatalogHash = Chip.Instance.CatalogHash;
	const FDroidProgram Starter = UDroidInstructions::StarterProgram();
	TestTrue(TEXT("Program basic chip"), UDroidInstructions::SetProgram(Chip, Starter, Error));
	TestEqual(TEXT("Chip identity unchanged"), Chip.Instance.Identity, Identity);
	TestEqual(TEXT("Catalog identity unchanged"), Chip.Instance.CatalogHash, CatalogHash);
	TestTrue(TEXT("Mutable program validates independently of roll"), UItemisationLibrary::ValidateItem(Chip, *Catalog, Error));
	TestFalse(TEXT("Weapon cannot be programmed"), UDroidInstructions::SetProgram(Weapon, Starter, Error));
	FDroidProgram Overflow = Starter; Overflow.Rules.Add(FDroidInstruction());
	TestFalse(TEXT("Rejected edit is atomic"), UDroidInstructions::SetProgram(Chip, Overflow, Error));
	TestEqual(TEXT("Rejected edit retains rows"), Chip.Instance.Program.Rules.Num(), 2);
	TestEqual(TEXT("Rejected edit retains first action"), Chip.Instance.Program.Rules[0].Action, EDroidAction::Attack);
	TestTrue(TEXT("Tooltip describes exact capacity"), UItemisationLibrary::DescribeItem(Chip).ToString().Contains(TEXT("Instructions 2/2")));
	UBaseInventoryComponent* Bag = NewObject<UBaseInventoryComponent>(); Bag->InitInventory(64); Bag->SetInventoryItem(63, Chip);
	F_InventoryItem Transfer = Bag->GetInventoryItem(63); Bag->ClearInventoryItem(63); Bag->SetInventoryItem(0, Transfer);
	TestEqual(TEXT("Exact chip transfer retains program"), Bag->Inventory[0].Instance.Program.Rules.Num(), 2);
	TestEqual(TEXT("Exact chip transfer retains identity"), Bag->Inventory[0].Instance.Identity, Identity);
	TArray<uint8> Bytes;
	FMemoryWriter Writer(Bytes); FObjectAndNameAsStringProxyArchive WriteArchive(Writer, false);
	F_InventoryItem::StaticStruct()->SerializeItem(WriteArchive, &Chip, nullptr);
	F_InventoryItem Loaded;
	FMemoryReader Reader(Bytes); FObjectAndNameAsStringProxyArchive ReadArchive(Reader, true);
	F_InventoryItem::StaticStruct()->SerializeItem(ReadArchive, &Loaded, nullptr);
	TestFalse(TEXT("Binary chip write succeeds"), WriteArchive.IsError()); TestFalse(TEXT("Binary chip read succeeds"), ReadArchive.IsError());
	TestEqual(TEXT("Binary chip keeps exact identity"), Loaded.Instance.Identity, Identity);
	if (!TestEqual(TEXT("Binary chip keeps all rows"), Loaded.Instance.Program.Rules.Num(), 2)) { return false; }
	TestEqual(TEXT("Binary chip keeps priority"), Loaded.Instance.Program.Rules[0].Action, EDroidAction::Attack);
	TestEqual(TEXT("Binary chip keeps target"), Loaded.Instance.Program.Rules[1].Target, EDroidTarget::Leader);
	TestTrue(TEXT("Binary program and rolls validate"), UItemisationLibrary::ValidateItem(Loaded, *Catalog, Error));
	Weapon.Instance.Program = Starter; TestFalse(TEXT("Forged non-chip program rejected"), UItemisationLibrary::ValidateItem(Weapon, *Catalog, Error));
	Chip.Instance.Program = Overflow; TestFalse(TEXT("Forged overflow rejected"), UItemisationLibrary::ValidateItem(Chip, *Catalog, Error));
	return true;
}
#endif
