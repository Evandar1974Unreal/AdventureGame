#include "Itemisation.h"
#include "DroidInstructions.h"
#include "BaseInventoryComponent.h"
#include "CharacterInventoryComponent.h"
#include "LevelRecipe.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "Engine/Texture2D.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Character.h"
#include "GameFramework/Controller.h"
#include "UObject/ConstructorHelpers.h"
#include "Net/UnrealNetwork.h"

namespace
{
	constexpr int32 ItemVersion = 1;
	const FName DemolitionChargeId(TEXT("Utility.DemolitionCharge"));
	int32 PerkCount(E_Quality Quality)
	{
		const int32 Counts[] = {0, 0, 1, 2, 3, 2};
		return Counts[static_cast<uint8>(Quality)];
	}
	const TCHAR* PerkName(EItemPerk Kind)
	{
		const TCHAR* Names[] = {TEXT("Reinforced Edge"), TEXT("Balanced Grip"), TEXT("Efficient Discharge"), TEXT("Reinforced Plating"),
			TEXT("Servo Assist"), TEXT("Articulated Joints"), TEXT("Deep Capacitor"), TEXT("Rapid Recharge"), TEXT("Wideband Sensor")};
		return Names[static_cast<uint8>(Kind)];
	}
	FString DefinitionRecord(const FItemDefinition& D)
	{
		FString Out = FString::Printf(TEXT("%s|%s|%d|%d|%d|%.9g|%.9g|%.9g|%.9g|%.9g|%d|%d|%s|%s"),
			*D.Id.ToString(), *D.Name.BuildSourceString(), int32(D.Slot), int32(D.Family), D.UnlockTier, D.Damage, D.Armour,
			D.Range, D.Interval, D.EnergyCost, D.Pellets, D.Magazine, *GetPathNameSafe(D.Icon), *GetPathNameSafe(D.Mesh));
		TArray<EItemPerk> Pool = D.Pool;
		Pool.Sort([](EItemPerk A, EItemPerk B) { return uint8(A) < uint8(B); });
		for (EItemPerk P : Pool) { Out += FString::Printf(TEXT("|%d"), int32(P)); }
		return Out;
	}
	FGuid InstanceIdentity(const FString& Text)
	{
		const FString Hash = FLevelArchitect::Digest(Text);
		return FGuid(FCString::Strtoui64(*Hash.Mid(0, 8), nullptr, 16), FCString::Strtoui64(*Hash.Mid(8, 8), nullptr, 16),
			FCString::Strtoui64(*Hash.Mid(16, 8), nullptr, 16), FCString::Strtoui64(*Hash.Mid(24, 8), nullptr, 16));
	}
}

bool UItemCatalog::Validate(FString& Error) const
{
	if (Version < 1 || Definitions.IsEmpty()) { Error = TEXT("Item catalog has no version or definitions."); return false; }
	TSet<FName> Ids;
	for (const FItemDefinition& D : Definitions)
	{
		if (D.Id.IsNone() || Ids.Contains(D.Id) || D.Name.IsEmpty() || !D.Icon || !D.Mesh || uint8(D.Slot) >= uint8(E_EquipmentSlot::ES_TotalCount) ||
			uint8(D.Family) > uint8(EItemWeaponFamily::Spray) || D.UnlockTier < 1 || D.UnlockTier > 64 || !FMath::IsFinite(D.Damage) || D.Damage < 0 || D.Damage > 1000 ||
			!FMath::IsFinite(D.Armour) || D.Armour < 0 || D.Armour > 100 || !FMath::IsFinite(D.Range) || D.Range < 50 || D.Range > 10000 ||
			!FMath::IsFinite(D.Interval) || D.Interval < 0.1f || D.Interval > 5 || !FMath::IsFinite(D.EnergyCost) || D.EnergyCost < 0 || D.EnergyCost > 100 ||
			D.Pellets < 1 || D.Pellets > 8 || D.Magazine < 0 || D.Magazine > 100 ||
			((D.Slot == E_EquipmentSlot::ES_Weapon) != (D.Family != EItemWeaponFamily::None)) || D.Pool.Num() < 3)
		{
			Error = FString::Printf(TEXT("Invalid item definition %s (metadata, assets or bounds)."), *D.Id.ToString()); return false;
		}
		Ids.Add(D.Id);
		TSet<EItemPerk> Perks;
		for (EItemPerk P : D.Pool)
		{
			const bool Weapon = D.Family != EItemWeaponFamily::None;
			const bool Compatible = Weapon ? (P == EItemPerk::Damage || P == EItemPerk::Cadence || P == EItemPerk::Efficiency || P == EItemPerk::Servo || P == EItemPerk::Articulation) :
				(P == EItemPerk::Plating || P == EItemPerk::Servo || P == EItemPerk::Articulation || P == EItemPerk::Capacity || P == EItemPerk::Recharge || P == EItemPerk::Sensor);
			if (!Compatible || Perks.Contains(P)) { Error = TEXT("Duplicate or incompatible item perk."); return false; }
			Perks.Add(P);
		}
	}
	return true;
}

FString UItemCatalog::Fingerprint() const
{
	TArray<FString> Rows;
	for (const FItemDefinition& D : Definitions) { Rows.Add(DefinitionRecord(D)); }
	Rows.Sort();
	return FLevelArchitect::Digest(FString::Printf(TEXT("Items:%d:%d\n"), ItemVersion, Version) + FString::Join(Rows, TEXT("\n")));
}

