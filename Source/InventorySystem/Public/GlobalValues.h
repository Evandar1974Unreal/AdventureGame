// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ItemInstance.h"
//#include "Engine/DataTable.h"
#include "GlobalValues.generated.h"

/**
 *
 */


UENUM(BlueprintType)
enum class E_ItemType : uint8
{
	IT_Equipment UMETA(DisplayName = "Equipment"),
	IT_Curency UMETA(DisplayName = "Curency"),
	IT_Consumable UMETA(DisplayName = "Consumable"),
	IT_Misc UMETA(DisplayName = "Misc")
};

UENUM(BlueprintType)
enum class E_Quality : uint8
{
	Q_Poor UMETA(DisplayName = "Poor"),
	Q_Common UMETA(DisplayName = "Common"),
	Q_Uncommon UMETA(DisplayName = "Uncommon"),
	Q_Rare UMETA(DisplayName = "Rare"),
	Q_Epic UMETA(DisplayName = "Epic"),
	Q_Legendary UMETA(DisplayName = "Legendary")
};

UENUM(BlueprintType)
enum class E_EquipmentType : uint8
{
	ET_Weapon UMETA(DisplayName = "Weapon"),
	ET_Armor UMETA(DisplayName = "Armor"),
	ET_Accessory UMETA(DisplayName = "Processor"),
	ET_Module UMETA(DisplayName = "Module"),
	ET_Upgrade UMETA(DisplayName = "Upgrade"),
	ET_Misc UMETA(DisplayName = "Misc")
};

UENUM(BlueprintType)
enum class E_EquipedWeaponClass : uint8
{
	EWC_None UMETA(DisplayName = "None"),
	EWC_Pistol UMETA(DisplayName = "Pistol"),
	EWC_Rifle UMETA(DisplayName = "Rifle"),
	EWC_Shotgun UMETA(DisplayName = "Shotgun"),
	EWC_Sword UMETA(DisplayName = "Sword"),
	EWC_Axe UMETA(DisplayName = "Axe")
};


UENUM(BlueprintType)
enum class E_EquipmentSlot : uint8
{
	ES_Head UMETA(DisplayName = "Head"),
	ES_Neck UMETA(DisplayName = "Neck"),
	ES_Torso UMETA(DisplayName = "Torso"),
	ES_LeftShoulder UMETA(DisplayName = "Left Shoulder"),
	ES_RightShoulder UMETA(DisplayName = "Right Shoulder"),
	ES_Pelvis UMETA(DisplayName = "Pelvis"),
	ES_Belly UMETA(DisplayName = "Belly"),
	ES_LeftUpperArm UMETA(DisplayName = "Left Upper Arm"),
	ES_RightUpperArm UMETA(DisplayName = "Right Upper Arm"),
	ES_LeftLowerArm UMETA(DisplayName = "Left Lower Arm"),
	ES_RightLowerArm UMETA(DisplayName = "Right Lower Arm"),
	ES_LeftHand UMETA(DisplayName = "Left Hand"),
	ES_RightHand UMETA(DisplayName = "Right Hand"),
	ES_LeftUpperLeg UMETA(DisplayName = "Left Upper Leg"),
	ES_RightUpperLeg UMETA(DisplayName = "Right Upper Leg"),
	ES_LeftLowerLeg UMETA(DisplayName = "Left Lower Leg"),
	ES_RightLowerLeg UMETA(DisplayName = "Right Lower Leg"),
	ES_LeftFoot UMETA(DisplayName = "Left Foot"),
	ES_RightFoot UMETA(DisplayName = "Right Foot"),
	ES_LeftToes UMETA(DisplayName = "Left Toes"),
	ES_RightToes UMETA(DisplayName = "Right Toes"),
	ES_Weapon UMETA(DisplayName = "Weapon"),
	ES_Accessory UMETA(DisplayName = "Processor"),
	ES_Module UMETA(DisplayName = "Module"),
	ES_Upgrade UMETA(DisplayName = "Upgrade"),
	ES_Misc UMETA(DisplayName = "Misc"),
	ES_TotalCount UMETA(Hidden)
};
ENUM_RANGE_BY_COUNT(E_EquipmentSlot, E_EquipmentSlot::ES_TotalCount)

