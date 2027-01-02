#include "Itemisation.h"
#include "GeneratedCampaign.h"
#include "BaseInventoryComponent.h"
#include "CharacterInventoryComponent.h"
#include "BaseInventoryManagementComponent.h"
#include "MainGameCharacter.h"
#include "BaseWeaponActor.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/WorldSettings.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
namespace
{
	struct FItemWorld
	{
		UWorld* World;
		FItemWorld()
		{
			UWorld::InitializationValues Settings; Settings.CreateNavigation(false);
			World = UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr, true, ERHIFeatureLevel::Num, &Settings);
			GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
			World->InitializeActorsForPlay(FURL()); World->BeginPlay();
			World->GetWorldSettings()->NotifyBeginPlay(); World->GetWorldSettings()->NotifyMatchStarted();
		}
		~FItemWorld() { World->DestroyWorld(false); GEngine->DestroyWorldContext(World); }
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemRollTest, "Adventure.Itemisation.Rolls", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FItemRollTest::RunTest(const FString& Parameters)
{
	UItemCatalog* Catalog = UItemCatalog::CreateDefault(GetTransientPackage());
	FString Error;
	if (!TestTrue(TEXT("Default catalog valid"), Catalog->Validate(Error))) { AddError(Error); return false; }
	TestEqual(TEXT("Expanded weapons, armour, internals, backpacks and power items"), Catalog->Definitions.Num(), 330);
	TestEqual(TEXT("Expanded catalog version"), Catalog->Version, 4);
	const FString Hash = Catalog->Fingerprint();
	UItemCatalog* Reordered = DuplicateObject<UItemCatalog>(Catalog, GetTransientPackage());
	Algo::Reverse(Reordered->Definitions);
	TestEqual(TEXT("Catalog order independent"), Reordered->Fingerprint(), Hash);
	const int32 Budgets[] = {0, 0, 1, 2, 3, 2};
	for (const FItemDefinition& Definition : Catalog->Definitions)
	{
		for (int32 Quality = 0; Quality < 6; ++Quality)
		{
			F_InventoryItem A, B;
			if (!UItemisationLibrary::RollItem(Catalog, Definition.Id, 1234567890123, Definition.UnlockTier, E_Quality(Quality), A, Error) ||
				!UItemisationLibrary::RollItem(Reordered, Definition.Id, 1234567890123, Definition.UnlockTier, E_Quality(Quality), B, Error)) { AddError(Error); return false; }
			TestTrue(TEXT("Same exact roll after reorder"), UItemisationLibrary::SameItem(A, B));
			TestEqual(TEXT("Same resolved damage"), A.Damage, B.Damage);
			TestEqual(TEXT("Same resolved armour"), A.Armor, B.Armor);
			TestEqual(TEXT("Rarity budget"), A.Instance.Perks.Num(), Budgets[Quality]);
			TestEqual(TEXT("Authored signature only for legendary"), A.Instance.Signature, Quality == 5);
			TestFalse(TEXT("Rolled gear cannot stack"), UItemisationLibrary::CanStack(A, B));
			TestTrue(TEXT("Recorded roll validates"), UItemisationLibrary::ValidateItem(A, *Catalog, Error));
			TSet<EItemPerk> Used;
			for (const FItemPerkRoll& Perk : A.Instance.Perks)
			{
				TestTrue(TEXT("Perk compatible with definition"), Definition.Pool.Contains(Perk.Kind));
				TestFalse(TEXT("Perks unique"), Used.Contains(Perk.Kind)); Used.Add(Perk.Kind);
				TestTrue(TEXT("Perk within exact budget bounds"), Perk.Value >= .05f && Perk.Value <= .15f);
			}
		}
	}
	F_InventoryItem A, B;
	FLevelRecipe Recipe;
	TestTrue(TEXT("Seeded loot"), UItemisationLibrary::RollLoot(Catalog, Recipe, 21, A, Error));
	TestTrue(TEXT("Seeded loot repeated"), UItemisationLibrary::RollLoot(Reordered, Recipe, 21, B, Error));
	TestTrue(TEXT("Complete loot identity stable"), A.Instance.Identity == B.Instance.Identity);
	Recipe.Attempt = 1;
	TestTrue(TEXT("Changed retry loot"), UItemisationLibrary::RollLoot(Catalog, Recipe, 21, B, Error));
	TestFalse(TEXT("Complete recipe affects loot identity"), A.Instance.Identity == B.Instance.Identity);
	Recipe.Mission = 91; Recipe.Base = 11;
	TestTrue(TEXT("Endgame has usable loot candidates"), UItemisationLibrary::RollLoot(Catalog, Recipe, 22, B, Error));
	A.Damage += 1;
	TestFalse(TEXT("Altered resolved stat rejected"), UItemisationLibrary::ValidateItem(A, *Catalog, Error));
	TestFalse(TEXT("Locked definition rejected"), UItemisationLibrary::RollItem(Catalog, TEXT("Weapon.Pistol"), 0, 1, E_Quality::Q_Common, A, Error));
	TestFalse(TEXT("Invalid rarity rejected"), UItemisationLibrary::RollItem(Catalog, TEXT("Weapon.Pistol"), 0, 6, E_Quality(255), A, Error));
	TestFalse(TEXT("Negative seed rejected"), UItemisationLibrary::RollItem(Catalog, TEXT("Weapon.Pistol"), -1, 6, E_Quality::Q_Common, A, Error));
	const EItemPerk Duplicate = Reordered->Definitions[0].Pool[0];
	Reordered->Definitions[0].Pool.Add(Duplicate);
	TestFalse(TEXT("Duplicate perks rejected"), Reordered->Validate(Error));
	TestEqual(TEXT("Legendary orange"), UItemisationLibrary::QualityColour(E_Quality::Q_Legendary), F_QualityColours().Legendary);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDemolitionItemTest, "Adventure.Itemisation.DemolitionCharge", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDemolitionItemTest::RunTest(const FString& Parameters)
{
	FString Error;
	UItemCatalog* Catalog = UItemCatalog::CreateDefault(GetTransientPackage());
	UItemCatalog* Charges = UItemCatalog::CreateDemolitionDefault(GetTransientPackage());
	const FString OriginalHash = Catalog->Fingerprint();
	F_InventoryItem First, Repeat, Other, LootBefore, LootAfter;
	FLevelRecipe Recipe;
	if (!TestTrue(TEXT("Charge definition validates"), Charges->Validate(Error)) ||
		!TestTrue(TEXT("Existing loot rolls"), UItemisationLibrary::RollLoot(Catalog, Recipe, 17, LootBefore, Error)) ||
		!TestTrue(TEXT("Charge rolls"), UItemisationLibrary::RollItem(Charges, TEXT("Utility.DemolitionCharge"), 500, 1, E_Quality::Q_Common, First, Error)) ||
		!TestTrue(TEXT("Charge roll repeats"), UItemisationLibrary::RollItem(Charges, TEXT("Utility.DemolitionCharge"), 500, 1, E_Quality::Q_Common, Repeat, Error)) ||
		!TestTrue(TEXT("Second charge rolls"), UItemisationLibrary::RollItem(Charges, TEXT("Utility.DemolitionCharge"), 501, 1, E_Quality::Q_Common, Other, Error)))
	{ AddError(Error); return false; }
	TestEqual(TEXT("Equipment catalog fingerprint unchanged"), Catalog->Fingerprint(), OriginalHash);
	TestTrue(TEXT("Existing loot remains deterministic"), UItemisationLibrary::RollLoot(Catalog, Recipe, 17, LootAfter, Error) && UItemisationLibrary::SameItem(LootBefore, LootAfter));
	TestTrue(TEXT("Repeated charge identity is stable"), UItemisationLibrary::SameItem(First, Repeat));
	TestNotEqual(TEXT("Distinct seeds give distinct identities"), First.Instance.Identity, Other.Instance.Identity);
	TestEqual(TEXT("Charge is consumable"), First.ItemType, E_ItemType::IT_Consumable);
	TestFalse(TEXT("Exact charges never stack"), UItemisationLibrary::CanStack(First, Repeat));
	TestTrue(TEXT("Charge validates against the canonical equipment catalog"), UItemisationLibrary::ValidateItem(First, *Catalog, Error));
	TestFalse(TEXT("Charge is not equippable"), UItemisationLibrary::CanEquip(First, int32(E_EquipmentSlot::ES_Misc), TArray<F_InventoryItem>(), Error));
	TestFalse(TEXT("Charge cannot use another tier"), UItemisationLibrary::RollItem(Charges, First.ID, 500, 2, E_Quality::Q_Common, Repeat, Error));
	TestFalse(TEXT("Charge cannot use another quality"), UItemisationLibrary::RollItem(Charges, First.ID, 500, 1, E_Quality::Q_Rare, Repeat, Error));
	F_InventoryItem Forged = First; Forged.Instance.Identity = Other.Instance.Identity;
	TestFalse(TEXT("Mismatched charge identity rejected"), UItemisationLibrary::ValidateItem(Forged, *Catalog, Error));
	Forged = First; Forged.ItemType = E_ItemType::IT_Equipment;
	TestFalse(TEXT("Forged equipment charge rejected"), UItemisationLibrary::ValidateItem(Forged, *Catalog, Error));
	Forged = First; Forged.Instance.Reserve = 1;
	TestFalse(TEXT("Charge cannot carry ammunition"), UItemisationLibrary::ValidateItem(Forged, *Catalog, Error));
	Forged = First; Forged.Instance = FItemInstance();
	TestFalse(TEXT("Charge cannot masquerade as a legacy item"), UItemisationLibrary::ValidateItem(Forged, *Catalog, Error));
	Forged = First; Forged.MaxStackSize = 10;
	TestFalse(TEXT("Charge cannot carry altered stack metadata"), UItemisationLibrary::ValidateItem(Forged, *Catalog, Error));
	Forged = First; Forged.Health = 25;
	TestFalse(TEXT("Charge cannot carry forged healing"), UItemisationLibrary::ValidateItem(Forged, *Catalog, Error));
	Forged = First; Forged.bIsDropable = false;
	TestFalse(TEXT("Charge cannot change its drop behavior"), UItemisationLibrary::ValidateItem(Forged, *Catalog, Error));
	UItemCatalog* Modified = DuplicateObject<UItemCatalog>(Catalog, GetTransientPackage()); ++Modified->Version;
	TestFalse(TEXT("Unrecognized custom catalog cannot accept charge"), UItemisationLibrary::ValidateItem(First, *Modified, Error));
	F_InventoryItem Shop, SameShop, Chest, Retry;
	if (!TestTrue(TEXT("Deterministic shop charge"), FGeneratedEconomy::DemolitionCharge(Recipe, TEXT("shop"), 0, Shop, Error)) ||
		!TestTrue(TEXT("Repeated shop charge"), FGeneratedEconomy::DemolitionCharge(Recipe, TEXT("shop"), 0, SameShop, Error)) ||
		!TestTrue(TEXT("Independent chest charge"), FGeneratedEconomy::DemolitionCharge(Recipe, TEXT("chest"), 0, Chest, Error)))
	{ AddError(Error); return false; }
	TestTrue(TEXT("Charge source repeats exact identity"), UItemisationLibrary::SameItem(Shop, SameShop));
	TestNotEqual(TEXT("Shop and chest identities differ"), Shop.Instance.Identity, Chest.Instance.Identity);
	Recipe.Attempt = 1;
	TestTrue(TEXT("Retry creates a charge"), FGeneratedEconomy::DemolitionCharge(Recipe, TEXT("shop"), 0, Retry, Error));
	TestNotEqual(TEXT("Full recipe affects source identity"), Shop.Instance.Identity, Retry.Instance.Identity);
	const FGuid RetryIdentity = Retry.Instance.Identity;
	TestFalse(TEXT("Unknown charge source rejected"), FGeneratedEconomy::DemolitionCharge(Recipe, TEXT("enemy"), 0, Retry, Error));
	TestFalse(TEXT("Charge source failure is explicit"), Error.IsEmpty());
	TestEqual(TEXT("Failed source leaves prior identity unchanged"), Retry.Instance.Identity, RetryIdentity);
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemInventoryTest, "Adventure.Itemisation.Inventory", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FItemInventoryTest::RunTest(const FString& Parameters)
{
	FItemWorld Context;
	AGeneratedCampaignController* Owner = Context.World->SpawnActor<AGeneratedCampaignController>();
	AGeneratedCampaignPlayer* Pawn = Context.World->SpawnActor<AGeneratedCampaignPlayer>();
	Owner->Possess(Pawn);
	UBaseInventoryManagementComponent* Manager = NewObject<UBaseInventoryManagementComponent>(Owner);
	UCharacterInventoryComponent* Bag = NewObject<UCharacterInventoryComponent>(Owner); Bag->InitInventory(2);
	Manager->InitialzeInventoryManager(Bag);
	UBaseInventoryComponent* Container = NewObject<UBaseInventoryComponent>(Owner); Container->InitInventory(3);
	UItemCatalog* Catalog = UItemCatalog::CreateDefault(Owner);
	FString Error; F_InventoryItem A, B;
	if (!UItemisationLibrary::RollItem(Catalog, TEXT("Weapon.Pistol"), 17, 6, E_Quality::Q_Rare, A, Error) ||
		!UItemisationLibrary::RollItem(Catalog, TEXT("Weapon.Pistol"), 18, 6, E_Quality::Q_Rare, B, Error)) { AddError(Error); return false; }
	A.Instance.Ammo = 4; A.Instance.Reserve = 7;
	Bag->SetInventoryItem(26, A); Bag->SetInventoryItem(27, B);
	int32 Index; bool Found;
	Bag->GetEmptyInventorySpace(Index, Found); TestFalse(TEXT("Full bag refuses space"), Found);
	Bag->ClearInventoryItem(27); Bag->GetEmptyInventorySpace(Index, Found); TestTrue(TEXT("Freed slot found"), Found);
	Bag->SetInventoryItem(27, B); Bag->GetEmptyInventorySpace(Index, Found); TestFalse(TEXT("Search does not cache stale free slot"), Found);
	Manager->MoveItem(Bag, 26, Container, 0);
	TestTrue(TEXT("Container preserves instance"), UItemisationLibrary::SameItem(Container->Inventory[0], A));
	TestTrue(TEXT("Moved source empty"), Bag->Inventory[26].ID.IsNone());
	Manager->MoveItem(Container, 0, Bag, 27);
	TestTrue(TEXT("Swap preserves first instance"), UItemisationLibrary::SameItem(Bag->Inventory[27], A));
	TestTrue(TEXT("Swap preserves second instance"), UItemisationLibrary::SameItem(Container->Inventory[0], B));
	Manager->EquipItem(Bag, 27, Bag, int32(E_EquipmentSlot::ES_Weapon));
	TestTrue(TEXT("Equipped exact instance"), UItemisationLibrary::SameItem(Bag->Inventory[21], A));
	Manager->UnequipItem(Bag, 21, Container, 0);
	TestTrue(TEXT("Unequip swaps compatible weapon"), UItemisationLibrary::SameItem(Container->Inventory[0], A));
	TestTrue(TEXT("Swap fits vacated equipment slot"), UItemisationLibrary::SameItem(Bag->Inventory[21], B));
	Manager->SplitItem(Container, 0, Container, 1, 1);
	TestTrue(TEXT("Nonstackable split moves whole instance"), UItemisationLibrary::SameItem(Container->Inventory[1], A));
	TestTrue(TEXT("No split duplicate"), Container->Inventory[0].ID.IsNone());
	F_InventoryItem Stack = A; Stack.Instance = FItemInstance(); Stack.ID = TEXT("Test.Stack"); Stack.ItemType = E_ItemType::IT_Consumable; Stack.bStackable = true; Stack.MaxStackSize = 10; Stack.Amount = 4;
	Container->SetInventoryItem(0, Stack); Stack.Amount = 3; Container->SetInventoryItem(2, Stack);
	Manager->SplitItem(Container, 0, Container, 2, 2);
	TestEqual(TEXT("Split source amount"), Container->Inventory[0].Amount, 2);
	TestEqual(TEXT("Split correct destination slot"), Container->Inventory[2].Amount, 5);
	const F_ItemInformation Info = Manager->ItemToItemInfo(A);
	TestTrue(TEXT("UI exact identity"), Info.InstanceId == A.Instance.Identity);
	TestEqual(TEXT("UI exact rarity"), Info.Quality, A.Quality);
	TestEqual(TEXT("Tooltip exact damage"), Info.ToolTip.Damage, A.Damage);
	TestTrue(TEXT("Tooltip exact ammunition"), Info.Details.ToString().Contains(TEXT("Ammo 4/12 | Reserve 7")));
	F_InventoryItem Out; bool Added;
	Manager->TryToAddItemToInventory(A, Bag, Added, Out);
	TestTrue(TEXT("Pickup added to available bag slot"), Added);
	Manager->TryToAddItemToInventory(A, Bag, Added, Out);
	TestFalse(TEXT("Duplicate pickup rejected"), Added);
	Manager->WorldActorStyle = ABaseWorldActor::StaticClass();
	Manager->DropItem(Container, 1);
	ABaseWorldActor* Drop = nullptr;
	for (TActorIterator<ABaseWorldActor> It(Context.World); It; ++It) { if (It->InventoryItem.Instance.Identity == A.Instance.Identity) { Drop = *It; break; } }
	if (!TestNotNull(TEXT("Drop API creates actual world actor"), Drop)) { return false; }
	TestTrue(TEXT("World construction preserves exact dropped instance"), UItemisationLibrary::SameItem(Drop->InventoryItem, A));
	TestTrue(TEXT("Successful drop removes only source"), Container->Inventory[1].ID.IsNone());
	TestTrue(TEXT("Prefix equipment adapter binds"), Pawn->Items->BindEquipmentInventory(Bag));
	Bag->Inventory[21].Instance.Ammo = 0; Bag->Inventory[21].Instance.Reserve = 7;
	TestTrue(TEXT("Prefix reload executes"), Pawn->Items->Reload());
	TestEqual(TEXT("Prefix reload writes ammunition back"), Bag->Inventory[21].Instance.Ammo, 7);
	TestEqual(TEXT("Prefix reload spends reserve"), Bag->Inventory[21].Instance.Reserve, 0);
	const F_ItemInformation Old = Manager->ItemToItemInfo(B);
	TestTrue(TEXT("Hotbar resolves current instance ammunition"), UItemisationLibrary::ResolveToolTip(Old, Bag).Description.ToString().Contains(TEXT("Ammo 7/12 | Reserve 0")));
	const F_InventoryItem PreviousWeapon = Bag->Inventory[21];
	F_InventoryItem High;
	if (!UItemisationLibrary::RollItem(Catalog, TEXT("Weapon.Pistol"), 19, 64, E_Quality::Q_Common, High, Error)) { AddError(Error); return false; }
	Container->SetInventoryItem(1, High);
	Manager->EquipItem(Container, 1, Bag, 21);
	TestTrue(TEXT("Failed requirements preserve source"), UItemisationLibrary::SameItem(Container->Inventory[1], High));
	TestTrue(TEXT("Failed requirements preserve equipped weapon"), UItemisationLibrary::SameItem(Bag->Inventory[21], PreviousWeapon));
	Manager->EquipItem(Bag, 26, Bag, 2);
	TestTrue(TEXT("Wrong-slot equip preserves source"), UItemisationLibrary::SameItem(Bag->Inventory[26], A));
	TestTrue(TEXT("Wrong-slot equip preserves destination"), Bag->Inventory[2].ID.IsNone());
	Bag->SetInventoryItem(27, Stack);
	TestFalse(TEXT("Full bag rejects unequip"), Pawn->Items->UnequipToBag(Bag, 21));
	TestTrue(TEXT("Full-bag rejection retains weapon"), UItemisationLibrary::SameItem(Bag->Inventory[21], PreviousWeapon));
	TestFalse(TEXT("Plain bag cannot become equipment prefix"), Pawn->Items->BindEquipmentInventory(Container));
	High.bIsDropable = false; Container->SetInventoryItem(1, High); Manager->DropItem(Container, 1);
	TestTrue(TEXT("Nondroppable item retained"), UItemisationLibrary::SameItem(Container->Inventory[1], High));
	Bag->ClearInventoryItem(21);
	F_InventoryItem Legacy = Stack; Legacy.ItemType = E_ItemType::IT_Equipment;
	Legacy.Armor = 501.75f; Legacy.Damage = 2.75f; Bag->SetInventoryItem(0, Legacy);
	Legacy.Armor = 1.25f; Legacy.Damage = 3.25f; Bag->SetInventoryItem(2, Legacy);
	Manager->UpdateEquipedStats();
	TestEqual(TEXT("Legacy armour retains uncapped per-item integer calculation"), Manager->Armour, 502);
	TestEqual(TEXT("Legacy damage retains per-item integer calculation"), Manager->Damage, 5);
	FActorSpawnParameters AdapterSpawn; AdapterSpawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AMainGameCharacter* Droid = Context.World->SpawnActor<AMainGameCharacter>(FVector(500, 0, 0), FRotator::ZeroRotator, AdapterSpawn);
	ABaseWeaponActor* OldWeapon = Context.World->SpawnActor<ABaseWeaponActor>();
	if (!TestNotNull(TEXT("Droid adapter fixture"), Droid) || !TestNotNull(TEXT("Legacy weapon fixture"), OldWeapon)) { return false; }
	Bag->DroidCharacter = Droid; Droid->MainHandWeaponReference = OldWeapon;
	UBaseInventoryComponent* Adapter = Bag;
	Adapter->SetInventoryItem(21, A);
	TestTrue(TEXT("Base-pointer mutation refreshes droid equipment"), Droid->Items->Equipment[21].Instance.Identity == A.Instance.Identity);
	TestTrue(TEXT("Rolled weapon disarms legacy actor"), OldWeapon->IsActorBeingDestroyed() && Droid->MainHandWeaponReference == nullptr);
	F_InventoryItem Head;
	if (!UItemisationLibrary::RollItem(Catalog, TEXT("Armour.Human.0"), 20, 1, E_Quality::Q_Common, Head, Error)) { AddError(Error); return false; }
	Droid->Head->SetStaticMesh(A.WorldMesh);
	Adapter->SetInventoryItem(0, Head); Adapter->ClearInventoryItem(0);
	TestTrue(TEXT("Rolled equip and unequip preserve anatomy"), Droid->Head->GetStaticMesh() == A.WorldMesh);
	Adapter->SetInventoryItem(0, Head); Droid->Head->SetStaticMesh(nullptr);
	Legacy.EquipmentMesh = A.WorldMesh; Adapter->SetInventoryItem(0, Legacy);
	TestTrue(TEXT("Real legacy equipment can replace a rolled mesh adapter"), Droid->Head->GetStaticMesh() == A.WorldMesh);
	const TArray<F_InventoryItem> SavedPrefix = Adapter->Inventory;
	TestTrue(TEXT("Base-pointer initialization dispatches to droid"), Adapter->InitInventory(2));
	TestEqual(TEXT("Polymorphic initialization includes prefix once"), Adapter->Inventory.Num(), 28);
	TestTrue(TEXT("Base-pointer loading dispatches to droid"), Adapter->LoadInventoryItems(SavedPrefix, 2));
	TestEqual(TEXT("Polymorphic loading includes prefix once"), Adapter->Inventory.Num(), 28);
	TestTrue(TEXT("Loaded prefix refreshes droid equipment"), Droid->Items->Equipment[21].Instance.Identity == A.Instance.Identity);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemCombatTest, "Adventure.Itemisation.Combat", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FItemCombatTest::RunTest(const FString& Parameters)
{
	FItemWorld Context;
	AGeneratedCampaignController* PC = Context.World->SpawnActor<AGeneratedCampaignController>();
	AGeneratedCampaignPlayer* Pawn = Context.World->SpawnActor<AGeneratedCampaignPlayer>();
	PC->SetAsLocalPlayerController(); PC->Possess(Pawn);
	AGeneratedLevelEnemy* Target = Context.World->SpawnActor<AGeneratedLevelEnemy>(FVector(100, 0, 0), FRotator::ZeroRotator);
	Target->GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	UItemCatalog* Catalog = UItemCatalog::CreateDefault(Pawn); FString Error;
	UItemEquipmentComponent* Items = Pawn->Items;
	for (const FItemDefinition& D : Catalog->Definitions)
	{
		if (D.Family == EItemWeaponFamily::None) { continue; }
		F_InventoryItem Weapon;
		if (!UItemisationLibrary::RollItem(Catalog, D.Id, 123, D.UnlockTier, E_Quality::Q_Common, Weapon, Error)) { AddError(Error); return false; }
		F_InventoryItem Processor, Servo;
		UItemisationLibrary::RollItem(Catalog, TEXT("Internal.0"), 20, D.UnlockTier, E_Quality::Q_Common, Processor, Error);
		UItemisationLibrary::RollItem(Catalog, TEXT("Internal.2"), 21, D.UnlockTier, E_Quality::Q_Common, Servo, Error);
		Items->Equipment[22] = Processor; Items->Equipment[24] = Servo; Items->Equipment[21] = Weapon;
		Items->Energy = 100; Items->AttackWait = Items->ReloadWait = 0; Target->RestoreHealth(10000);
		TestTrue(TEXT("Every weapon can fire with guaranteed internal support"), Items->Attack(Pawn->GetActorLocation(), FVector::ForwardVector, PC));
		TestTrue(TEXT("Every named weapon deals actual damage"), Target->Health < 10000);
		if (Weapon.Instance.Family != EItemWeaponFamily::Cannon)
		{
			const float Expected = Weapon.Damage * (1 + FMath::Min(.3f, (Items->Stats().Strength - 10) * .02f)) * Weapon.Instance.Pellets;
			TestTrue(TEXT("Exact sweep/pellet damage uses equipped stats"), FMath::IsNearlyEqual(10000 - Target->Health, Expected, .01f));
		}
		TestTrue(TEXT("Exact cadence uses equipment handling"), FMath::IsNearlyEqual(Items->AttackWait, Weapon.Instance.Interval / (1 + FMath::Min(.2f, (Items->Stats().Dexterity - 10) * .01f))));
		if (Weapon.Instance.MagazineSize) { TestEqual(TEXT("Shot spends one ammunition"), Items->Equipment[21].Instance.Ammo, Weapon.Instance.Ammo - 1); }
		TestTrue(TEXT("Attack respects interval"), Items->AttackWait > 0);
		TestFalse(TEXT("Repeated immediate attack refused"), Items->Attack(Pawn->GetActorLocation(), FVector::ForwardVector, PC));
		Items->AttackWait = 0;
		if (Weapon.Instance.EnergyCost)
		{
			TestEqual(TEXT("Exact energy spent"), Items->Energy, 100 - Weapon.Instance.EnergyCost);
			Items->Energy = 0; TestFalse(TEXT("Energy weapon cannot fire empty"), Items->Attack(Pawn->GetActorLocation(), FVector::ForwardVector, PC));
		}
		if (Weapon.Instance.MagazineSize)
		{
			Items->Equipment[21].Instance.Ammo = 0;
			TestTrue(TEXT("Reload transfers reserve"), Items->Reload());
			TestEqual(TEXT("Reload magazine capacity"), Items->Equipment[21].Instance.Ammo, Weapon.Instance.MagazineSize);
			TestFalse(TEXT("Attack blocked while reloading"), Items->Attack(Pawn->GetActorLocation(), FVector::ForwardVector, PC));
		}
		Items->AttackWait = Items->ReloadWait = 0;
		TestTrue(TEXT("Install physical battery for every weapon"), Items->InitializePower(123, 100, false));
		const int32 PhysicalAmmo = Items->Equipment[21].Instance.Ammo;
		TestTrue(TEXT("Every weapon fires through physical power bridge"), Items->Attack(Pawn->GetActorLocation(), FVector::ForwardVector, PC));
		TestEqual(TEXT("Physical battery pays weapon and powered module energy"), Items->PowerEquipment[0].Instance.StoredEnergy,
			100 - Weapon.Instance.EnergyCost - (Weapon.Instance.EnergyCost > 0 ? Items->ModuleActionCost() : 0));
		if (Weapon.Instance.MagazineSize) { TestEqual(TEXT("Physical mode preserves ammunition cost"), Items->Equipment[21].Instance.Ammo, PhysicalAmmo - 1); }
		Items->Energy = 0; Items->SyncPower(); Items->AttackWait = 0;
		TestEqual(TEXT("Empty physical battery gates only energy weapons"), Items->Attack(Pawn->GetActorLocation(), FVector::ForwardVector, PC), Weapon.Instance.EnergyCost == 0);
		Items->PhysicalPower = false; Items->PowerEquipment.Empty();
		Items->AttackWait = Items->ReloadWait = 0; Items->Energy = 100;
		Items->Equipment[21].Instance.Ammo = Weapon.Instance.MagazineSize;
		Target->SetActorLocation(FVector(Weapon.Instance.Range + 100, 0, 0)); Target->RestoreHealth(10000);
		TestTrue(TEXT("Weapon can attempt shot at distant target"), Items->Attack(Pawn->GetActorLocation(), FVector::ForwardVector, PC));
		TestEqual(TEXT("Weapon obeys exact range limit"), Target->Health, 10000.f);
		Target->SetActorLocation(FVector(100, 0, 0));
	}
	Items->Equipment.Init(F_InventoryItem(), 26);
	F_InventoryItem High;
	UItemisationLibrary::RollItem(Catalog, TEXT("Weapon.Pistol"), 1, 64, E_Quality::Q_Epic, High, Error);
	High.Strength = High.Dexterity = 50;
	TestFalse(TEXT("Weapon cannot satisfy own requirements"), UItemisationLibrary::CanEquip(High, 21, Items->Equipment, Error));
	F_InventoryItem Armour;
	UItemisationLibrary::RollItem(Catalog, TEXT("Armour.Titaniux.2"), 32, 30, E_Quality::Q_Epic, Armour, Error);
	Items->Equipment[2] = Armour;
	TestTrue(TEXT("Armour mitigates actual incoming damage"), Items->Mitigate(100) < 100 && Items->Mitigate(100) >= 25);
	const float Before = Pawn->Health;
	UGameplayStatics::ApplyDamage(Pawn, 10, Target->GetController(), Target, nullptr);
	TestTrue(TEXT("Pawn uses equipment mitigation"), Pawn->Health > Before - 10 && Pawn->Health < Before);
	F_InventoryItem Module;
	UItemisationLibrary::RollItem(Catalog, TEXT("Internal.1"), 2, 1, E_Quality::Q_Legendary, Module, Error);
	Items->Equipment[23] = Module;
	TestTrue(TEXT("Capacitor and signature raise capacity"), Items->Stats().Capacity >= 145);
	TestTrue(TEXT("Capacitor and signature raise recharge"), Items->Stats().Recharge >= 9);
	Items->Energy = 0; Items->TickComponent(1, LEVELTICK_All, nullptr);
	TestEqual(TEXT("Measured recharge"), Items->Energy, Items->Stats().Recharge);
	F_InventoryItem Sensor;
	UItemisationLibrary::RollItem(Catalog, TEXT("Internal.3"), 3, 1, E_Quality::Q_Common, Sensor, Error);
	const float RangeBeforeSensor = Items->Stats().SensorRange;
	Items->Equipment[25] = Sensor; TestEqual(TEXT("Sensor increases usable scan range by exactly600"), Items->Stats().SensorRange, RangeBeforeSensor + 600);
	const FItemEquipmentStats Once = Items->Stats();
	TestEqual(TEXT("Stat recomputation does not accumulate bonuses"), Items->Stats().Capacity, Once.Capacity);
	Items->Equipment.Init(F_InventoryItem(), 26); Items->Energy = 0; Items->AttackWait = Items->ReloadWait = 0; Target->RestoreHealth(100);
	TestTrue(TEXT("Unarmed recovery always works without resources"), Items->Attack(Pawn->GetActorLocation(), FVector::ForwardVector, PC));
	TestEqual(TEXT("Unarmed deals one sweep hit"), Target->Health, 90.f);
	TestTrue(TEXT("Enable actual campaign power fixture"), Items->InitializePower(456, 0, false));
	Pawn->Tick(0);
	TestEqual(TEXT("Empty battery retains reduced recovery mobility"), Pawn->GetCharacterMovement()->MaxWalkSpeed, 150.f);
	F_InventoryItem Fuel;
	TestTrue(TEXT("Roll automatic-loading fuel"), UItemisationLibrary::RollItem(Catalog, TEXT("Power.Fuel.0"), 789, 1, E_Quality::Q_Common, Fuel, Error));
	Pawn->Bag->SetInventoryItem(0, Fuel);
	Items->TickComponent(2, LEVELTICK_All, nullptr);
	TestEqual(TEXT("Live component auto-loads bag fuel and charges at model rate"), Items->Energy, 10.f);
	TestEqual(TEXT("Auto-loading conserves remaining generator fuel"), Items->PowerEquipment[1].Instance.StoredFuel, 90.f);
	TestEqual(TEXT("Auto-loaded canister retains empty exact instance"), Pawn->Bag->Inventory[0].Instance.StoredFuel, 0.f);
	TestEqual(TEXT("Auto-loaded canister preserves identity"), Pawn->Bag->Inventory[0].Instance.Identity, Fuel.Instance.Identity);
	Pawn->Tick(0);
	TestEqual(TEXT("Charged battery restores normal mobility"), Pawn->GetCharacterMovement()->MaxWalkSpeed, 400.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemSaveTest, "Adventure.Itemisation.Persistence", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FItemSaveTest::RunTest(const FString& Parameters)
{
	UGeneratedCampaignSave* Save = NewObject<UGeneratedCampaignSave>();
	Save->Schema = 2;
	UItemCatalog* Catalog = UItemCatalog::CreateDefault(Save); FString Error;
	Save->Sequence = 1; Save->LayoutHash = TEXT("1234567890123456789012345678901234567890"); Save->Inventory.SetNum(64);
	Save->ItemCatalogHash = Catalog->Fingerprint(); Save->PlayerTransform = FTransform(FVector(0, 0, 90));
	UItemisationLibrary::RollItem(Catalog, TEXT("Weapon.Pistol"), 55, 6, E_Quality::Q_Rare, Save->Equipment[21], Error);
	Save->Equipment[21].Instance.Ammo = 3; Save->Equipment[21].Instance.Reserve = 7; Save->Energy = 22; Save->AttackWait = .2f; Save->ReloadWait = .75f;
	UItemisationLibrary::RollItem(Catalog, TEXT("Internal.1"), 56, 6, E_Quality::Q_Legendary, Save->Inventory[63], Error);
	TestTrue(TEXT("Seal exact state"), Save->Seal(Error));
	if (!TestTrue(TEXT("Validate exact state"), Save->Validate(Error))) { AddError(Error); }
	TArray<uint8> Memory; TestTrue(TEXT("Serialize item state"), UGameplayStatics::SaveGameToMemory(Save, Memory));
	UGeneratedCampaignSave* Loaded = Cast<UGeneratedCampaignSave>(UGameplayStatics::LoadGameFromMemory(Memory));
	if (!TestNotNull(TEXT("Load typed save"), Loaded)) { return false; }
	if (!TestTrue(TEXT("Serialized rolls/checksum remain valid"), Loaded->Validate(Error))) { AddError(Error); }
	TestTrue(TEXT("Last bag slot retained"), Loaded->Inventory[63].Instance.Identity == Save->Inventory[63].Instance.Identity);
	TestEqual(TEXT("Ammo not refilled"), Loaded->Equipment[21].Instance.Ammo, 3);
	TestEqual(TEXT("Reserve not refilled"), Loaded->Equipment[21].Instance.Reserve, 7);
	TestEqual(TEXT("Energy not refilled"), Loaded->Energy, 22.f);
	TestEqual(TEXT("Attack cooldown retained"), Loaded->AttackWait, .2f);
	TestEqual(TEXT("Reload cooldown retained"), Loaded->ReloadWait, .75f);
	Loaded->Inventory[0] = Loaded->Equipment[21]; Loaded->Seal(Error); TestFalse(TEXT("Duplicate identity rejected despite fresh checksum"), Loaded->Validate(Error));
	Loaded->Inventory[0] = F_InventoryItem(); Loaded->Equipment[21].Damage += 1; Loaded->Seal(Error); TestFalse(TEXT("Forged stats rejected despite fresh checksum"), Loaded->Validate(Error));
	Save->Schema = 1; Save->Inventory.Init(F_InventoryItem(), 64);
	F_InventoryItem Legacy; Legacy.ID = TEXT("GeneratedSupplies2"); Legacy.Icon = Catalog->Definitions[0].Icon; Legacy.WorldMesh = Catalog->Definitions[0].Mesh;
	Save->Inventory[63] = Legacy;
	Save->Seal(Error); const FString LegacyChecksum = Save->Checksum;
	Save->Equipment.Init(F_InventoryItem(), 26); Save->ItemCatalogHash = TEXT("ignored by original projection"); Save->Energy = 99;
	TestTrue(TEXT("Original checksum ignores only additive new fields"), Save->Validate(Error));
	TestEqual(TEXT("Legacy checksum unmodified before migration"), Save->Checksum, LegacyChecksum);
	if (!TestTrue(TEXT("Supported legacy migration"), Save->Migrate(Error))) { AddError(Error); }
	TestEqual(TEXT("Migrated schema"), Save->Schema, 2);
	TestEqual(TEXT("All 64 legacy slots retained"), Save->Inventory.Num(), 64);
	TestEqual(TEXT("Legacy item not rerolled"), Save->Inventory[63].Instance.Version, 0);
	TestEqual(TEXT("Legacy definition retained"), Save->Inventory[63].ID, Legacy.ID);
	TestTrue(TEXT("Migration grants starter without consuming bag space"), Save->Equipment[21].Instance.Version == 1);
	Save->Schema = 1; Save->Inventory[0] = Legacy; Save->Inventory[0].ID = TEXT("UnknownLegacy"); Save->Seal(Error);
	TestFalse(TEXT("Unknown legacy metadata rejected"), Save->Migrate(Error));
	TestEqual(TEXT("Failed migration does not change schema"), Save->Schema, 1);
	return true;
}
#endif