UItemCatalog* UItemCatalog::CreateDefault(UObject* Outer)
{
	UItemCatalog* Catalog = CreateVersion3Default(Outer);
	Catalog->Version = 4;
	const FItemDefinition Art = Catalog->Definitions.Last();
	struct FWeapon { const TCHAR* Name; EItemWeaponFamily Family; int32 Tier; float Damage, Range, Interval, Cost; int32 Magazine; };
	const FWeapon Weapons[] = {
		{TEXT("Salvage Cutter"), EItemWeaponFamily::Blade, 1, 10, 220, .5f, 0, 0},
		{TEXT("Impact Baton"), EItemWeaponFamily::Brawling, 2, 22, 150, .9f, 0, 0},
		{TEXT("Breach Cleaver"), EItemWeaponFamily::Blade, 5, 40, 230, 1.2f, 0, 0},
		{TEXT("Service Sidearm"), EItemWeaponFamily::Handgun, 6, 15, 1800, .4f, 0, 18},
		{TEXT("Heavy Revolver"), EItemWeaponFamily::Handgun, 8, 38, 2200, 1.f, 0, 6},
		{TEXT("Patrol Carbine"), EItemWeaponFamily::Rifle, 9, 23, 3300, .45f, 0, 24},
		{TEXT("Compact Repeater"), EItemWeaponFamily::Automatic, 12, 7, 1800, .15f, 0, 40},
		{TEXT("Survey Beam"), EItemWeaponFamily::Laser, 15, 22, 6500, .8f, 7, 0},
		{TEXT("Breach Cannon"), EItemWeaponFamily::Cannon, 18, 60, 4200, 1.8f, 0, 2},
		{TEXT("Arc Sprayer"), EItemWeaponFamily::Spray, 21, 8, 750, .2f, 6, 0}
	};
	for (const FWeapon& W : Weapons)
	{
		FItemDefinition D;
		D.Id = FName(*FString::Printf(TEXT("Weapon.%s"), W.Name)); D.Name = FText::FromString(W.Name);
		D.Family = W.Family; D.UnlockTier = W.Tier; D.Damage = W.Damage; D.Range = W.Range;
		D.Interval = W.Interval; D.EnergyCost = W.Cost; D.Magazine = W.Magazine;
		D.Pool = {EItemPerk::Damage, EItemPerk::Cadence, EItemPerk::Servo, EItemPerk::Articulation};
		if (W.Cost > 0) { D.Pool.Add(EItemPerk::Efficiency); }
		D.Icon = Art.Icon; D.Mesh = Art.Mesh; Catalog->Definitions.Add(D);
	}
	const TCHAR* Profiles[] = {TEXT("Scout Shell"), TEXT("Security Plating"), TEXT("Industrial Carapace")};
	const int32 Tiers[] = {2, 8, 17};
	const float Ratings[] = {4, 9, 16};
	for (int32 Profile = 0; Profile < UE_ARRAY_COUNT(Profiles); ++Profile)
	{
		for (int32 Slot = 0; Slot < int32(E_EquipmentSlot::ES_Weapon); ++Slot)
		{
			FItemDefinition D;
			D.Id = FName(*FString::Printf(TEXT("Armour.%s.%d"), Profiles[Profile], Slot));
			D.Name = FText::FromString(FString::Printf(TEXT("%s %s"), Profiles[Profile], *StaticEnum<E_EquipmentSlot>()->GetNameStringByValue(Slot).RightChop(3)));
			D.Slot = E_EquipmentSlot(Slot); D.UnlockTier = Tiers[Profile]; D.Armour = Ratings[Profile];
			D.Pool = {EItemPerk::Plating, EItemPerk::Servo, EItemPerk::Articulation};
			D.Icon = Art.Icon; D.Mesh = Art.Mesh; Catalog->Definitions.Add(D);
		}
	}
	return Catalog;
}

UItemCatalog* UItemCatalog::CreateDemolitionDefault(UObject* Outer)
{
	UItemCatalog* Catalog = NewObject<UItemCatalog>(Outer);
	Catalog->Version = 1;
	FItemDefinition Charge;
	Charge.Id = DemolitionChargeId; Charge.Name = FText::FromString(TEXT("Demolition Charge"));
	Charge.Slot = E_EquipmentSlot::ES_Misc;
	Charge.Pool = {EItemPerk::Capacity, EItemPerk::Recharge, EItemPerk::Sensor};
	Charge.Icon = LoadObject<UTexture2D>(nullptr, TEXT("/Engine/EngineResources/WhiteSquareTexture.WhiteSquareTexture"));
	Charge.Mesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	Catalog->Definitions.Add(MoveTemp(Charge));
	return Catalog;
}

UItemCatalog* UItemCatalog::CreateVersion3Default(UObject* Outer)
{
	UItemCatalog* Catalog = CreateVersion2Default(Outer);
	Catalog->Version = 3;
	const FItemDefinition Art = Catalog->Definitions.Last();
	const TCHAR* Types[] = {TEXT("Battery"), TEXT("Generator"), TEXT("ExternalBattery"), TEXT("Fuel")};
	for (int32 Type = 0; Type < 4; ++Type)
	{
		for (int32 Model = 0; Model < 4; ++Model)
		{
			FItemDefinition D;
			D.Id = FName(*FString::Printf(TEXT("Power.%s.%d"), Types[Type], Model));
			D.Name = FText::FromString(FString::Printf(TEXT("%s MK%d"), Types[Type], Model + 1));
			D.Slot = E_EquipmentSlot::ES_Misc; D.UnlockTier = 1 + Model * 8;
			D.Pool = {EItemPerk::Capacity, EItemPerk::Recharge, EItemPerk::Sensor}; D.Icon = Art.Icon; D.Mesh = Art.Mesh;
			Catalog->Definitions.Add(D);
		}
	}
	return Catalog;
}

