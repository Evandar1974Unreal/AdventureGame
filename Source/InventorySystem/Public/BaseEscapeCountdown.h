#pragma once

#include "CoreMinimal.h"

struct FBaseDetonationAssessment
{
	TArray<FGuid> OutsideEntrance;
	bool ControlledRequiresRestore = false;

	static bool Evaluate(const TArray<FGuid>& Squad, const TArray<FGuid>& Present,
		const FGuid& Controlled, float ControlledHealth, FBaseDetonationAssessment& Out, FString& Error)
	{
		if (Squad.Num() != 4 || !Controlled.IsValid() || !FMath::IsFinite(ControlledHealth))
		{ Error = TEXT("Invalid detonation squad or controlled droid state."); return false; }
		TSet<FGuid> Roster;
		for (const FGuid& Id : Squad)
		{
			if (!Id.IsValid() || Roster.Contains(Id))
			{ Error = TEXT("Detonation squad identities must be valid and distinct."); return false; }
			Roster.Add(Id);
		}
		if (!Roster.Contains(Controlled))
		{ Error = TEXT("The controlled droid is not in the detonation squad."); return false; }
		TSet<FGuid> PresentIds;
		for (const FGuid& Id : Present)
		{
			if (!Roster.Contains(Id) || PresentIds.Contains(Id))
			{ Error = TEXT("Entrance presence contains an unknown or duplicate droid."); return false; }
			PresentIds.Add(Id);
		}
		FBaseDetonationAssessment Candidate;
		for (const FGuid& Id : Squad) { if (!PresentIds.Contains(Id)) { Candidate.OutsideEntrance.Add(Id); } }
		Candidate.ControlledRequiresRestore = ControlledHealth <= 0 || !PresentIds.Contains(Controlled);
		Out = MoveTemp(Candidate);
		Error.Empty();
		return true;
	}
};

enum class EBaseEscapeCountdownState : uint8
{
	Unarmed,
	Armed,
	Escaped,
	Detonated
};

class FBaseEscapeCountdown
{
public:
	bool Arm(int32 Seconds, FString& Error)
	{
		if (State != EBaseEscapeCountdownState::Unarmed)
		{ Error = TEXT("The explosive countdown cannot be changed or restarted."); return false; }
		if (Seconds < 30 || Seconds > 120)
		{ Error = TEXT("The explosive countdown must be between 30 and 120 seconds."); return false; }
		Remaining = Seconds;
		State = EBaseEscapeCountdownState::Armed;
		Error.Empty();
		return true;
	}

	bool Advance(double Seconds, FString& Error)
	{
		if (State != EBaseEscapeCountdownState::Armed)
		{ Error = TEXT("No explosive countdown is active."); return false; }
		if (!FMath::IsFinite(Seconds) || Seconds < 0)
		{ Error = TEXT("Countdown elapsed time must be finite and nonnegative."); return false; }
		Remaining = FMath::Max(0.0, Remaining - Seconds);
		if (Remaining == 0) { State = EBaseEscapeCountdownState::Detonated; }
		Error.Empty();
		return true;
	}

	bool Escape(FString& Error)
	{
		if (State != EBaseEscapeCountdownState::Armed)
		{ Error = TEXT("The base cannot be escaped without an active countdown."); return false; }
		State = EBaseEscapeCountdownState::Escaped;
		Error.Empty();
		return true;
	}

	EBaseEscapeCountdownState GetState() const { return State; }
	double GetRemaining() const { return Remaining; }
	bool CanSave() const { return State == EBaseEscapeCountdownState::Unarmed || State == EBaseEscapeCountdownState::Escaped; }

private:
	EBaseEscapeCountdownState State = EBaseEscapeCountdownState::Unarmed;
	double Remaining = 0;
};
