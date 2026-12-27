#pragma once

#include "CoreMinimal.h"

// Standalone arithmetic for physical power stores. Fuel is expressed in energy-equivalent units.
struct INVENTORYSYSTEM_API FDroidPowerStore
{
	double Charge = 0;
	double Capacity = 0;
};

class INVENTORYSYSTEM_API FDroidPower
{
public:
	// All operations reject non-finite, negative or inconsistent inputs without mutation.
	static void StripLegacyFields(const TSharedPtr<class FJsonValue>& Value);
	static bool Transfer(FDroidPowerStore& Source, FDroidPowerStore& Destination, double Requested, double& Transferred);
	static bool Generate(FDroidPowerStore& Battery, double& Fuel, double OutputPerSecond, double Seconds, double& Generated);
	static bool ConsumeMovement(FDroidPowerStore& Battery, double Distance, int32 EquippedBodyParts,
		double CostPerDistance, double CostPerBodyPart, double& Consumed);
};
