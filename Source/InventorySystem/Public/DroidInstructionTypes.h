#pragma once

#include "CoreMinimal.h"
#include "DroidInstructionTypes.generated.h"

UENUM(BlueprintType)
enum class EDroidCondition : uint8
{
	Always, EnemyVisible, EnemyInRange, HealthBelow, EnergyBelow, MagazineEmpty, LeaderDistant
};

UENUM(BlueprintType)
enum class EDroidTarget : uint8
{
	Self, NearestEnemy, LeaderThreat, Leader, NearestAlly
};

UENUM(BlueprintType)
enum class EDroidAction : uint8
{
	Attack, Reload, Supply, Follow, Hold
};

USTRUCT(BlueprintType)
struct FDroidInstruction
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool Enabled = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) EDroidCondition Condition = EDroidCondition::Always;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) EDroidTarget Target = EDroidTarget::Self;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) EDroidAction Action = EDroidAction::Hold;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Threshold = 30;
};

USTRUCT(BlueprintType)
struct FDroidProgram
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Version = 1;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FDroidInstruction> Rules;
};

USTRUCT(BlueprintType)
struct FDroidRuleContext
{
	GENERATED_BODY()
	UPROPERTY(BlueprintReadWrite) bool DirectControl = false;
	UPROPERTY(BlueprintReadWrite) bool Disabled = false;
	UPROPERTY(BlueprintReadWrite) bool EnemyVisible = false;
	UPROPERTY(BlueprintReadWrite) bool EnemyInRange = false;
	UPROPERTY(BlueprintReadWrite) bool LeaderThreat = false;
	UPROPERTY(BlueprintReadWrite) bool LeaderAvailable = false;
	UPROPERTY(BlueprintReadWrite) bool AllyAvailable = false;
	UPROPERTY(BlueprintReadWrite) bool CanAttack = false;
	UPROPERTY(BlueprintReadWrite) bool CanPursue = false;
	UPROPERTY(BlueprintReadWrite) bool MagazineEmpty = false;
	UPROPERTY(BlueprintReadWrite) bool CanReload = false;
	UPROPERTY(BlueprintReadWrite) bool CanSupply = false;
	UPROPERTY(BlueprintReadWrite) float HealthPercent = 100;
	UPROPERTY(BlueprintReadWrite) float EnergyPercent = 100;
	UPROPERTY(BlueprintReadWrite) float LeaderDistance = 0;
};