UItemCatalog* UItemCatalog::CreateVersion2Default(UObject* Outer)
{
	UItemCatalog* Catalog = NewObject<UItemCatalog>(Outer);
	Catalog->Version = 2;
	UTexture2D* Icon = LoadObject<UTexture2D>(nullptr, TEXT("/Engine/EngineResources/WhiteSquareTexture.WhiteSquareTexture"));
	UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	struct FWeapon { const TCHAR* Name; EItemWeaponFamily Family; int32 Tier; float Damage, Range, Interval, Cost; int32 Pellets, Magazine; };
	const FWeapon Weapons[] = {
		{TEXT("Knuckle-Duster"), EItemWeaponFamily::Brawling, 1, 12, 170, .65f, 0, 1, 0}, {TEXT("Battle-Glove"), EItemWeaponFamily::Brawling, 2, 17, 180, .55f, 0, 1, 0},
		{TEXT("War-Blade"), EItemWeaponFamily::Blade, 3, 20, 240, .7f, 0, 1, 0}, {TEXT("Light-Blade"), EItemWeaponFamily::Blade, 4, 23, 260, .55f, 0, 1, 0}, {TEXT("Fire-Axe"), EItemWeaponFamily::Blade, 5, 35, 260, .95f, 0, 1, 0},
		{TEXT("Pistol"), EItemWeaponFamily::Handgun, 6, 18, 2000, .55f, 0, 1, 12}, {TEXT("Colt"), EItemWeaponFamily::Handgun, 7, 21, 2200, .5f, 0, 1, 14}, {TEXT("Magnum"), EItemWeaponFamily::Handgun, 8, 32, 2500, .85f, 0, 1, 8},
		{TEXT("Rifle"), EItemWeaponFamily::Rifle, 9, 28, 4000, .6f, 0, 1, 20}, {TEXT("Shotgun"), EItemWeaponFamily::Rifle, 10, 12, 1400, .95f, 0, 5, 6}, {TEXT("Hunter"), EItemWeaponFamily::Rifle, 11, 23, 4500, .85f, 0, 2, 12},
		{TEXT("Uzie"), EItemWeaponFamily::Automatic, 12, 8, 2400, .18f, 0, 1, 30}, {TEXT("Rapedo"), EItemWeaponFamily::Automatic, 13, 10, 2600, .2f, 0, 1, 36}, {TEXT("Booster"), EItemWeaponFamily::Automatic, 14, 6, 2800, .3f, 0, 3, 30},
		{TEXT("Hand-Laser"), EItemWeaponFamily::Laser, 15, 30, 5000, .65f, 12, 1, 0}, {TEXT("Lyte-Zapper"), EItemWeaponFamily::Laser, 16, 24, 5500, .45f, 10, 1, 0}, {TEXT("Ion-Pulse"), EItemWeaponFamily::Laser, 17, 42, 6000, .85f, 18, 1, 0},
		{TEXT("Mono-Cannon"), EItemWeaponFamily::Cannon, 18, 42, 6000, 1.2f, 0, 1, 4}, {TEXT("A51-Launcher"), EItemWeaponFamily::Cannon, 19, 55, 6500, 1.6f, 0, 1, 3}, {TEXT("Twin-Cannon"), EItemWeaponFamily::Cannon, 20, 28, 6000, 1.2f, 0, 2, 4},
		{TEXT("Airosoll"), EItemWeaponFamily::Spray, 21, 10, 600, .25f, 8, 1, 0}, {TEXT("Acid-Dispenser"), EItemWeaponFamily::Spray, 22, 14, 550, .35f, 10, 1, 0}, {TEXT("Flame-Thrower"), EItemWeaponFamily::Spray, 23, 12, 650, .25f, 12, 1, 0}
	};
	for (const FWeapon& W : Weapons)
	{
		FItemDefinition D;
		D.Id = FName(*FString::Printf(TEXT("Weapon.%s"), W.Name)); D.Name = FText::FromString(W.Name); D.Family = W.Family; D.UnlockTier = W.Tier;
		D.Damage = W.Damage; D.Range = W.Range; D.Interval = W.Interval; D.EnergyCost = W.Cost; D.Pellets = W.Pellets; D.Magazine = W.Magazine;
		D.Pool = {EItemPerk::Damage, EItemPerk::Cadence, EItemPerk::Servo, EItemPerk::Articulation};
		if (W.Cost > 0) { D.Pool.Add(EItemPerk::Efficiency); }
		D.Icon = Icon; D.Mesh = Mesh; Catalog->Definitions.Add(D);
	}
	const TCHAR* Profiles[] = {TEXT("Human"), TEXT("Tindron"), TEXT("Coppator"), TEXT("Bronzite"), TEXT("Ironide"), TEXT("Cromize"), TEXT("Silvosh"), TEXT("Rosteeld"), TEXT("Stenforcer"), TEXT("Titaniux")};
	for (int32 Profile = 0; Profile < UE_ARRAY_COUNT(Profiles); ++Profile)
	{
		for (int32 Slot = 0; Slot < int32(E_EquipmentSlot::ES_Weapon); ++Slot)
		{
			FItemDefinition D;
			D.Id = FName(*FString::Printf(TEXT("Armour.%s.%d"), Profiles[Profile], Slot));
			D.Name = FText::FromString(FString::Printf(TEXT("%s %s"), Profiles[Profile], *StaticEnum<E_EquipmentSlot>()->GetNameStringByValue(Slot).RightChop(3)));
			D.Slot = E_EquipmentSlot(Slot); D.UnlockTier = 1 + Profile * 3; D.Armour = 3 + Profile * 2;
			D.Pool = {EItemPerk::Plating, EItemPerk::Servo, EItemPerk::Articulation}; D.Icon = Icon; D.Mesh = Mesh;
			Catalog->Definitions.Add(D);
		}
	}
	const TCHAR* Devices[] = {TEXT("Targeting Processor"), TEXT("Capacitor Module"), TEXT("Servo Upgrade"), TEXT("Survey Sensor")};
	for (int32 I = 0; I < 4; ++I)
	{
		FItemDefinition D;
		D.Id = FName(*FString::Printf(TEXT("Internal.%d"), I)); D.Name = FText::FromString(Devices[I]); D.Slot = E_EquipmentSlot(int32(E_EquipmentSlot::ES_Accessory) + I);
		D.Pool = {EItemPerk::Capacity, EItemPerk::Recharge, EItemPerk::Sensor, EItemPerk::Servo, EItemPerk::Articulation};
		D.Icon = Icon; D.Mesh = Mesh; Catalog->Definitions.Add(D);
	}
	for (int32 Pack = 0; Pack < 4; ++Pack)
	{
		FItemDefinition D;
		D.Id = FName(*FString::Printf(TEXT("Backpack.%d"), Pack));
		D.Name = FText::FromString(FString::Printf(TEXT("Backpack MK%d"), Pack + 1));
		D.Slot = E_EquipmentSlot::ES_Misc; D.UnlockTier = 1 + Pack * 8;
		D.Pool = {EItemPerk::Capacity, EItemPerk::Recharge, EItemPerk::Sensor};
		D.Icon = Icon; D.Mesh = Mesh; Catalog->Definitions.Add(D);
	}
	return Catalog;
}

UItemCatalog* UItemCatalog::CreateLegacyDefault(UObject* Outer)
{
	UItemCatalog* Catalog = CreateVersion2Default(Outer);
	Catalog->Version = 1;
	Catalog->Definitions.RemoveAll([](const FItemDefinition& D) { return D.Id.ToString().StartsWith(TEXT("Backpack.")); });
	return Catalog;
}

bool UItemCatalog::AcceptsFingerprint(const FString& Hash) const
{
	if (Hash == Fingerprint()) { return true; }
	const UItemCatalog* Current = CreateDefault(GetTransientPackage());
	if (Fingerprint() != Current->Fingerprint()) { return false; }
	return Hash == CreateLegacyDefault(GetTransientPackage())->Fingerprint() ||
		Hash == CreateVersion2Default(GetTransientPackage())->Fingerprint() ||
		Hash == CreateVersion3Default(GetTransientPackage())->Fingerprint();
}

int32 UItemisationLibrary::BackpackCapacity(const F_InventoryItem& Pack)
{
	for (int32 Index = 0; Index < 4; ++Index)
	{
		if (Pack.ID == FName(*FString::Printf(TEXT("Backpack.%d"), Index)) && Pack.Instance.Version && Pack.Icon && Pack.EquipmentSlot == E_EquipmentSlot::ES_Misc)
		{ return 80 + 16 * Index; }
	}
	return 0;
}

int32 UItemisationLibrary::BagCapacity(const TArray<F_InventoryItem>& Equipment)
{
	const int32 Slot = int32(E_EquipmentSlot::ES_Misc);
	return Equipment.IsValidIndex(Slot) ? FMath::Max(64, BackpackCapacity(Equipment[Slot])) : 64;
}

