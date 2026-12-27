#include "DroidPower.h"
#include "Misc/AutomationTest.h"
#include <limits>

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDroidPowerArithmeticTest, "Adventure.DroidPower.Arithmetic",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDroidPowerArithmeticTest::RunTest(const FString& Parameters)
{
	FDroidPowerStore Internal{25, 100};
	FDroidPowerStore External{60, 80};
	double Moved = -1;
	TestTrue(TEXT("External battery can charge internal battery"), FDroidPower::Transfer(External, Internal, 30, Moved));
	TestEqual(TEXT("Exact transferred energy"), Moved, 30.0);
	TestEqual(TEXT("Internal charge"), Internal.Charge, 55.0);
	TestEqual(TEXT("External charge"), External.Charge, 30.0);
	TestTrue(TEXT("Transfer works in reverse"), FDroidPower::Transfer(Internal, External, 80, Moved));
	TestEqual(TEXT("Transfer is limited by capacity"), Moved, 50.0);
	TestEqual(TEXT("Charge remains on original internal battery"), Internal.Charge, 5.0);
	TestEqual(TEXT("External battery is full"), External.Charge, 80.0);

	double Fuel = 12;
	double Generated = -1;
	TestTrue(TEXT("Fuel-limited generation"), FDroidPower::Generate(Internal, Fuel, 5, 3, Generated));
	TestEqual(TEXT("Generated charge matches burned fuel"), Generated, 12.0);
	TestEqual(TEXT("Fuel exhausted"), Fuel, 0.0);
	TestEqual(TEXT("Generated charge stored"), Internal.Charge, 17.0);
	TestTrue(TEXT("Empty fuel produces no charge"), FDroidPower::Generate(Internal, Fuel, 5, 1, Generated));
	TestEqual(TEXT("No free generation"), Generated, 0.0);
	Internal.Charge = Internal.Capacity; Fuel = 10;
	TestTrue(TEXT("Full battery does not use fuel"), FDroidPower::Generate(Internal, Fuel, 5, 1, Generated));
	TestEqual(TEXT("Full battery burns no fuel"), Fuel, 10.0);
	TestEqual(TEXT("Full battery generates nothing"), Generated, 0.0);
	Internal.Charge = 0;
	TestTrue(TEXT("Generator output is rate-limited"), FDroidPower::Generate(Internal, Fuel, 3, 2, Generated));
	TestEqual(TEXT("Rate-limited output"), Generated, 6.0);
	TestEqual(TEXT("Rate-limited fuel use"), Fuel, 4.0);
	Internal.Charge = Internal.Capacity;

	double Consumed = -1;
	TestTrue(TEXT("Stationary body consumes nothing"), FDroidPower::ConsumeMovement(Internal, 0, 21, .1, .01, Consumed));
	TestEqual(TEXT("No idle drain"), Consumed, 0.0);
	TestTrue(TEXT("Movement consumes power"), FDroidPower::ConsumeMovement(Internal, 10, 10, .1, .01, Consumed));
	TestEqual(TEXT("Body parts affect movement cost"), Consumed, 2.0);
	TestTrue(TEXT("Cost is bounded by available charge"), FDroidPower::ConsumeMovement(Internal, 10000, 21, 1, 1, Consumed));
	TestEqual(TEXT("Battery cannot go negative"), Internal.Charge, 0.0);

	const double BeforeFuel = Fuel;
	const double BeforeCharge = Internal.Charge;
	Generated = -1;
	TestFalse(TEXT("Non-finite rate is rejected"), FDroidPower::Generate(Internal, Fuel, std::numeric_limits<double>::infinity(), 1, Generated));
	TestEqual(TEXT("Rejected generation preserves battery"), Internal.Charge, BeforeCharge);
	TestEqual(TEXT("Rejected generation preserves fuel"), Fuel, BeforeFuel);
	TestEqual(TEXT("Rejected generation preserves output"), Generated, -1.0);
	TestFalse(TEXT("Self-transfer rejected"), FDroidPower::Transfer(Internal, Internal, 1, Moved));
	TestFalse(TEXT("Invalid body count rejected"), FDroidPower::ConsumeMovement(Internal, 1, 22, 1, 1, Consumed));
	FDroidPowerStore Large{1e16, 1e16};
	FDroidPowerStore Small{0, 1};
	Moved = -1;
	TestFalse(TEXT("Unrepresentable transfer is rejected"), FDroidPower::Transfer(Large, Small, .1, Moved));
	TestEqual(TEXT("Rounding rejection preserves source"), Large.Charge, 1e16);
	TestEqual(TEXT("Rounding rejection preserves destination"), Small.Charge, 0.0);
	TestEqual(TEXT("Rounding rejection preserves output"), Moved, -1.0);
	return true;
}
#endif
