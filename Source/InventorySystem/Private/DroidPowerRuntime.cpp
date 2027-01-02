#include "Itemisation.h"
#include "BaseInventoryComponent.h"
#include "CharacterInventoryComponent.h"
#include "GeneratedCampaign.h"
#include "GeneratedChargingPoint.h"
#include <cmath>

int32 UItemisationLibrary::PowerKind(const F_InventoryItem& Item)
{
	if (!Item.Instance.Version || !Item.Icon) { return -1; }
	const TCHAR* Types[] = {TEXT("Battery"), TEXT("Generator"), TEXT("ExternalBattery"), TEXT("Fuel")};
	for (int32 Type = 0; Type < 4; ++Type)
	{
		for (int32 Model = 0; Model < 4; ++Model)
		{ if (Item.ID == FName(*FString::Printf(TEXT("Power.%s.%d"), Types[Type], Model))) { return Type; } }
	}
	return -1;
}

float UItemisationLibrary::PowerCapacity(const F_InventoryItem& Item)
{
	if (PowerKind(Item) < 0) { return 0; }
	const int32 Model = FCString::Atoi(*Item.ID.ToString().Right(1));
	return 100.f * (Model + 1);
}

float UItemisationLibrary::GeneratorRate(const F_InventoryItem& Item)
{
	return PowerKind(Item) == 1 ? 5.f * (1 + FCString::Atoi(*Item.ID.ToString().Right(1))) : 0;
}

FText UItemisationLibrary::PowerPlantType(const F_InventoryItem& Item)
{
	if (PowerKind(Item) != 1) { return FText::GetEmpty(); }
	const TCHAR* Types[] = {TEXT("Fuel power plant"), TEXT("Micro-turbine power plant"), TEXT("Fusion power plant"), TEXT("Plasma power plant")};
	return FText::FromString(Types[FCString::Atoi(*Item.ID.ToString().Right(1))]);
}

bool UItemEquipmentComponent::InitializePower(int64 Seed, float Charge, bool Fresh)
{
	if (!FMath::IsFinite(Charge) || Charge < 0 || Charge > 400) { return Fail(TEXT("Invalid legacy battery energy.")); }
	UItemCatalog* Catalog = UItemCatalog::CreateDefault(this);
	TArray<F_InventoryItem> Next; Next.SetNum(2);
	const int32 Model = FMath::Clamp(FMath::CeilToInt(Charge / 100.f) - 1, 0, 3);
	FString Error;
	if (!UItemisationLibrary::RollItem(Catalog, FName(*FString::Printf(TEXT("Power.Battery.%d"), Model)), Seed, 1 + Model * 8, E_Quality::Q_Common, Next[0], Error) ||
		!UItemisationLibrary::RollItem(Catalog, TEXT("Power.Generator.0"), Seed, 1, E_Quality::Q_Common, Next[1], Error)) { return Fail(Error); }
	Next[0].Instance.StoredEnergy = Charge;
	Next[1].Instance.StoredFuel = Fresh ? 100 : 0;
	PowerEquipment = MoveTemp(Next); Energy = Charge; PhysicalPower = true; return true;
}

void UItemEquipmentComponent::SyncPower()
{
	if (PhysicalPower && PowerEquipment.Num() == 2)
	{ PowerEquipment[0].Instance.StoredEnergy = Energy; }
}

bool UItemEquipmentComponent::ExchangePower(UBaseInventoryComponent* Bag, int32 Index, int32 Slot)
{
	if (!PhysicalPower || !Bag || !Bag->Inventory.IsValidIndex(Index) || Slot < 0 || Slot > 1 || PowerEquipment.Num() != 2 ||
		(Cast<UCharacterInventoryComponent>(Bag) && Index < int32(E_EquipmentSlot::ES_TotalCount)) ||
		(GetOwner() && !GetOwner()->HasAuthority())) { return Fail(TEXT("Invalid power equipment exchange.")); }
	const F_InventoryItem Next = Bag->Inventory[Index];
	FString Error;
	if (!Next.ID.IsNone() && (UItemisationLibrary::PowerKind(Next) != Slot || !UItemisationLibrary::ValidateItem(Next, *UItemCatalog::CreateDefault(this), Error)))
	{ return Fail(Error.IsEmpty() ? TEXT("That item does not fit this power slot.") : Error); }
	if (!Next.ID.IsNone() && PowerEquipment.ContainsByPredicate([&](const F_InventoryItem& Item) { return Item.Instance.Identity == Next.Instance.Identity; }))
	{ return Fail(TEXT("That exact power instance is already installed; exchange cancelled.")); }
	SyncPower();
	const F_InventoryItem Previous = PowerEquipment[Slot];
	if (Previous.ID.IsNone() && Next.ID.IsNone()) { return Fail(TEXT("Both power slots are empty.")); }
	if (!Bag->SetInventoryItem(Index, Previous)) { return Fail(TEXT("Power exchange failed; both items retained.")); }
	PowerEquipment[Slot] = Next;
	if (Slot == 0) { Energy = Next.ID.IsNone() ? 0 : Next.Instance.StoredEnergy; }
	LastError.Empty(); return true;
}

