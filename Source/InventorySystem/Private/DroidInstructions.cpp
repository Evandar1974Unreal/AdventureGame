#include "DroidInstructions.h"

namespace
{
	bool ValidRule(const FDroidInstruction& Rule)
	{
		if (uint8(Rule.Condition) > uint8(EDroidCondition::LeaderDistant) || uint8(Rule.Target) > uint8(EDroidTarget::NearestAlly) ||
			uint8(Rule.Action) > uint8(EDroidAction::Hold) || !FMath::IsFinite(Rule.Threshold)) { return false; }
		const bool Enemy = Rule.Target == EDroidTarget::NearestEnemy || Rule.Target == EDroidTarget::LeaderThreat;
		if ((Rule.Action == EDroidAction::Attack && !Enemy) ||
			((Rule.Action == EDroidAction::Reload || Rule.Action == EDroidAction::Supply || Rule.Action == EDroidAction::Hold) && Rule.Target != EDroidTarget::Self) ||
			(Rule.Action == EDroidAction::Follow && Rule.Target != EDroidTarget::Leader && Rule.Target != EDroidTarget::NearestAlly)) { return false; }
		if (Rule.Condition == EDroidCondition::HealthBelow || Rule.Condition == EDroidCondition::EnergyBelow)
		{ return Rule.Threshold >= 1 && Rule.Threshold <= 100; }
		if (Rule.Condition == EDroidCondition::LeaderDistant) { return Rule.Threshold >= 100 && Rule.Threshold <= 4000; }
		return Rule.Threshold >= 0 && Rule.Threshold <= 4000;
	}
}

int32 UDroidInstructions::Capacity(int32 Mark)
{
	static constexpr int32 Slots[] = {2, 3, 4, 6, 8, 10, 12, 16};
	return Mark >= 1 && Mark <= UE_ARRAY_COUNT(Slots) ? Slots[Mark - 1] : 0;
}

bool UDroidInstructions::IsChip(const F_InventoryItem& Item)
{
	return Item.Instance.Version == 1 && Item.ItemType == E_ItemType::IT_Equipment &&
		Item.EquipmentSlot == E_EquipmentSlot::ES_Accessory && Item.Instance.Family == EItemWeaponFamily::None && !Item.ID.IsNone();
}

bool UDroidInstructions::ValidateProgram(const FDroidProgram& Program, int32 Mark, FString& Error)
{
	const int32 Limit = Capacity(Mark);
	if (Program.Version != 1 || Limit == 0 || Program.Rules.Num() > Limit)
	{ Error = TEXT("Unsupported chip program or instruction capacity exceeded."); return false; }
	for (int32 Index = 0; Index < Program.Rules.Num(); ++Index)
	{
		if (!ValidRule(Program.Rules[Index])) { Error = FString::Printf(TEXT("Instruction %d has invalid condition, target, action or threshold."), Index + 1); return false; }
	}
	Error.Empty(); return true;
}

bool UDroidInstructions::SetProgram(F_InventoryItem& Chip, const FDroidProgram& Program, FString& Error)
{
	if (!IsChip(Chip)) { Error = TEXT("Install a rolled processor chip before programming it."); return false; }
	if (!ValidateProgram(Program, Chip.Instance.Mark, Error)) { return false; }
	Chip.Instance.Program = Program;
	return true;
}

int32 UDroidInstructions::SelectRule(const FDroidProgram& Program, const FDroidRuleContext& C)
{
	if (Program.Version != 1 || Program.Rules.Num() > 16 || C.DirectControl || C.Disabled ||
		!FMath::IsFinite(C.HealthPercent) || !FMath::IsFinite(C.EnergyPercent) || !FMath::IsFinite(C.LeaderDistance)) { return INDEX_NONE; }
	for (int32 Index = 0; Index < Program.Rules.Num(); ++Index)
	{
		const FDroidInstruction& Rule = Program.Rules[Index];
		if (!Rule.Enabled || !ValidRule(Rule)) { continue; }
		bool Match = false;
		switch (Rule.Condition)
		{
		case EDroidCondition::Always: Match = true; break;
		case EDroidCondition::EnemyVisible: Match = C.EnemyVisible; break;
		case EDroidCondition::EnemyInRange: Match = C.EnemyInRange; break;
		case EDroidCondition::HealthBelow: Match = C.HealthPercent < Rule.Threshold; break;
		case EDroidCondition::EnergyBelow: Match = C.EnergyPercent < Rule.Threshold; break;
		case EDroidCondition::MagazineEmpty: Match = C.MagazineEmpty; break;
		case EDroidCondition::LeaderDistant: Match = C.LeaderAvailable && C.LeaderDistance > Rule.Threshold; break;
		}
		const bool TargetValid = Rule.Target == EDroidTarget::Self ||
			(Rule.Target == EDroidTarget::NearestEnemy && C.EnemyVisible) || (Rule.Target == EDroidTarget::LeaderThreat && C.LeaderThreat) ||
			(Rule.Target == EDroidTarget::Leader && C.LeaderAvailable) || (Rule.Target == EDroidTarget::NearestAlly && C.AllyAvailable);
		bool Executable = false;
		switch (Rule.Action)
		{
		case EDroidAction::Attack: Executable = C.CanAttack || C.CanPursue; break;
		case EDroidAction::Reload: Executable = C.CanReload; break;
		case EDroidAction::Supply: Executable = C.CanSupply; break;
		case EDroidAction::Follow: Executable = true; break;
		case EDroidAction::Hold: Executable = true; break;
		}
		if (Match && TargetValid && Executable) { return Index; }
	}
	return INDEX_NONE;
}

FString UDroidInstructions::DescribeRule(const FDroidInstruction& Rule)
{
	if (!ValidRule(Rule)) { return TEXT("Invalid instruction"); }
	static const TCHAR* Conditions[] = {TEXT("Always"), TEXT("Enemy visible"), TEXT("Enemy in range"), TEXT("Health below"), TEXT("Energy below"), TEXT("Magazine empty"), TEXT("Leader farther than")};
	static const TCHAR* Targets[] = {TEXT("self"), TEXT("nearest enemy"), TEXT("leader's threat"), TEXT("leader"), TEXT("nearest ally")};
	static const TCHAR* Actions[] = {TEXT("attack"), TEXT("reload"), TEXT("use supplies"), TEXT("follow"), TEXT("hold")};
	FString Condition = Conditions[uint8(Rule.Condition)];
	if (Rule.Condition == EDroidCondition::HealthBelow || Rule.Condition == EDroidCondition::EnergyBelow) { Condition += FString::Printf(TEXT(" %.0f%%"), Rule.Threshold); }
	else if (Rule.Condition == EDroidCondition::LeaderDistant) { Condition += FString::Printf(TEXT(" %.0f units"), Rule.Threshold); }
	return FString::Printf(TEXT("%s%s -> %s (%s)"), Rule.Enabled ? TEXT("") : TEXT("[disabled] "), *Condition, Actions[uint8(Rule.Action)], Targets[uint8(Rule.Target)]);
}

FDroidProgram UDroidInstructions::StarterProgram()
{
	FDroidProgram Program;
	FDroidInstruction Attack; Attack.Condition = EDroidCondition::EnemyVisible; Attack.Target = EDroidTarget::NearestEnemy; Attack.Action = EDroidAction::Attack;
	FDroidInstruction Follow; Follow.Target = EDroidTarget::Leader; Follow.Action = EDroidAction::Follow;
	Program.Rules = {Attack, Follow}; return Program;
}