UENUM(BlueprintType)
enum class E_EquipmentSlotType : uint8
{
	EST_Head UMETA(DisplayName = "Head"),
	EST_Neck UMETA(DisplayName = "Neck"),
	EST_Torso UMETA(DisplayName = "Torso"),
	EST_LeftShoulder UMETA(DisplayName = "Left Shoulder"),
	EST_RightShoulder UMETA(DisplayName = "Right Shoulder"),
	EST_Pelvis UMETA(DisplayName = "Pelvis"),
	EST_Belly UMETA(DisplayName = "Belly"),
	EST_LeftUpperArm UMETA(DisplayName = "Left Upper Arm"),
	EST_RightUpperArm UMETA(DisplayName = "Right Upper Arm"),
	EST_LeftLowerArm UMETA(DisplayName = "Left Lower Arm"),
	EST_RightLowerArm UMETA(DisplayName = "Right Lower Arm"),
	EST_LeftHand UMETA(DisplayName = "Left Hand"),
	EST_RightHand UMETA(DisplayName = "Right Hand"),
	EST_LeftUpperLeg UMETA(DisplayName = "Left Upper Leg"),
	EST_RightUpperLeg UMETA(DisplayName = "Right Upper Leg"),
	EST_LeftLowerLeg UMETA(DisplayName = "Left Lower Leg"),
	EST_RightLowerLeg UMETA(DisplayName = "Right Lower Leg"),
	EST_LeftFoot UMETA(DisplayName = "Left Foot"),
	EST_RightFoot UMETA(DisplayName = "Right Foot"),
	EST_LeftToes UMETA(DisplayName = "Left Toes"),
	EST_RightToes UMETA(DisplayName = "Right Toes"),
	EST_Weapon UMETA(DisplayName = "Weapon"),
	EST_Accessory UMETA(DisplayName = "Processor"),
	EST_Module UMETA(DisplayName = "Module"),
	EST_Upgrade UMETA(DisplayName = "Upgrade"),
	EST_Misc UMETA(DisplayName = "Misc")
};


UENUM(BlueprintType)
enum class E_Classes : uint8
{
	C_Soldier UMETA(DisplayName = "Soldier"),
	C_Scout UMETA(DisplayName = "Scout"),
	C_Sniper UMETA(DisplayName = "Sniper"),
	C_Medic UMETA(DisplayName = "Medic"),
	C_Tech UMETA(DisplayName = "Tech"),
	C_Engineer UMETA(DisplayName = "Engineer"),
	C_Berserker UMETA(DisplayName = "Berserker"),
	C_Psychic UMETA(DisplayName = "Psychic"),
	C_Hacker UMETA(DisplayName = "Hacker"),
	C_Saboteur UMETA(DisplayName = "Saboteur"),
	C_Spy UMETA(DisplayName = "Spy"),
	C_Marksman UMETA(DisplayName = "Marksman"),
	C_Scientist UMETA(DisplayName = "Scientist"),
	C_Cyborg UMETA(DisplayName = "Cyborg"),
	C_Mutant UMETA(DisplayName = "Mutant"),
	C_Monster UMETA(DisplayName = "Monster"),
	C_Alien UMETA(DisplayName = "Alien"),
	C_Robot UMETA(DisplayName = "Robot"),
	C_Mech UMETA(DisplayName = "Mech"),
	C_Drone UMETA(DisplayName = "Drone"),
	C_Vehicle UMETA(DisplayName = "Vehicle"),
	C_Mount UMETA(DisplayName = "Mount"),
	C_Pet UMETA(DisplayName = "Pet"),
	C_Companion UMETA(DisplayName = "Companion"),
	C_Familiar UMETA(DisplayName = "Familiar"),
	C_Summon UMETA(DisplayName = "Summon"),
	C_Spirit UMETA(DisplayName = "Spirit"),
	C_Ghost UMETA(DisplayName = "Ghost"),
	C_Demon UMETA(DisplayName = "Demon"),
	C_Angel UMETA(DisplayName = "Angel"),
	C_God UMETA(DisplayName = "God"),
	C_Deity UMETA(DisplayName = "Deity"),
	C_Divine UMETA(DisplayName = "Divine"),
	C_DemiGod UMETA(DisplayName = "DemiGod"),
	C_Ascended UMETA(DisplayName = "Ascended"),
	C_ElderGod UMETA(DisplayName = "ElderGod"),
	C_OldOne UMETA(DisplayName = "OldOne"),
	C_Ancient UMETA(DisplayName = "Ancient"),
	C_Prime UMETA(DisplayName = "Prime"),
	C_Apex UMETA(DisplayName = "Apex"),
	C_Absolute UMETA(Hidden)
};