bool UItemEquipmentComponent::TransferBattery(UBaseInventoryComponent* Bag, int32 Index, bool ChargeExternal)
{
	if (!PhysicalPower || !Bag || !Bag->Inventory.IsValidIndex(Index) || PowerEquipment.Num() != 2 || UItemisationLibrary::PowerKind(PowerEquipment[0]) != 0 ||
		(GetOwner() && !GetOwner()->HasAuthority())) { return Fail(TEXT("Install an internal battery before transferring power.")); }
	F_InventoryItem Item = Bag->Inventory[Index];
	FString Error;
	if (UItemisationLibrary::PowerKind(Item) != 2 || !UItemisationLibrary::ValidateItem(Item, *UItemCatalog::CreateDefault(this), Error))
	{ return Fail(Error.IsEmpty() ? TEXT("Select a portable battery.") : Error); }
	const float Before = Energy;
	const float External = Item.Instance.StoredEnergy;
	const float Amount = ChargeExternal ? FMath::Min(Energy, UItemisationLibrary::PowerCapacity(Item) - External) :
		FMath::Min(External, UItemisationLibrary::PowerCapacity(PowerEquipment[0]) - Energy);
	if (Amount <= 0) { return Fail(TEXT("Battery empty or destination full; no power transferred.")); }
	const float NextEnergy = ChargeExternal ? Energy - Amount : Energy + Amount;
	const float Actual = FMath::Abs(NextEnergy - Energy);
	Item.Instance.StoredEnergy = ChargeExternal ? External + Actual : External - Actual;
	if (Item.Instance.StoredEnergy < 0 || Item.Instance.StoredEnergy > UItemisationLibrary::PowerCapacity(Item)) { return Fail(TEXT("Power transfer cannot be represented safely.")); }
	if (!Bag->SetInventoryItem(Index, Item)) { return Fail(TEXT("Portable battery write failed; charge retained.")); }
	Energy = NextEnergy; SyncPower(); LastError.Empty();
	UE_LOG(LogTemp, Display, TEXT("Battery transfer %.3f energy (internal %.3f -> %.3f)."), Actual, Before, Energy); return true;
}

bool UItemEquipmentComponent::TransferToDroid(UItemEquipmentComponent* Destination, float Requested, float& Transferred)
{
	Transferred = 0;
	if (!Destination || Destination == this || !PhysicalPower || !Destination->PhysicalPower ||
		!FMath::IsFinite(Requested) || Requested <= 0 || (GetOwner() && !GetOwner()->HasAuthority()) ||
		(Destination->GetOwner() && !Destination->GetOwner()->HasAuthority()) || PowerEquipment.Num() != 2 || Destination->PowerEquipment.Num() != 2)
	{ return Fail(TEXT("Droid charging requires two distinct physical batteries and a valid transfer amount.")); }
	F_InventoryItem SourceBattery = PowerEquipment[0], TargetBattery = Destination->PowerEquipment[0];
	SourceBattery.Instance.StoredEnergy = Energy; TargetBattery.Instance.StoredEnergy = Destination->Energy;
	FString Error;
	UItemCatalog* Catalog = UItemCatalog::CreateDefault(this);
	if (UItemisationLibrary::PowerKind(SourceBattery) != 0 || UItemisationLibrary::PowerKind(TargetBattery) != 0 ||
		SourceBattery.Instance.Identity == TargetBattery.Instance.Identity ||
		!UItemisationLibrary::ValidateItem(SourceBattery, *Catalog, Error) || !UItemisationLibrary::ValidateItem(TargetBattery, *Catalog, Error))
	{ return Fail(Error.IsEmpty() ? TEXT("Both droids need distinct valid installed batteries.") : Error); }
	const float Amount = FMath::Min3(Requested, Energy, UItemisationLibrary::PowerCapacity(TargetBattery) - Destination->Energy);
	if (Amount <= 0) { return Fail(TEXT("Source battery is empty or target battery is full.")); }
	float Candidate = Amount;
	for (int32 Attempt = 0; Attempt < 32 && Candidate > 0; ++Attempt, Candidate *= .5f)
	{
		float NextTarget = Destination->Energy + Candidate;
		if (double(NextTarget) - double(Destination->Energy) > double(Candidate))
		{ NextTarget = std::nextafter(NextTarget, Destination->Energy); }
		const double Actual = double(NextTarget) - double(Destination->Energy);
		const float NextSource = float(double(Energy) - Actual);
		if (Actual <= 0 || Actual > double(Candidate) || double(float(Actual)) != Actual || NextSource < 0 || double(Energy) - double(NextSource) != Actual) { continue; }
		Energy = NextSource; Destination->Energy = NextTarget;
		SyncPower(); Destination->SyncPower();
		Transferred = float(Actual); LastError.Empty(); Destination->LastError.Empty();
		return true;
	}
	return Fail(TEXT("Battery transfer cannot be represented without losing or creating charge."));
}