bool UItemisationLibrary::RollItem(UItemCatalog* Catalog, FName Definition, int64 Seed, int32 Tier, E_Quality Quality, F_InventoryItem& Item, FString& Error)
{
	if (!Catalog || !Catalog->Validate(Error) || Seed < 0 || Tier < 1 || Tier > 64 || uint8(Quality) > uint8(E_Quality::Q_Legendary))
	{
		if (Error.IsEmpty()) { Error = TEXT("Invalid item roll seed, tier, quality or catalog."); } return false;
	}
	const FItemDefinition* D = Catalog->Definitions.FindByPredicate([Definition](const FItemDefinition& Row) { return Row.Id == Definition; });
	if (!D || Tier < D->UnlockTier) { Error = TEXT("Item definition is missing or not unlocked at this tier."); return false; }
	if (Definition == DemolitionChargeId && (Catalog->Fingerprint() != UItemCatalog::CreateDemolitionDefault(GetTransientPackage())->Fingerprint() || Tier != 1 || Quality != E_Quality::Q_Common))
	{ Error = TEXT("Demolition charges require their canonical definition, tier and quality."); return false; }
	F_InventoryItem Out;
	Out.ID = D->Id; Out.Icon = D->Icon; Out.WorldMesh = D->Mesh; Out.Name = FName(*D->Name.ToString()); Out.Quality = Quality;
	Out.ItemType = E_ItemType::IT_Equipment; Out.EquipmentSlot = D->Slot; Out.EquipmentSlotType = E_EquipmentSlotType(D->Slot);
	Out.EquipmentType = D->Family != EItemWeaponFamily::None ? E_EquipmentType::ET_Weapon : int32(D->Slot) < int32(E_EquipmentSlot::ES_Weapon) ? E_EquipmentType::ET_Armor :
		D->Slot == E_EquipmentSlot::ES_Accessory ? E_EquipmentType::ET_Accessory : D->Slot == E_EquipmentSlot::ES_Module ? E_EquipmentType::ET_Module : D->Slot == E_EquipmentSlot::ES_Upgrade ? E_EquipmentType::ET_Upgrade : E_EquipmentType::ET_Misc;
	FItemInstance& I = Out.Instance;
	I.Version = ItemVersion; I.CatalogHash = Catalog->Fingerprint(); I.Seed = Seed; I.Tier = Tier; I.Mark = FMath::Clamp(1 + (Tier - D->UnlockTier) / 3, 1, 8); I.Family = D->Family;
	I.Identity = InstanceIdentity(FString::Printf(TEXT("%s|%s|%lld|%d|%d"), *I.CatalogHash, *Out.ID.ToString(), Seed, Tier, int32(Quality)));
	FLevelRandom Random(uint32(Seed) ^ uint32(uint64(Seed) >> 32) ^ I.Identity.A ^ 0x4954454du);
	const float Scale = (1 + .035f * (Tier - D->UnlockTier)) * (.9f + Random.Below(21) * .01f) * (Quality == E_Quality::Q_Poor ? .8f : 1 + .04f * int32(Quality));
	Out.Damage = D->Damage * Scale; Out.Armor = D->Armour * Scale;
	I.Range = D->Range; I.Interval = D->Interval; I.EnergyCost = D->EnergyCost; I.Pellets = D->Pellets; I.MagazineSize = D->Magazine; I.Ammo = D->Magazine; I.Reserve = D->Magazine * 3;
	TArray<EItemPerk> Pool = D->Pool;
	Pool.Sort([](EItemPerk A, EItemPerk B) { return uint8(A) < uint8(B); });
	for (int32 P = 0; P < PerkCount(Quality); ++P)
	{
		const int32 Index = Random.Below(Pool.Num());
		static constexpr float Magnitudes[] = {.05f, .06f, .07f, .08f, .09f, .10f, .11f, .12f, .13f, .14f, .15f};
		FItemPerkRoll Roll; Roll.Kind = Pool[Index]; Roll.Value = Magnitudes[Random.Below(UE_ARRAY_COUNT(Magnitudes))];
		I.Perks.Add(Roll); Pool.RemoveAt(Index);
		switch (Roll.Kind)
		{
		case EItemPerk::Damage: Out.Damage *= 1 + Roll.Value; break;
		case EItemPerk::Cadence: I.Interval /= 1 + Roll.Value; break;
		case EItemPerk::Efficiency: I.EnergyCost *= 1 - Roll.Value; break;
		case EItemPerk::Plating: Out.Armor *= 1 + Roll.Value; break;
		case EItemPerk::Servo: Out.Strength += FMath::RoundToInt(Roll.Value * 20); break;
		case EItemPerk::Articulation: Out.Dexterity += FMath::RoundToInt(Roll.Value * 20); break;
		default: break;
		}
	}
	I.Signature = Quality == E_Quality::Q_Legendary;
	if (Out.ID == DemolitionChargeId) { Out.ItemType = E_ItemType::IT_Consumable; }
	if (PowerKind(Out) >= 0)
	{
		Out.ItemType = E_ItemType::IT_Misc;
		if (PowerKind(Out) == 0 || PowerKind(Out) == 2) { I.StoredEnergy = PowerCapacity(Out); }
		if (PowerKind(Out) == 3) { I.StoredFuel = PowerCapacity(Out); }
	}
	Out.Description = DescribeItem(Out);
	Item = MoveTemp(Out); return true;
}

bool UItemisationLibrary::RollLoot(UItemCatalog* Catalog, const FLevelRecipe& Recipe, int32 PlacementId, F_InventoryItem& Item, FString& Error)
{
	int32 LevelSeed = 0;
	if (!Catalog || !Catalog->Validate(Error) || !Recipe.GetSeed(LevelSeed, Error) || PlacementId < 0) { if (Error.IsEmpty()) { Error = TEXT("Invalid loot identity."); } return false; }
	const int32 Tier = FMath::Clamp(1 + (LevelSeed - 1) / 2, 1, 64);
	const FGuid LootIdentity = InstanceIdentity(Recipe.Canonical() + FString::Printf(TEXT("|%d|"), PlacementId) + Catalog->Fingerprint());
	FLevelRandom Choice(LootIdentity.A ^ LootIdentity.B ^ LootIdentity.C ^ LootIdentity.D);
	TArray<const FItemDefinition*> Candidates;
	const int32 Category = Choice.Below(4);
	for (const FItemDefinition& D : Catalog->Definitions)
	{
		const bool Match = Category < 2 ? D.Family != EItemWeaponFamily::None : Category == 2 ? int32(D.Slot) < int32(E_EquipmentSlot::ES_Weapon) : int32(D.Slot) > int32(E_EquipmentSlot::ES_Weapon);
		if (Match && D.UnlockTier <= Tier && (D.Family == EItemWeaponFamily::None || D.UnlockTier >= FMath::Max(1, FMath::Min(Tier, 23) - 8))) { Candidates.Add(&D); }
	}
	Candidates.Sort([](const FItemDefinition& A, const FItemDefinition& B) { return A.Id.LexicalLess(B.Id); });
	if (Candidates.IsEmpty()) { Error = TEXT("No compatible loot definitions at this tier."); return false; }
	const FName Id = Candidates[Choice.Below(Candidates.Num())]->Id;
	const int32 Draw = Choice.Below(1000);
	const E_Quality Quality = Draw < 400 ? E_Quality::Q_Common : Draw < 720 ? E_Quality::Q_Uncommon : Draw < 910 ? E_Quality::Q_Rare : Draw < 990 ? E_Quality::Q_Epic : E_Quality::Q_Legendary;
	const int64 RollSeed = int64(((uint64(LootIdentity.C) << 32) | Choice.Next()) & uint64(MAX_int64));
		return RollItem(Catalog, Id, RollSeed, Tier, Quality, Item, Error);
}

