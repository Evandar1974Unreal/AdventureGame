#pragma once

#include "CoreMinimal.h"
#include "DroidInstructionTypes.h"
#include "ItemInstance.generated.h"

UENUM(BlueprintType)
enum class EItemWeaponFamily : uint8
{
	None, Brawling, Blade, Handgun, Rifle, Automatic, Laser, Cannon, Spray
};

UENUM(BlueprintType)
enum class EItemPerk : uint8
{
	Damage, Cadence, Efficiency, Plating, Servo, Articulation, Capacity, Recharge, Sensor
};

USTRUCT(BlueprintType)
struct FItemPerkRoll
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) EItemPerk Kind = EItemPerk::Damage;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Value = 0;
};

USTRUCT(BlueprintType)
struct FItemInstance
{
	GENERATED_BODY()
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) int32 Version = 0;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) FString CatalogHash;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) FGuid Identity;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) int64 Seed = 0;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) int32 Tier = 1;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) int32 Mark = 1;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) EItemWeaponFamily Family = EItemWeaponFamily::None;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TArray<FItemPerkRoll> Perks;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) bool Signature = false;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) float Range = 160;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) float Interval = 0.6f;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) float EnergyCost = 0;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) int32 Pellets = 1;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) int32 MagazineSize = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Ammo = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Reserve = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FDroidProgram Program;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float StoredEnergy = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float StoredFuel = 0;
};
