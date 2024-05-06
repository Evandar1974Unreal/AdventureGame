// Fill out your copyright notice in the Description page of Project Settings.

#include "EquipmentInventoryComponent.h"
#include "Globals.h"
#include "UObject/Class.h"
#include "AdventureGameCharacter.h"
#include "WeaponActor.h"


// Sets default values for this component's properties
UEquipmentInventoryComponent::UEquipmentInventoryComponent()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = true;

	// ...
}


// Called when the game starts
void UEquipmentInventoryComponent::BeginPlay()
{
	Super::BeginPlay();
	DroidCharacter = Cast<AAdventureGameCharacter>(GetOwner());
	// ...

}


// Called every frame
void UEquipmentInventoryComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// ...
}

bool UEquipmentInventoryComponent::InitInventory(int32 InventorySize)
{
	UE_LOG(LogTemp, Warning, TEXT("InitEquipmentInventory"));
	Inventory.Empty();
	uint8 byte = (uint8)E_EquipmentSlot::ES_TotalCount;
	UE_LOG(LogTemp, Warning, TEXT("byte: %d"), byte);
	for (int32 i = 0; i < InventorySize + byte; i++)
	{
		Inventory.Add(F_InventoryItem());
	}
	return true;
}

void UEquipmentInventoryComponent::GetEmptyInventorySpace(int32& Index, bool& Success)
{
	uint8 byte = (uint8)E_EquipmentSlot::ES_TotalCount;

	for (int32 i = 0; i < Inventory.Num(); i++)
	{
		if (!Inventory[i].Icon)
		{
			UE_LOG(LogTemp, Warning, TEXT("Empty slot found at index: %d"), i);
			if (i >= byte)
			{
				LocalIndex = i;
				bLocalSuccess = true;
				break;
			}
		}
	}
	Index = LocalIndex;
	Success = bLocalSuccess;

}

bool UEquipmentInventoryComponent::SetInventoryItem(int32 Index, F_InventoryItem Item)
{
	bool result = Super::SetInventoryItem(Index, Item);
	UpdateEquipedMeshes(Index);
	return result;
}

bool UEquipmentInventoryComponent::ClearInventoryItem(int32 Index)
{
	bool result = Super::ClearInventoryItem(Index);
	UpdateEquipedMeshes(Index);
	return result;
}

bool UEquipmentInventoryComponent::LoadInventoryItems(TArray<F_InventoryItem> InventoryItems, int32 InventorySize)
{
	uint8 byte = (uint8)E_EquipmentSlot::ES_TotalCount;
	return Super::LoadInventoryItems(InventoryItems, InventorySize + byte);
}