USTRUCT(BlueprintType)
struct F_ToolTipInfo
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	class UTexture2D* Icon = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName Name = "None";
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText Description = FText::FromString("");
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	E_ItemType Type = E_ItemType::IT_Misc;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	E_EquipmentType EquipmentType = E_EquipmentType::ET_Misc;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	E_EquipmentSlot EquipmentSlot = E_EquipmentSlot::ES_Misc;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	E_Quality Quality = E_Quality::Q_Common;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	E_EquipmentSlotType EquipmentSlotType = E_EquipmentSlotType::EST_Misc;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float Duration = 0.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float Damage = 0.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float Armor = 0.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float Health = 0.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float Energy = 0.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float Speed = 0.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float Value = 0.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float Weight = 0.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bStackable = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 StackSize = 1;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 MaxStackSize = 1;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Level = 1;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float Durability = 0.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float MaxDurability = 0.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Charges = 1;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 MaxCharges = 1;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float Range = 0.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float FireRate = 0.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float Accuracy = 0.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float ReloadSpeed = 0.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int MagazineSize = 1;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int MaxAmmo = 1;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText AmmoType = FText::FromString("none");
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int AmmoPerShot = 1;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float EnergyPerShot = 0.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float EnergyPerSecond = 0.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float EnergyPerUse = 0.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Strength = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Dexterity = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float EnergyDrain = 0.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float EnergyGeneration = 0.0f;
};

