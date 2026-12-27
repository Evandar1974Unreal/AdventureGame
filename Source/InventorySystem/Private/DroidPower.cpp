#include "DroidPower.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"

void FDroidPower::StripLegacyFields(const TSharedPtr<FJsonValue>& Value)
{
	if (Value->Type == EJson::Array) { for (const auto& Child : Value->AsArray()) { StripLegacyFields(Child); } }
	else if (Value->Type == EJson::Object)
	{
		const auto Object = Value->AsObject(); TArray<FString> Keys; Object->Values.GetKeys(Keys);
		for (const FString& Key : Keys)
		{
			if (Key.Equals(TEXT("storedEnergy"), ESearchCase::IgnoreCase) || Key.Equals(TEXT("storedFuel"), ESearchCase::IgnoreCase) || Key.Equals(TEXT("powerEquipment"), ESearchCase::IgnoreCase))
			{ Object->RemoveField(Key); }
			else { StripLegacyFields(Object->Values[Key]); }
		}
	}
}

namespace
{
	bool ValidAmount(double Value)
	{
		return FMath::IsFinite(Value) && Value >= 0;
	}

	bool ValidStore(const FDroidPowerStore& Store)
	{
		return ValidAmount(Store.Charge) && ValidAmount(Store.Capacity) && Store.Charge <= Store.Capacity;
	}
}

bool FDroidPower::Transfer(FDroidPowerStore& Source, FDroidPowerStore& Destination, double Requested, double& Transferred)
{
	if (&Source == &Destination || &Transferred == &Source.Charge || &Transferred == &Source.Capacity ||
		&Transferred == &Destination.Charge || &Transferred == &Destination.Capacity ||
		!ValidStore(Source) || !ValidStore(Destination) || !ValidAmount(Requested)) { return false; }
	const double Amount = FMath::Min3(Requested, Source.Charge, Destination.Capacity - Destination.Charge);
	// Force rounding before comparing the actual changes, including in fast-math builds.
	volatile double NextDestination = FMath::Min(Destination.Capacity, Destination.Charge + Amount);
	volatile double Actual = NextDestination - Destination.Charge;
	volatile double NextSource = Source.Charge - Actual;
	if (Actual > Amount || NextSource < 0 || Source.Charge - NextSource != Actual) { return false; }
	Source.Charge = NextSource;
	Destination.Charge = NextDestination;
	Transferred = Actual;
	return true;
}

bool FDroidPower::Generate(FDroidPowerStore& Battery, double& Fuel, double OutputPerSecond, double Seconds, double& Generated)
{
	if (&Fuel == &Battery.Charge || &Fuel == &Battery.Capacity || &Generated == &Fuel ||
		&Generated == &Battery.Charge || &Generated == &Battery.Capacity ||
		!ValidStore(Battery) || !ValidAmount(Fuel) || !ValidAmount(OutputPerSecond) || !ValidAmount(Seconds)) { return false; }
	const double Output = OutputPerSecond * Seconds;
	if (!FMath::IsFinite(Output)) { return false; }
	FDroidPowerStore FuelStore{Fuel, Fuel};
	double Actual = 0;
	if (!Transfer(FuelStore, Battery, Output, Actual)) { return false; }
	Fuel = FuelStore.Charge;
	Generated = Actual;
	return true;
}

bool FDroidPower::ConsumeMovement(FDroidPowerStore& Battery, double Distance, int32 EquippedBodyParts,
	double CostPerDistance, double CostPerBodyPart, double& Consumed)
{
	if (&Consumed == &Battery.Charge || &Consumed == &Battery.Capacity || !ValidStore(Battery) ||
		!ValidAmount(Distance) || EquippedBodyParts < 0 || EquippedBodyParts > 21 ||
		!ValidAmount(CostPerDistance) || !ValidAmount(CostPerBodyPart)) { return false; }
	const double Cost = Distance * (CostPerDistance + EquippedBodyParts * CostPerBodyPart);
	if (!FMath::IsFinite(Cost)) { return false; }
	const double Before = Battery.Charge;
	Battery.Charge = FMath::Max(0.0, Before - Cost);
	Consumed = Before - Battery.Charge;
	return true;
}