FText UItemisationLibrary::DescribeItem(const F_InventoryItem& Item)
{
	if (!Item.Instance.Version) { return Item.Description; }
	if (Item.ID == DemolitionChargeId) { return FText::FromString(TEXT("A demolition charge for the base generator.")); }
	const FItemInstance& I = Item.Instance;
	const TCHAR* Rarities[] = {TEXT("Poor"), TEXT("Common"), TEXT("Uncommon"), TEXT("Rare"), TEXT("Epic"), TEXT("Legendary")};
	if (uint8(Item.Quality) > 5) { return FText::FromString(TEXT("Invalid rarity")); }
	if (PowerKind(Item) >= 0)
	{
		const FString Plant = PowerKind(Item) == 1 ? PowerPlantType(Item).ToString() : Item.Name.ToString();
		return FText::FromString(FString::Printf(TEXT("%s | Energy %.2f/%.0f | Fuel %.2f | Output %.0f/s\nPowers movement, energy weapons and sensor/plugins.\nRight click: equip/refuel/recharge. Shift-right click: charge portable battery."),
			*Plant, I.StoredEnergy, PowerCapacity(Item), I.StoredFuel, GeneratorRate(Item)));
	}
	FString Text = FString::Printf(TEXT("%s | Tier %d | Mark %d\nDamage %.1f | Armour %.1f | STR +%d DEX +%d"), Rarities[uint8(Item.Quality)], I.Tier, I.Mark, Item.Damage, Item.Armor, Item.Strength, Item.Dexterity);
	if (I.Family != EItemWeaponFamily::None)
	{
		Text += FString::Printf(TEXT("\nRange %.0f | Interval %.2fs | Energy %.1f"), I.Range, I.Interval, I.EnergyCost);
		if (I.MagazineSize) { Text += FString::Printf(TEXT("\nAmmo %d/%d | Reserve %d"), I.Ammo, I.MagazineSize, I.Reserve); }
	}
	for (const FItemPerkRoll& P : I.Perks) { if (uint8(P.Kind) <= uint8(EItemPerk::Sensor)) { Text += FString::Printf(TEXT("\n%s: %.0f%%"), PerkName(P.Kind), P.Value * 100); } }
	if (I.Signature) { Text += I.Family != EItemWeaponFamily::None ? TEXT("\nSignature: Echo Strike (+25% sweep / extra pellet)") : TEXT("\nSignature: Reserve Core (+20 capacity, +2 recharge)"); }
	if (I.Family != EItemWeaponFamily::None) { Text += FString::Printf(TEXT("\nRequires STR and DEX %d (excluding this weapon)"), FMath::Min(10 + (I.Tier - 1) / 8, 15)); }
	else if (Item.EquipmentSlot == E_EquipmentSlot::ES_Accessory)
	{
		Text += FString::Printf(TEXT("\nProcessor: +5 Dexterity | Instructions %d/%d"), I.Program.Rules.Num(), UDroidInstructions::Capacity(I.Mark));
		for (const FDroidInstruction& Rule : I.Program.Rules) { Text += TEXT("\n") + UDroidInstructions::DescribeRule(Rule); }
	}
	else if (Item.EquipmentSlot == E_EquipmentSlot::ES_Module) { Text += TEXT("\nModule: +25 capacity, +2 recharge"); }
	else if (Item.EquipmentSlot == E_EquipmentSlot::ES_Upgrade) { Text += TEXT("\nUpgrade: +5 Strength"); }
	else if (BackpackCapacity(Item) > 0) { Text += FString::Printf(TEXT("\nBackpack: %d bag slots (replaces current pack)"), BackpackCapacity(Item)); }
	else if (Item.EquipmentSlot == E_EquipmentSlot::ES_Misc) { Text += TEXT("\nSensor: +600 detection range"); }
	return FText::FromString(Text);
}

F_ToolTipInfo UItemisationLibrary::MakeToolTip(const F_InventoryItem& Item)
{
	F_ToolTipInfo Info;
	Info.Name = Item.Name; Info.Icon = Item.Icon; Info.Description = DescribeItem(Item); Info.Quality = Item.Quality; Info.Type = Item.ItemType;
	Info.bStackable = Item.bStackable && !Item.Instance.Version; Info.MaxStackSize = Item.MaxStackSize; Info.StackSize = Item.Amount;
	Info.Health = Item.Health; Info.Duration = Item.Duration; Info.Damage = Item.Damage; Info.Armor = Item.Armor;
	Info.Strength = Item.Strength; Info.Dexterity = Item.Dexterity; Info.EquipmentType = Item.EquipmentType; Info.EquipmentSlot = Item.EquipmentSlot; Info.EquipmentSlotType = Item.EquipmentSlotType;
	Info.Level = Item.Instance.Tier; Info.Range = Item.Instance.Range; Info.FireRate = Item.Instance.Interval > 0 ? 1 / Item.Instance.Interval : 0;
	Info.MagazineSize = Item.Instance.MagazineSize; Info.MaxAmmo = Item.Instance.Reserve; Info.EnergyPerShot = Item.Instance.EnergyCost;
	Info.EnergyDrain = Item.EnergyDrain; Info.EnergyGeneration = Item.EnergyGeneration;
	return Info;
}

F_ToolTipInfo UItemisationLibrary::ResolveToolTip(const F_ItemInformation& Info, const UBaseInventoryComponent* Inventory)
{
	if (Inventory && Info.InstanceId.IsValid())
	{
		const F_InventoryItem* Item = Inventory->Inventory.FindByPredicate([&](const F_InventoryItem& Candidate)
		{ return Candidate.Instance.Identity == Info.InstanceId && Candidate.ID == Info.ID; });
		if (Item) { return MakeToolTip(*Item); }
	}
	return Info.ToolTip;
}

FLinearColor UItemisationLibrary::QualityColour(E_Quality Quality)
{
	const F_QualityColours C;
	const FLinearColor Colours[] = {C.poor, C.Common, C.Uncommon, C.Rare, C.Epic, C.Legendary};
	return uint8(Quality) < 6 ? Colours[uint8(Quality)] : C.poor;
}