bool UItemEquipmentComponent::LoadFuel(UBaseInventoryComponent* Bag, int32 Index)
{
	if (!PhysicalPower || !Bag || !Bag->Inventory.IsValidIndex(Index) || PowerEquipment.Num() != 2 || UItemisationLibrary::PowerKind(PowerEquipment[1]) != 1 ||
		(GetOwner() && !GetOwner()->HasAuthority())) { return Fail(TEXT("Install a power cell before loading fuel.")); }
	F_InventoryItem Fuel = Bag->Inventory[Index]; FString Error;
	if (UItemisationLibrary::PowerKind(Fuel) != 3 || !UItemisationLibrary::ValidateItem(Fuel, *UItemCatalog::CreateDefault(this), Error))
	{ return Fail(Error.IsEmpty() ? TEXT("Select a fuel cell.") : Error); }
	const float Amount = FMath::Min(Fuel.Instance.StoredFuel, UItemisationLibrary::PowerCapacity(PowerEquipment[1]) - PowerEquipment[1].Instance.StoredFuel);
	if (Amount <= 0) { return Fail(TEXT("Fuel cell empty or generator full.")); }
	Fuel.Instance.StoredFuel -= Amount;
	if (!Bag->SetInventoryItem(Index, Fuel)) { return Fail(TEXT("Fuel write failed; fuel retained.")); }
	PowerEquipment[1].Instance.StoredFuel += Amount; LastError.Empty(); return true;
}

void UItemEquipmentComponent::TickPower(float Delta)
{
	if (!PhysicalPower) { return; }
	if (PowerEquipment.Num() != 2 || !FMath::IsFinite(Delta) || Delta < 0) { Fail(TEXT("Invalid physical power state or tick duration.")); return; }
	SyncPower();
	if (const AGeneratedCampaignPlayer* Player = Cast<AGeneratedCampaignPlayer>(GetOwner());
		Player && Player->ChargingPoint.IsValid() && Player->ChargingPoint->ChargesInternal()) { return; }
	if (UItemisationLibrary::PowerKind(PowerEquipment[0]) != 0 || UItemisationLibrary::PowerKind(PowerEquipment[1]) != 1) { return; }
	const float Capacity = UItemisationLibrary::PowerCapacity(PowerEquipment[0]);
	if (Energy >= Capacity) { return; }
	if (PowerEquipment[1].Instance.StoredFuel <= 0)
	{
		if (const AGeneratedCampaignPlayer* Droid = Cast<AGeneratedCampaignPlayer>(GetOwner()))
		{
			for (int32 Index = 0; Index < Droid->Bag->Inventory.Num(); ++Index)
			{
				if (UItemisationLibrary::PowerKind(Droid->Bag->Inventory[Index]) == 3 && Droid->Bag->Inventory[Index].Instance.StoredFuel > 0)
				{ if (!LoadFuel(Droid->Bag, Index)) { UE_LOG(LogTemp, Warning, TEXT("Automatic fuel load: %s"), *LastError); } break; }
			}
		}
	}
	const float Amount = FMath::Min3(Capacity - Energy, PowerEquipment[1].Instance.StoredFuel, UItemisationLibrary::GeneratorRate(PowerEquipment[1]) * Delta);
	if (Amount <= 0) { return; }
	float Next = Energy + Amount;
	if (Next - Energy > Amount) { Next = std::nextafter(Next, Energy); }
	const float Actual = Next - Energy;
	if (Actual <= 0 || Actual > Amount) { Fail(TEXT("Generator transfer cannot be represented safely; fuel retained.")); return; }
	Energy = Next; PowerEquipment[1].Instance.StoredFuel -= Actual; SyncPower();
}