void UEquipmentInventoryComponent::UpdateEquipedMeshes(int32 index)
{
	UE_LOG(LogTemp, Warning, TEXT("UpdateEquipedMeshes %d"),index);
	uint8 byte = (uint8)E_EquipmentSlot::ES_TotalCount;
	if (DroidCharacter && index < byte)
	{
		F_InventoryItem item = GetInventoryItem(index);
		LocalWeapon = item.Weapon;
		LocalEquipmentMesh = item.EquipmentMesh;
		E_EquipmentSlot slot = E_EquipmentSlot(index);
		switch (slot)
		{
		case E_EquipmentSlot::ES_Head:
			UE_LOG(LogTemp, Warning, TEXT("Setting head mesh"));
			DroidCharacter->Server_SetHeadMesh(LocalEquipmentMesh);
			break;
		case E_EquipmentSlot::ES_Neck:
			DroidCharacter->NeckMesh = LocalEquipmentMesh;
			break;
		case E_EquipmentSlot::ES_Torso:
			DroidCharacter->TorsoMesh = LocalEquipmentMesh;
			break;
		case E_EquipmentSlot::ES_Belly:
			DroidCharacter->BellyMesh = LocalEquipmentMesh;
			break;
		case E_EquipmentSlot::ES_Pelvis:
			DroidCharacter->PelvisMesh = LocalEquipmentMesh;
			break;
		case E_EquipmentSlot::ES_LeftUpperArm:
			DroidCharacter->LUpperArmMesh = LocalEquipmentMesh;
			break;
		case E_EquipmentSlot::ES_LeftLowerArm:
			DroidCharacter->LLowerArmMesh = LocalEquipmentMesh;
			break;
		case E_EquipmentSlot::ES_LeftHand:
			DroidCharacter->LHandMesh = LocalEquipmentMesh;
			break;
		case E_EquipmentSlot::ES_RightUpperArm:
			DroidCharacter->RUpperArmMesh = LocalEquipmentMesh;
			break;
		case E_EquipmentSlot::ES_RightLowerArm:
			DroidCharacter->RLowerArmMesh = LocalEquipmentMesh;
			break;
		case E_EquipmentSlot::ES_RightHand:
			DroidCharacter->RHandMesh = LocalEquipmentMesh;
			break;
		case E_EquipmentSlot::ES_LeftUpperLeg:
			DroidCharacter->LUpperLegMesh = LocalEquipmentMesh;
			break;
		case E_EquipmentSlot::ES_LeftLowerLeg:
			DroidCharacter->LLowerLegMesh = LocalEquipmentMesh;
			break;
		case E_EquipmentSlot::ES_LeftFoot:
			DroidCharacter->LFootMesh = LocalEquipmentMesh;
			break;
		case E_EquipmentSlot::ES_RightUpperLeg:
			DroidCharacter->RUpperLegMesh = LocalEquipmentMesh;
			break;
		case E_EquipmentSlot::ES_RightLowerLeg:
			DroidCharacter->RLowerLegMesh = LocalEquipmentMesh;
			break;
		case E_EquipmentSlot::ES_RightFoot:
			DroidCharacter->RFootMesh = LocalEquipmentMesh;
			break;
		case E_EquipmentSlot::ES_LeftToes:
			DroidCharacter->LToesMesh = LocalEquipmentMesh;
			break;
		case E_EquipmentSlot::ES_RightToes:
			DroidCharacter->RToesMesh = LocalEquipmentMesh;
			break;
		case E_EquipmentSlot::ES_RightShoulder:
			DroidCharacter->RClavicleMesh = LocalEquipmentMesh;
			break;
		case E_EquipmentSlot::ES_LeftShoulder:
			DroidCharacter->LClavicleMesh = LocalEquipmentMesh;
			break;
		case E_EquipmentSlot::ES_Misc:
			break;
		case E_EquipmentSlot::ES_Module:
			break;
		case E_EquipmentSlot::ES_Weapon:
			UpdateWeaponMeshes(LocalWeapon, LocalEquipmentMesh);
			break;
		default:
			break;
		}
	}
}

void UEquipmentInventoryComponent::UpdateWeaponMeshes(AWeaponActor* Weapon, UStaticMesh* EquipmentMesh)
{
	
	LocalWeapon = Weapon;
	LocalEquipmentMesh = EquipmentMesh;
	if (DroidCharacter->MainHandWeaponReference)
	{
		DroidCharacter->MainHandWeaponReference->Destroy();
		DroidCharacter->MainHandWeaponReference = nullptr;
	}
	if (!DroidCharacter->MainHandWeaponReference)
	{
		DroidCharacter->MainHandMesh = nullptr;
	}
	if (!LocalWeapon)
	{
		return;
	}
	if (LocalWeapon)
	{
		DroidCharacter->MainHandWeaponReference = GetWorld()->SpawnActor<AWeaponActor>(LocalWeapon->GetClass(), DroidCharacter->GetActorLocation(), DroidCharacter->GetActorRotation());
		DroidCharacter->MainHandWeaponReference->AttachToComponent(DroidCharacter->GetMesh(), FAttachmentTransformRules::SnapToTargetIncludingScale, sockets.MainHand);
		

	}

}

bool UEquipmentInventoryComponent::Server_InitInventory_Validate(int32 InventorySize)
{
	return true;
}

void UEquipmentInventoryComponent::Server_InitInventory_Implementation(int32 InventorySize)
{
	InitInventory(InventorySize);
}