bool UItemisationLibrary::ValidateItem(const F_InventoryItem& Item, const UItemCatalog& Catalog, FString& Error)
{
	if (!Item.Instance.Version)
	{
		if (IsDemolitionCharge(Item)) { Error = TEXT("Demolition charges require an exact item instance."); return false; }
		if (!Item.Instance.Program.Rules.IsEmpty() || Item.Instance.Program.Version != 1) { Error = TEXT("Legacy items cannot carry chip programs."); return false; }
		if (Item.Instance.StoredEnergy != 0 || Item.Instance.StoredFuel != 0) { Error = TEXT("Legacy items cannot carry power state."); return false; }
		return true;
	}
	const FItemInstance& I = Item.Instance;
	const int32 Kind = PowerKind(Item);
	if (!FMath::IsFinite(I.StoredEnergy) || !FMath::IsFinite(I.StoredFuel) || I.StoredEnergy < 0 || I.StoredFuel < 0 ||
		I.StoredEnergy > ((Kind == 0 || Kind == 2) ? PowerCapacity(Item) : 0) || I.StoredFuel > ((Kind == 1 || Kind == 3) ? PowerCapacity(Item) : 0))
	{ Error = TEXT("Invalid physical battery charge or fuel."); return false; }
	if (UDroidInstructions::IsChip(Item))
	{
		if (!UDroidInstructions::ValidateProgram(I.Program, I.Mark, Error)) { return false; }
	}
	else if (!I.Program.Rules.IsEmpty() || I.Program.Version != 1) { Error = TEXT("Only processor chips can carry instructions."); return false; }
	UItemCatalog* DemolitionCatalog = Item.ID == DemolitionChargeId ? UItemCatalog::CreateDemolitionDefault(GetTransientPackage()) : nullptr;
	const bool IsDemolition = DemolitionCatalog && I.CatalogHash == DemolitionCatalog->Fingerprint() &&
		Catalog.Fingerprint() == UItemCatalog::CreateDefault(GetTransientPackage())->Fingerprint();
	if (I.Version != ItemVersion || (!IsDemolition && !Catalog.AcceptsFingerprint(I.CatalogHash)) || !I.Identity.IsValid() || I.Ammo < 0 || I.Ammo > I.MagazineSize || I.Reserve < 0 || I.Reserve > 10000 ||
		(Item.ID == DemolitionChargeId && (!IsDemolition || I.Reserve != 0)) || Item.Amount != 1 || Item.bStackable || Item.Weapon || !FMath::IsFinite(Item.Damage) || !FMath::IsFinite(Item.Armor))
	{ Error = TEXT("Invalid or incompatible item instance."); return false; }
	F_InventoryItem Expected;
	UItemCatalog* RollCatalog = IsDemolition ? DemolitionCatalog : const_cast<UItemCatalog*>(&Catalog);
	if (!IsDemolition && I.CatalogHash != Catalog.Fingerprint())
	{
		UItemCatalog* Version3 = UItemCatalog::CreateVersion3Default(GetTransientPackage());
		UItemCatalog* Version2 = UItemCatalog::CreateVersion2Default(GetTransientPackage());
		RollCatalog = I.CatalogHash == Version3->Fingerprint() ? Version3 :
			I.CatalogHash == Version2->Fingerprint() ? Version2 : UItemCatalog::CreateLegacyDefault(GetTransientPackage());
	}
	if (!RollItem(RollCatalog, Item.ID, I.Seed, I.Tier, Item.Quality, Expected, Error)) { return false; }
	const FItemInstance& E = Expected.Instance;
	bool Match = E.Identity == I.Identity && E.Mark == I.Mark && E.Family == I.Family && E.Signature == I.Signature && E.Range == I.Range && E.Interval == I.Interval && E.EnergyCost == I.EnergyCost &&
		E.Pellets == I.Pellets && E.MagazineSize == I.MagazineSize && E.Perks.Num() == I.Perks.Num() && Expected.Damage == Item.Damage && Expected.Armor == Item.Armor && Expected.Strength == Item.Strength &&
		Expected.Dexterity == Item.Dexterity && Expected.EquipmentSlot == Item.EquipmentSlot && Expected.EquipmentSlotType == Item.EquipmentSlotType && Expected.EquipmentType == Item.EquipmentType &&
		Expected.ItemType == Item.ItemType && Expected.Icon == Item.Icon && Expected.WorldMesh == Item.WorldMesh;
	if (IsDemolition)
	{
		Match = Match && Item.Name == Expected.Name && Item.MaxStackSize == Expected.MaxStackSize && Item.bIsDropable == Expected.bIsDropable &&
			Item.Health == Expected.Health && Item.Duration == Expected.Duration && Item.EnergyDrain == Expected.EnergyDrain &&
			Item.EnergyGeneration == Expected.EnergyGeneration && Item.EquipmentMesh == Expected.EquipmentMesh && Item.EquipmentMaterial == Expected.EquipmentMaterial;
	}
	for (int32 P = 0; Match && P < E.Perks.Num(); ++P) { Match = E.Perks[P].Kind == I.Perks[P].Kind && E.Perks[P].Value == I.Perks[P].Value; }
	if (!Match) { Error = TEXT("Item rolls do not match their recorded recipe."); }
	return Match;
}

FItemEquipmentStats UItemisationLibrary::EvaluateEquipment(const TArray<F_InventoryItem>& Equipment, int32 ExcludeSlot)
{
	FItemEquipmentStats Stats;
	for (int32 S = 0; S < FMath::Min(Equipment.Num(), int32(E_EquipmentSlot::ES_TotalCount)); ++S)
	{
		if (S == ExcludeSlot) { continue; }
		const F_InventoryItem& Item = Equipment[S];
		if (Item.ID.IsNone() || !Item.Icon) { continue; }
		Stats.Strength += Item.Strength; Stats.Dexterity += Item.Dexterity;
		Stats.Armour += Item.Armor;
		if (Item.Instance.Version)
		{
			if (S == int32(E_EquipmentSlot::ES_Accessory)) { Stats.Dexterity += 5; }
			if (S == int32(E_EquipmentSlot::ES_Module)) { Stats.Capacity += 25; Stats.Recharge += 2; }
			if (S == int32(E_EquipmentSlot::ES_Upgrade)) { Stats.Strength += 5; }
			if (S == int32(E_EquipmentSlot::ES_Misc) && BackpackCapacity(Item) == 0) { Stats.SensorRange += 600; }
			if (Item.Instance.Signature && Item.Instance.Family == EItemWeaponFamily::None) { Stats.Capacity += 20; Stats.Recharge += 2; }
			for (const FItemPerkRoll& P : Item.Instance.Perks)
			{
				if (P.Kind == EItemPerk::Capacity) { Stats.Capacity += P.Value * 100; }
				if (P.Kind == EItemPerk::Recharge) { Stats.Recharge += P.Value * 10; }
				if (P.Kind == EItemPerk::Sensor) { Stats.SensorRange += P.Value * 2000; }
			}
		}
	}
	Stats.Armour = FMath::Clamp(Stats.Armour, 0.f, 300.f); Stats.Capacity = FMath::Clamp(Stats.Capacity, 100.f, 400.f);
	Stats.Recharge = FMath::Clamp(Stats.Recharge, 5.f, 30.f); Stats.SensorRange = FMath::Clamp(Stats.SensorRange, 1200.f, 4000.f);
	return Stats;
}

bool UItemisationLibrary::CanEquip(const F_InventoryItem& Item, int32 Slot, const TArray<F_InventoryItem>& Equipment, FString& Error)
{
	if (PowerKind(Item) >= 0) { Error = TEXT("Power items require dedicated battery/power-cell slots."); return false; }
	if (Slot < 0 || Slot >= int32(E_EquipmentSlot::ES_TotalCount) || !Item.Icon || Item.ID.IsNone() || Item.ItemType != E_ItemType::IT_Equipment ||
		int32(Item.EquipmentSlot) != Slot || int32(Item.EquipmentSlotType) != Slot || Item.Amount != 1)
	{ Error = TEXT("Item does not fit this equipment slot."); return false; }
	if (Item.Instance.Version)
	{
		const FItemEquipmentStats Stats = EvaluateEquipment(Equipment, Slot);
		const int32 Required = FMath::Min(10 + (Item.Instance.Tier - 1) / 8, 15);
		if (Item.Instance.Family != EItemWeaponFamily::None && (Stats.Strength < Required || Stats.Dexterity < Required))
		{ Error = FString::Printf(TEXT("Requires Strength and Dexterity %d (excluding this weapon)."), Required); return false; }
	}
	return true;
}