USTRUCT(BlueprintType)
struct F_QualityColours
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FLinearColor poor = FLinearColor(0.3f, 0.3f, 0.3f, 1.0f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FLinearColor Common = FLinearColor(1.0f, 1.0f, 1.0f, 1.0f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FLinearColor Uncommon = FLinearColor(0.12f, 1.0f, 0.0f, 1.0f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FLinearColor Rare = FLinearColor(0.0f, 0.44f, 0.87f, 1.0f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FLinearColor Epic = FLinearColor(0.64f, 0.21f, 0.93f, 1.0f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FLinearColor Legendary = FLinearColor(1.0f, 0.5f, 0.0f, 1.0f);
};

USTRUCT(BlueprintType)
struct F_LootList
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName ID = "None";
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bUnique = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 MinAmount = 1;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 MaxAmount = 1;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float DropChance = 50.0f;
};

USTRUCT(BlueprintType)
struct F_ItemInformation
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FGuid InstanceId;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	F_ToolTipInfo ToolTip;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText Details;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName ID = "None";
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName Name = "None";
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	UTexture2D* Icon = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	E_ItemType Type = E_ItemType::IT_Misc;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	E_Quality Quality = E_Quality::Q_Common;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Amount = 1;

};

USTRUCT(BlueprintType)
struct F_Item
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName ID = "None";
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Amount = 1;
};

USTRUCT(BlueprintType)
struct F_InventoryItem : public FTableRowBase
{
	GENERATED_USTRUCT_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FItemInstance Instance;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName ID = "None";
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	class UTexture2D* Icon = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName Name = "None";
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText Description = FText::FromString("None");
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	E_Quality Quality = E_Quality::Q_Common;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	E_ItemType ItemType = E_ItemType::IT_Misc;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Amount = 1;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bStackable = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 MaxStackSize = 1;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bIsDropable = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	class UStaticMesh* WorldMesh = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Health = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float Duration = 0.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	class ABaseWeaponActor* Weapon = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	class UStaticMesh* EquipmentMesh = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	class UMaterial* EquipmentMaterial = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	E_EquipmentType EquipmentType = E_EquipmentType::ET_Misc;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	E_EquipmentSlot EquipmentSlot = E_EquipmentSlot::ES_Misc;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	E_EquipmentSlotType EquipmentSlotType = E_EquipmentSlotType::EST_Misc;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float Damage = 0.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float Armor = 0.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float EnergyDrain = 0.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float EnergyGeneration = 0.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Strength = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Dexterity = 0;


};

USTRUCT(BlueprintType)
struct F_EquipmentSockets
{
	GENERATED_BODY()
	F_EquipmentSockets()
	{
		Head = "head";
		Torso = "spine_03";
		L_LowerLeg = "calf_l";
		L_UpperLeg = "thigh_l";
		L_Foot = "foot_l";
		L_Hand = "hand_l";
		L_UpperArm = "upperarm_l";
		L_LowerArm = "lowerarm_l";
		R_LowerLeg = "calf_r";
		R_UpperLeg = "thigh_r";
		R_Foot = "foot_r";
		R_Hand = "hand_r";
		R_UpperArm = "upperarm_r";
		R_LowerArm = "lowerarm_r";
		R_Clavicle = "clavicle_r";
		L_Clavicle = "clavicle_l";
		Pelvis = "pelvis";
		Belly = "spine_01";
		Neck = "neck_01";
		L_Toes = "ball_l";
		R_Toes = "ball_r";
		MainHand = "hand_r";
	}

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName Head = "head";
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName Torso = "spine_03";
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName L_LowerLeg = "calf_l";
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName L_UpperLeg = "thigh_l";
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName L_Foot = "foot_l";
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName L_Hand = "hand_l";
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName L_UpperArm = "upperarm_l";
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName L_LowerArm = "lowerarm_l";
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName R_LowerLeg = "calf_r";
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName R_UpperLeg = "thigh_r";
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName R_Foot = "foot_r";
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName R_Hand = "hand_r";
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName R_UpperArm = "upperarm_r";
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName R_LowerArm = "lowerarm_r";
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName L_Clavicle = "clavicle_l";
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName R_Clavicle = "clavicle_r";
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName Belly = "spine_01";
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName Neck = "neck_01";
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName R_Toes = "ball_r";
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName L_Toes = "ball_l";
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName Pelvis = "pelvis";
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName MainHand = "hand_r";
};

USTRUCT(BlueprintType)
struct F_ContainerInfo
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName Name = "None";
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	uint8 SlotsPerRow = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bIsStorageContainer = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 StorageInventorySize = 0;
};

USTRUCT(BlueprintType)
struct F_NPCItems : public FTableRowBase
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName Head;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName Neck;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName Torso;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName LeftUpperArm;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName LeftLowerArm;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName LeftHand;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName RightUpperArm;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName RightLowerArm;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName RightHand;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName LeftUpperLeg;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName LeftLowerLeg;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName LeftFoot;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName LeftToes;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName RightUpperLeg;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName RightLowerLeg;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName RightFoot;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName RightToes;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName L_Clavicle;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName R_Clavicle;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName Pelvis;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName Belly;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName MainHand;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName OffHand;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<F_Item> Inventory;


};

template <typename T>
static void SetArrayElement(T item, TArray<T>& item_array, int32 index)
{
	if (item_array.Num() - 1 < index)
		item_array.SetNum(index);

	item_array[index] = item;
}

