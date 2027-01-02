#include "BaseEscapeCountdown.h"
#include "Misc/AutomationTest.h"
#include <limits>

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBaseEscapeCountdownTest, "Adventure.Campaign.BaseEscapeCountdown",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FBaseEscapeCountdownTest::RunTest(const FString& Parameters)
{
	FString Error;
	FBaseEscapeCountdown Countdown;
	TestEqual(TEXT("Initially unarmed"), Countdown.GetState(), EBaseEscapeCountdownState::Unarmed);
	TestTrue(TEXT("Saving allowed before arming"), Countdown.CanSave());
	TestFalse(TEXT("Cannot escape before arming"), Countdown.Escape(Error));
	TestFalse(TEXT("Cannot advance before arming"), Countdown.Advance(1, Error));
	TestFalse(TEXT("Reject timer below minimum"), Countdown.Arm(29, Error));
	TestFalse(TEXT("Reject timer above maximum"), Countdown.Arm(121, Error));
	TestEqual(TEXT("Invalid timers do not arm"), Countdown.GetState(), EBaseEscapeCountdownState::Unarmed);
	TestTrue(TEXT("Minimum timer accepted"), Countdown.Arm(30, Error));
	TestTrue(TEXT("Successful arming clears error"), Error.IsEmpty());
	TestFalse(TEXT("Saving blocked after arming"), Countdown.CanSave());
	TestFalse(TEXT("Cannot alter armed timer"), Countdown.Arm(120, Error));
	TestFalse(TEXT("Negative time rejected"), Countdown.Advance(-1, Error));
	TestFalse(TEXT("Infinite time rejected"), Countdown.Advance(std::numeric_limits<double>::infinity(), Error));
	TestFalse(TEXT("NaN time rejected"), Countdown.Advance(std::numeric_limits<double>::quiet_NaN(), Error));
	TestEqual(TEXT("Invalid operations do not change timer"), Countdown.GetRemaining(), 30.0);
	TestTrue(TEXT("Advance partial countdown"), Countdown.Advance(29.5, Error));
	TestEqual(TEXT("Fractional time retained"), Countdown.GetRemaining(), 0.5);
	TestTrue(TEXT("Escape before expiry"), Countdown.Escape(Error));
	TestEqual(TEXT("Escape is terminal"), Countdown.GetState(), EBaseEscapeCountdownState::Escaped);
	TestTrue(TEXT("Saving allowed after successful escape"), Countdown.CanSave());
	TestFalse(TEXT("Cannot restart after escape"), Countdown.Arm(30, Error));
	TestFalse(TEXT("Cannot advance after escape"), Countdown.Advance(1, Error));

	FBaseEscapeCountdown Explosion;
	TestTrue(TEXT("Maximum timer accepted"), Explosion.Arm(120, Error));
	TestTrue(TEXT("Exact expiry advances"), Explosion.Advance(120, Error));
	TestEqual(TEXT("Exact expiry detonates"), Explosion.GetState(), EBaseEscapeCountdownState::Detonated);
	TestEqual(TEXT("Remaining time clamps to zero"), Explosion.GetRemaining(), 0.0);
	TestFalse(TEXT("Detonation does not permit saving"), Explosion.CanSave());
	TestFalse(TEXT("Cannot escape after detonation"), Explosion.Escape(Error));
	TestFalse(TEXT("Cannot restart after detonation"), Explosion.Arm(30, Error));

	FBaseEscapeCountdown Overshoot;
	TestTrue(TEXT("Arm overshoot fixture"), Overshoot.Arm(31, Error));
	TestTrue(TEXT("Oversized delta advances"), Overshoot.Advance(1000, Error));
	TestEqual(TEXT("Oversized delta detonates"), Overshoot.GetState(), EBaseEscapeCountdownState::Detonated);
	TestEqual(TEXT("Oversized delta clamps"), Overshoot.GetRemaining(), 0.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBaseDetonationAssessmentTest, "Adventure.Campaign.DetonationAssessment",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FBaseDetonationAssessmentTest::RunTest(const FString& Parameters)
{
	const TArray<FGuid> Squad = { FGuid::NewGuid(), FGuid::NewGuid(), FGuid::NewGuid(), FGuid::NewGuid() };
	FBaseDetonationAssessment Result; FString Error;
	TestTrue(TEXT("All present assessed"), FBaseDetonationAssessment::Evaluate(Squad, Squad, Squad[0], 100, Result, Error));
	TestTrue(TEXT("Living controlled droid present with no outside members"), !Result.ControlledRequiresRestore && Result.OutsideEntrance.IsEmpty() && Error.IsEmpty());
	const TArray<FGuid> Present = { Squad[3], Squad[0] };
	TestTrue(TEXT("Partial presence assessed"), FBaseDetonationAssessment::Evaluate(Squad, Present, Squad[0], 1, Result, Error));
	TestTrue(TEXT("Outside identities retain squad order"), Result.OutsideEntrance == TArray<FGuid>({ Squad[1], Squad[2] }) && !Result.ControlledRequiresRestore);
	TestTrue(TEXT("Controlled outside assessed"), FBaseDetonationAssessment::Evaluate(Squad, Present, Squad[1], 100, Result, Error));
	TestTrue(TEXT("Controlled outside requires restore"), Result.ControlledRequiresRestore);
	TestTrue(TEXT("Disabled controlled assessed"), FBaseDetonationAssessment::Evaluate(Squad, Present, Squad[0], 0, Result, Error));
	TestTrue(TEXT("Disabled controlled requires restore even at entrance"), Result.ControlledRequiresRestore);
	const FBaseDetonationAssessment Before = Result;
	TArray<FGuid> Duplicate = Squad; Duplicate[3] = Duplicate[2];
	TestFalse(TEXT("Duplicate roster rejected"), FBaseDetonationAssessment::Evaluate(Duplicate, Present, Squad[0], 100, Result, Error));
	TestTrue(TEXT("Error preserves previous assessment"), !Error.IsEmpty() && Result.ControlledRequiresRestore == Before.ControlledRequiresRestore && Result.OutsideEntrance == Before.OutsideEntrance);
	TestFalse(TEXT("Incomplete squad rejected"), FBaseDetonationAssessment::Evaluate({ Squad[0] }, Present, Squad[0], 100, Result, Error));
	TestFalse(TEXT("Invalid roster identity rejected"), FBaseDetonationAssessment::Evaluate({ Squad[0], Squad[1], Squad[2], FGuid() }, Present, Squad[0], 100, Result, Error));
	TestFalse(TEXT("Unknown controlled droid rejected"), FBaseDetonationAssessment::Evaluate(Squad, Present, FGuid::NewGuid(), 100, Result, Error));
	TestFalse(TEXT("Duplicate presence rejected"), FBaseDetonationAssessment::Evaluate(Squad, { Squad[0], Squad[0] }, Squad[0], 100, Result, Error));
	TestFalse(TEXT("Unknown presence rejected"), FBaseDetonationAssessment::Evaluate(Squad, { FGuid::NewGuid() }, Squad[0], 100, Result, Error));
	TestFalse(TEXT("Nonfinite health rejected"), FBaseDetonationAssessment::Evaluate(Squad, Present, Squad[0], std::numeric_limits<float>::quiet_NaN(), Result, Error));
	TestTrue(TEXT("All rejected inputs preserve assessment"), Result.ControlledRequiresRestore == Before.ControlledRequiresRestore && Result.OutsideEntrance == Before.OutsideEntrance && !Error.IsEmpty());
	TestTrue(TEXT("No droids present assessed"), FBaseDetonationAssessment::Evaluate(Squad, {}, Squad[0], 100, Result, Error));
	TestTrue(TEXT("No presence requires restore and lists all in order"), Result.ControlledRequiresRestore && Result.OutsideEntrance == Squad && Error.IsEmpty());
	return true;
}
#endif