bool UItemisationLibrary::SameItem(const F_InventoryItem& A, const F_InventoryItem& B)
{
	return A.ID == B.ID && A.Icon == B.Icon && A.Instance.Version == B.Instance.Version &&
		(!A.Instance.Version || (A.Instance.Identity == B.Instance.Identity && A.Instance.Ammo == B.Instance.Ammo && A.Instance.Reserve == B.Instance.Reserve));
}

bool UItemisationLibrary::CanStack(const F_InventoryItem& A, const F_InventoryItem& B)
{
	return !A.Instance.Version && !B.Instance.Version && A.ItemType != E_ItemType::IT_Equipment && B.ItemType != E_ItemType::IT_Equipment &&
		SameItem(A, B) && A.bStackable && B.bStackable && A.MaxStackSize == B.MaxStackSize && A.Quality == B.Quality;
}

bool UItemisationLibrary::IsDemolitionCharge(const F_InventoryItem& Item)
{
	return Item.ID == DemolitionChargeId;
}

UItemEquipmentComponent::UItemEquipmentComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	SetIsReplicatedByDefault(true);
	Equipment.SetNum(int32(E_EquipmentSlot::ES_TotalCount));
	// Explicit references also keep prototype visuals available when cooking.
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Mesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> Icon(TEXT("/Engine/EngineResources/WhiteSquareTexture.WhiteSquareTexture"));
}

bool UItemEquipmentComponent::BindEquipmentInventory(UBaseInventoryComponent* Inventory)
{
	if (!Cast<UCharacterInventoryComponent>(Inventory) || Inventory->Inventory.Num() < int32(E_EquipmentSlot::ES_TotalCount)) { return Fail(TEXT("Equipment prefix is missing or belongs to a plain bag.")); }
	EquipmentInventory = Inventory; RefreshEquipment(); return true;
}

void UItemEquipmentComponent::RefreshEquipment()
{
	if (!EquipmentInventory) { return; }
	for (int32 Slot = 0; Slot < Equipment.Num(); ++Slot) { Equipment[Slot] = EquipmentInventory->Inventory[Slot]; }
}

void UItemEquipmentComponent::CommitWeapon()
{
	if (EquipmentInventory) { EquipmentInventory->Inventory[int32(E_EquipmentSlot::ES_Weapon)].Instance = Equipment[int32(E_EquipmentSlot::ES_Weapon)].Instance; }
}

bool UItemEquipmentComponent::Fail(const FString& Error)
{
	LastError = Error; UE_LOG(LogTemp, Warning, TEXT("Equipment: %s"), *Error); return false;
}

bool UItemEquipmentComponent::EquipFromBag(UBaseInventoryComponent* Bag, int32 Index)
{
	if (GetOwner() && !GetOwner()->HasAuthority()) { return Fail(TEXT("Equipment changes require server authority.")); }
	if (!Bag || !Bag->Inventory.IsValidIndex(Index) || (Cast<UCharacterInventoryComponent>(Bag) && Index < int32(E_EquipmentSlot::ES_TotalCount))) { return Fail(TEXT("Invalid bag slot.")); }
	RefreshEquipment();
	const F_InventoryItem Item = Bag->Inventory[Index];
	const int32 Slot = int32(Item.EquipmentSlot);
	if (!UItemisationLibrary::CanEquip(Item, Slot, Equipment, LastError)) { return Fail(LastError); }
	if (!Equipment.IsValidIndex(Slot) || (EquipmentInventory && !EquipmentInventory->Inventory.IsValidIndex(Slot))) { return Fail(TEXT("Equipment layout is incompatible.")); }
	return ExchangeEquipment(Bag, Slot, Index);
}

bool UItemEquipmentComponent::UnequipToBag(UBaseInventoryComponent* Bag, int32 Slot)
{
	if (GetOwner() && !GetOwner()->HasAuthority()) { return Fail(TEXT("Equipment changes require server authority.")); }
	RefreshEquipment();
	if (!Bag || !Equipment.IsValidIndex(Slot) || Equipment[Slot].ID.IsNone()) { return Fail(TEXT("Empty or invalid equipment slot.")); }
	int32 Index; bool Found; Bag->GetEmptyInventorySpace(Index, Found);
	if (!Found) { return Fail(TEXT("Inventory is full.")); }
	return UnequipToBagSlot(Bag, Slot, Index);
}

bool UItemEquipmentComponent::UnequipToBagSlot(UBaseInventoryComponent* Bag, int32 Slot, int32 Index)
{
	if (GetOwner() && !GetOwner()->HasAuthority()) { return Fail(TEXT("Equipment changes require server authority.")); }
	RefreshEquipment();
	if (!Bag || !Bag->Inventory.IsValidIndex(Index) || !Equipment.IsValidIndex(Slot) || Equipment[Slot].ID.IsNone() ||
		(Cast<UCharacterInventoryComponent>(Bag) && Index < int32(E_EquipmentSlot::ES_TotalCount)))
	{ return Fail(TEXT("Invalid equipment or destination bag slot.")); }
	const F_InventoryItem& Destination = Bag->Inventory[Index];
	if (!Destination.ID.IsNone() && !UItemisationLibrary::CanEquip(Destination, Slot, Equipment, LastError)) { return Fail(TEXT("The destination item cannot be equipped in that slot. ") + LastError); }
	return ExchangeEquipment(Bag, Slot, Index);
}

bool UItemEquipmentComponent::ExchangeEquipment(UBaseInventoryComponent* Bag, int32 Slot, int32 Index)
{
	const TArray<F_InventoryItem> BeforeBag = Bag->Inventory;
	const F_InventoryItem BeforeGear = Equipment[Slot];
	TArray<F_InventoryItem> NextGear = Equipment;
	NextGear[Slot] = BeforeBag[Index];
	TArray<F_InventoryItem> NextBag = BeforeBag;
	NextBag[Index] = BeforeGear;
	if (Slot == int32(E_EquipmentSlot::ES_Misc) && (UItemisationLibrary::BackpackCapacity(BeforeGear) > 0 || UItemisationLibrary::BackpackCapacity(NextGear[Slot]) > 0))
	{
		const int32 Prefix = Cast<UCharacterInventoryComponent>(Bag) ? int32(E_EquipmentSlot::ES_TotalCount) : 0;
		const int32 Capacity = Prefix + UItemisationLibrary::BagCapacity(NextGear);
		for (int32 Tail = Capacity; Tail < NextBag.Num(); ++Tail)
		{
			if (!NextBag[Tail].ID.IsNone() || NextBag[Tail].Icon)
			{ return Fail(TEXT("Backpack is too small. Empty the extra bag slots before replacing or removing it.")); }
		}
		NextBag.SetNum(Capacity);
	}
	// Character inventory load sizes exclude its equipment prefix.
	const int32 Prefix = Cast<UCharacterInventoryComponent>(Bag) ? int32(E_EquipmentSlot::ES_TotalCount) : 0;
	if (!Bag->LoadInventoryItems(NextBag, NextBag.Num() - Prefix)) { Bag->LoadInventoryItems(BeforeBag, BeforeBag.Num() - Prefix); return Fail(TEXT("Cannot resize backpack; items retained.")); }
	if (EquipmentInventory && !EquipmentInventory->SetInventoryItem(Slot, NextGear[Slot]))
	{ Bag->LoadInventoryItems(BeforeBag, BeforeBag.Num() - Prefix); return Fail(TEXT("Cannot update equipment; backpack retained.")); }
	Equipment[Slot] = NextGear[Slot];
	Energy = FMath::Min(Energy, Stats().Capacity); LastError.Empty(); return true;
}