bool UItemEquipmentComponent::ChargeFromMains(UBaseInventoryComponent* Bag, int32 Index, float Requested, float& Transferred)
{
	Transferred = 0;
	if (!PhysicalPower || !FMath::IsFinite(Requested) || Requested <= 0 || (GetOwner() && !GetOwner()->HasAuthority()))
	{ return Fail(TEXT("Invalid mains charging request.")); }
	F_InventoryItem Battery;
	if (Index == INDEX_NONE)
	{
		if (PowerEquipment.Num() != 2 || UItemisationLibrary::PowerKind(PowerEquipment[0]) != 0)
		{ return Fail(TEXT("Install an internal battery before connecting.")); }
		Battery = PowerEquipment[0]; Battery.Instance.StoredEnergy = Energy;
	}
	else
	{
		if (!Bag || !Bag->Inventory.IsValidIndex(Index) || (Cast<UCharacterInventoryComponent>(Bag) && Index < int32(E_EquipmentSlot::ES_TotalCount)))
		{ return Fail(TEXT("Select a portable battery in the bag.")); }
		Battery = Bag->Inventory[Index];
		if (UItemisationLibrary::PowerKind(Battery) != 2) { return Fail(TEXT("The selected bag item is not a portable battery.")); }
	}
	FString Error;
	if (!UItemisationLibrary::ValidateItem(Battery, *UItemCatalog::CreateDefault(this), Error)) { return Fail(Error); }
	const float Before = Battery.Instance.StoredEnergy;
	const float Amount = FMath::Min(Requested, UItemisationLibrary::PowerCapacity(Battery) - Before);
	if (Amount <= 0) { return Fail(TEXT("Battery is already full.")); }
	float Next = Before + Amount;
	if (Next - Before > Amount) { Next = std::nextafter(Next, Before); }
	const float Actual = Next - Before;
	if (Actual <= 0 || Actual > Amount) { return Fail(TEXT("Mains transfer cannot be represented safely.")); }
	Battery.Instance.StoredEnergy = Next;
	if (Index == INDEX_NONE) { Energy = Next; SyncPower(); }
	else if (!Bag->SetInventoryItem(Index, Battery)) { return Fail(TEXT("Portable charging write failed; battery unchanged.")); }
	Transferred = Actual; LastError.Empty(); return true;
}

float UItemEquipmentComponent::ModuleActionCost() const
{
	float Cost = 0;
	for (int32 Slot = 22; Slot < FMath::Min(26, Equipment.Num()); ++Slot)
	{
		const F_InventoryItem& Item = Equipment[Slot];
		if (Item.Instance.Version && !Item.ID.IsNone() && UItemisationLibrary::BackpackCapacity(Item) == 0) { Cost += .5f; }
	}
	return Cost;
}

bool UItemEquipmentComponent::ConsumeSystemPower(float Cost)
{
	if (!FMath::IsFinite(Cost) || Cost < 0 || !FMath::IsFinite(Energy) || (GetOwner() && !GetOwner()->HasAuthority()))
	{ return Fail(TEXT("Invalid system power request.")); }
	if (Cost > Energy) { return Fail(TEXT("Insufficient battery energy for this system.")); }
	Energy -= Cost; SyncPower(); LastError.Empty(); return true;
}

bool UItemEquipmentComponent::ScanPower()
{
	return !PhysicalPower || ConsumeSystemPower(2.f + ModuleActionCost());
}

void UItemEquipmentComponent::ConsumeMovementPower(float Distance)
{
	if (!PhysicalPower) { return; }
	if (!FMath::IsFinite(Distance) || Distance < 0) { Fail(TEXT("Invalid movement power distance.")); return; }
	int32 Parts = 0;
	for (int32 Slot = 0; Slot < FMath::Min(21, Equipment.Num()); ++Slot) { if (!Equipment[Slot].ID.IsNone()) { ++Parts; } }
	Energy = FMath::Max(0.f, Energy - Distance * (.001f + .0001f * Parts + .0002f * ModuleActionCost())); SyncPower();
}