FItemEquipmentStats UItemEquipmentComponent::Stats() const
{
	FItemEquipmentStats Result = UItemisationLibrary::EvaluateEquipment(EquipmentInventory ? EquipmentInventory->Inventory : Equipment);
	if (PhysicalPower) { Result.Capacity = PowerEquipment.Num() == 2 ? UItemisationLibrary::PowerCapacity(PowerEquipment[0]) : 0; Result.Recharge = 0; }
	return Result;
}
float UItemEquipmentComponent::Mitigate(float Damage) const { return Damage * (1 - FMath::Min(.75f, Stats().Armour / (Stats().Armour + 100))); }

void UItemEquipmentComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UItemEquipmentComponent, Equipment); DOREPLIFETIME(UItemEquipmentComponent, Energy);
	DOREPLIFETIME(UItemEquipmentComponent, AttackWait); DOREPLIFETIME(UItemEquipmentComponent, ReloadWait);
}

void UItemEquipmentComponent::TickComponent(float Delta, ELevelTick Type, FActorComponentTickFunction* Function)
{
	Super::TickComponent(Delta, Type, Function);
	if (GetOwner() && !GetOwner()->HasAuthority()) { return; }
	RefreshEquipment();
	if (PhysicalPower) { TickPower(Delta); }
	else { Energy = FMath::Min(Stats().Capacity, Energy + Stats().Recharge * Delta); }
	AttackWait = FMath::Max(0.f, AttackWait - Delta); ReloadWait = FMath::Max(0.f, ReloadWait - Delta);
}

bool UItemEquipmentComponent::Reload()
{
	if (GetOwner() && !GetOwner()->HasAuthority()) { return Fail(TEXT("Reload requires server authority.")); }
	RefreshEquipment();
	FItemInstance& I = Equipment[int32(E_EquipmentSlot::ES_Weapon)].Instance;
	if (ReloadWait > 0 || AttackWait > 0 || I.MagazineSize == 0 || I.Ammo == I.MagazineSize || I.Reserve == 0) { return Fail(TEXT("Cannot reload yet, or no reserve ammunition.")); }
	const int32 Loaded = FMath::Min(I.MagazineSize - I.Ammo, I.Reserve); I.Ammo += Loaded; I.Reserve -= Loaded; ReloadWait = 1.5f; CommitWeapon();
	OnReloadPerformed.Broadcast();
	return true;
}

void UItemEquipmentComponent::Supply()
{
	if (GetOwner() && !GetOwner()->HasAuthority()) { Fail(TEXT("Supply use requires server authority.")); return; }
	RefreshEquipment();
	if (!PhysicalPower) { Energy = Stats().Capacity; }
	FItemInstance& I = Equipment[int32(E_EquipmentSlot::ES_Weapon)].Instance;
	I.Reserve = FMath::Min(10000, I.Reserve + I.MagazineSize * 3);
	CommitWeapon();
}

bool UItemEquipmentComponent::Attack(FVector Origin, FVector Direction, AController* Instigator)
{
	if (GetOwner() && !GetOwner()->HasAuthority()) { return Fail(TEXT("Attacks require server authority.")); }
	if (!GetWorld() || !GetOwner() || !Instigator || Origin.ContainsNaN() || Direction.ContainsNaN() || Direction.IsNearlyZero()) { return Fail(TEXT("Invalid attack origin or controller.")); }
	if (AttackWait > 0 || ReloadWait > 0) { return Fail(TEXT("Weapon is recovering or reloading.")); }
	RefreshEquipment();
	const F_InventoryItem& Weapon = Equipment[int32(E_EquipmentSlot::ES_Weapon)];
	FString Error;
	if (!Weapon.ID.IsNone() && !UItemisationLibrary::CanEquip(Weapon, int32(E_EquipmentSlot::ES_Weapon), Equipment, Error)) { return Fail(Error); }
	FItemInstance& I = Equipment[int32(E_EquipmentSlot::ES_Weapon)].Instance;
	const bool Melee = !I.Version || I.Family == EItemWeaponFamily::Brawling || I.Family == EItemWeaponFamily::Blade;
	const bool Sweep = Melee || I.Family == EItemWeaponFamily::Spray;
	const float PowerCost = I.EnergyCost + (PhysicalPower && I.EnergyCost > 0 ? ModuleActionCost() : 0);
	if (PowerCost > Energy || (I.MagazineSize && I.Ammo == 0)) { return Fail(TEXT("Insufficient energy or ammunition. Charge the battery or reload.")); }
	if (!ConsumeSystemPower(PowerCost)) { return false; }
	if (I.MagazineSize) { --I.Ammo; }
	const FItemEquipmentStats S = Stats();
	AttackWait = (I.Version ? I.Interval : .65f) / (1 + FMath::Min(.2f, (S.Dexterity - 10) * .01f));
	const float Damage = (Weapon.Damage > 0 ? Weapon.Damage : 10) * (1 + FMath::Min(.3f, (S.Strength - 10) * .02f));
	const float Range = I.Version ? I.Range : 160;
	const FVector Forward = Direction.GetSafeNormal();
	FCollisionQueryParams Query(SCENE_QUERY_STAT(ItemAttack), false, GetOwner()); Query.AddIgnoredActor(Instigator->GetPawn());
	TSet<AActor*> MeleeHits;
	const int32 Rays = Melee ? 5 : I.Family == EItemWeaponFamily::Spray ? 7 : FMath::Min(8, I.Pellets + (I.Signature ? 1 : 0));
	for (int32 Ray = 0; Ray < Rays; ++Ray)
	{
		const float Angle = Rays > 1 ? (Ray - (Rays - 1) * .5f) * (Melee ? 10.f : I.Family == EItemWeaponFamily::Spray ? 6.f : 2.f) : 0;
		const FVector Aim = Forward.RotateAngleAxis(Angle, FVector::UpVector);
		FHitResult Hit;
		if (!GetWorld()->LineTraceSingleByChannel(Hit, Origin, Origin + Aim * Range, ECC_Visibility, Query)) { continue; }
		AActor* Target = Hit.GetActor();
		if (I.Family == EItemWeaponFamily::Cannon)
		{
			TArray<AActor*> Ignored; Ignored.Add(GetOwner()); Ignored.Add(Instigator->GetPawn());
			UGameplayStatics::ApplyRadialDamage(this, Damage, Hit.ImpactPoint, 220, nullptr, Ignored, GetOwner(), Instigator, false, ECC_Visibility);
		}
		else if (Target && (!Sweep || !MeleeHits.Contains(Target)))
		{
			MeleeHits.Add(Target);
			UGameplayStatics::ApplyDamage(Target, Damage * (Sweep && I.Signature ? 1.25f : 1), Instigator, GetOwner(), nullptr);
		}
	}
	CommitWeapon(); LastError.Empty();
	OnAttackPerformed.Broadcast(I.Family);
	return true;
}
