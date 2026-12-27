// Fill out your copyright notice in the Description page of Project Settings.

#include "CharacterInventoryComponent.h"
#include "UObject/Class.h"
#include "Components/StaticMeshComponent.h"
#include "MainGameCharacter.h"
#include "BaseWeaponActor.h"


// Sets default values for this component's properties
UCharacterInventoryComponent::UCharacterInventoryComponent()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = true;

	// ...
}


// Called when the game starts
void UCharacterInventoryComponent::BeginPlay()
{
	Super::BeginPlay();
	DroidCharacter = Cast<AMainGameCharacter>(GetOwner());
	// ...

}


// Called every frame
void UCharacterInventoryComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// ...
}

bool UCharacterInventoryComponent::InitInventory(int32 InventorySize)
{
	Inventory.Empty();
	uint8 byte = (uint8)E_EquipmentSlot::ES_TotalCount;
	for (int32 i = 0; i < InventorySize + byte; i++)
	{
		Inventory.Add(F_InventoryItem());
	}
	return true;
}

void UCharacterInventoryComponent::GetEmptyInventorySpace(int32& Index, bool& Success)
{
	uint8 byte = (uint8)E_EquipmentSlot::ES_TotalCount;
	LocalIndex = INDEX_NONE;
	bLocalSuccess = false;
	for (int32 i = byte; i < Inventory.Num(); i++)
	{
		if (!Inventory[i].Icon)
		{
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

bool UCharacterInventoryComponent::SetInventoryItem(int32 Index, F_InventoryItem Item)
{
	const bool WasRolled = Inventory.IsValidIndex(Index) && Inventory[Index].Instance.Version != 0;
	bool result = Super::SetInventoryItem(Index, Item);
	if (result && !Item.Instance.Version && (!WasRolled || Item.Icon)) { UpdateEquipedMeshes(Index); }
	if (result && DroidCharacter)
	{
		if (Item.Instance.Version && Index == int32(E_EquipmentSlot::ES_Weapon)) { UpdateWeaponMeshes(nullptr, nullptr); }
		DroidCharacter->Items->BindEquipmentInventory(this);
	}
	return result;
}

bool UCharacterInventoryComponent::ClearInventoryItem(int32 Index)
{
	const bool WasRolled = Inventory.IsValidIndex(Index) && Inventory[Index].Instance.Version != 0;
	bool result = Super::ClearInventoryItem(Index);
	if (result && !WasRolled) { UpdateEquipedMeshes(Index); }
	if (result && DroidCharacter) { DroidCharacter->Items->BindEquipmentInventory(this); }
	return result;
}

bool UCharacterInventoryComponent::LoadInventoryItems(TArray<F_InventoryItem> InventoryItems, int32 InventorySize)
{
	uint8 byte = (uint8)E_EquipmentSlot::ES_TotalCount;
	return Super::LoadInventoryItems(InventoryItems, InventorySize + byte);
}

void UCharacterInventoryComponent::UpdateEquipedMeshes(int32 index)
{
	uint8 byte = (uint8)E_EquipmentSlot::ES_TotalCount;
	if (DroidCharacter && index >= 0 && index < byte)
	{
		F_InventoryItem item = GetInventoryItem(index);
		// Rolled prototype gear changes stats, not the existing droid's body geometry.
		if (item.Instance.Version || index > int32(E_EquipmentSlot::ES_Weapon)) { return; }
		LocalWeapon = item.Weapon;
		LocalEquipmentMesh = item.EquipmentMesh;
		UStaticMeshComponent* EquipmentMeshComponent = nullptr;
		E_EquipmentSlot slot = E_EquipmentSlot(index);
		switch (slot)
		{
		case E_EquipmentSlot::ES_Head:
			DroidCharacter->Server_SetHeadMesh(LocalEquipmentMesh);
			EquipmentMeshComponent = DroidCharacter->Head;
			break;
		case E_EquipmentSlot::ES_Neck:
			DroidCharacter->Server_SetNeckMesh(LocalEquipmentMesh);
			EquipmentMeshComponent = DroidCharacter->Neck;
			break;
		case E_EquipmentSlot::ES_Torso:
			DroidCharacter->Server_SetTorsoMesh(LocalEquipmentMesh);
			EquipmentMeshComponent = DroidCharacter->Torso;
			break;
		case E_EquipmentSlot::ES_Belly:
			DroidCharacter->Server_SetBellyMesh(LocalEquipmentMesh);
			EquipmentMeshComponent = DroidCharacter->Belly;
			break;
		case E_EquipmentSlot::ES_Pelvis:
			DroidCharacter->Server_SetPelvisMesh(LocalEquipmentMesh);
			EquipmentMeshComponent = DroidCharacter->Pelvis;
			break;
		case E_EquipmentSlot::ES_LeftUpperArm:
			DroidCharacter->Server_SetLUpperArmMesh(LocalEquipmentMesh);
			EquipmentMeshComponent = DroidCharacter->L_UpperArm;
			break;
		case E_EquipmentSlot::ES_LeftLowerArm:
			DroidCharacter->Server_SetLLowerArmMesh(LocalEquipmentMesh);
			EquipmentMeshComponent = DroidCharacter->L_LowerArm;
			break;
		case E_EquipmentSlot::ES_LeftHand:
			DroidCharacter->Server_SetLHandMesh(LocalEquipmentMesh);
			EquipmentMeshComponent = DroidCharacter->L_Hand;
			break;
		case E_EquipmentSlot::ES_RightUpperArm:
			DroidCharacter->Server_SetRUpperArmMesh(LocalEquipmentMesh);
			EquipmentMeshComponent = DroidCharacter->R_UpperArm;
			break;
		case E_EquipmentSlot::ES_RightLowerArm:
			DroidCharacter->Server_SetRLowerArmMesh(LocalEquipmentMesh);
			EquipmentMeshComponent = DroidCharacter->R_LowerArm;
			break;
		case E_EquipmentSlot::ES_RightHand:
			DroidCharacter->Server_SetRHandMesh(LocalEquipmentMesh);
			EquipmentMeshComponent = DroidCharacter->R_Hand;
			break;
		case E_EquipmentSlot::ES_LeftUpperLeg:
			DroidCharacter->Server_SetLUpperLegMesh(LocalEquipmentMesh);
			EquipmentMeshComponent = DroidCharacter->L_UpperLeg;
			break;
		case E_EquipmentSlot::ES_LeftLowerLeg:
			DroidCharacter->Server_SetLLowerLegMesh(LocalEquipmentMesh);
			EquipmentMeshComponent = DroidCharacter->L_LowerLeg;
			break;
		case E_EquipmentSlot::ES_LeftFoot:
			DroidCharacter->Server_SetLFootMesh(LocalEquipmentMesh);
			EquipmentMeshComponent = DroidCharacter->L_Foot;
			break;
		case E_EquipmentSlot::ES_RightUpperLeg:
			DroidCharacter->Server_SetRUpperLegMesh(LocalEquipmentMesh);
			EquipmentMeshComponent = DroidCharacter->R_UpperLeg;
			break;
		case E_EquipmentSlot::ES_RightLowerLeg:
			DroidCharacter->Server_SetRLowerLegMesh(LocalEquipmentMesh);
			EquipmentMeshComponent = DroidCharacter->R_LowerLeg;
			break;
		case E_EquipmentSlot::ES_RightFoot:
			DroidCharacter->Server_SetRFootMesh(LocalEquipmentMesh);
			EquipmentMeshComponent = DroidCharacter->R_Foot;
			break;
		case E_EquipmentSlot::ES_LeftToes:
			DroidCharacter->Server_SetLToesMesh(LocalEquipmentMesh);
			EquipmentMeshComponent = DroidCharacter->L_Toes;
			break;
		case E_EquipmentSlot::ES_RightToes:
			DroidCharacter->Server_SetRToesMesh(LocalEquipmentMesh);
			EquipmentMeshComponent = DroidCharacter->R_Toes;
			break;
		case E_EquipmentSlot::ES_RightShoulder:
			DroidCharacter->Server_SetRClavicleMesh(LocalEquipmentMesh);
			EquipmentMeshComponent = DroidCharacter->R_Clavicle;
			break;
		case E_EquipmentSlot::ES_LeftShoulder:
			DroidCharacter->Server_SetLClavicleMesh(LocalEquipmentMesh);
			EquipmentMeshComponent = DroidCharacter->L_Clavicle;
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

		if (EquipmentMeshComponent)
		{
			EquipmentMeshComponent->SetMaterial(0, item.EquipmentMaterial);
		}
	}
}

void UCharacterInventoryComponent::UpdateWeaponMeshes(ABaseWeaponActor* Weapon, UStaticMesh* EquipmentMesh)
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
		DroidCharacter->MainHandWeaponReference = GetWorld()->SpawnActor<ABaseWeaponActor>(LocalWeapon->GetClass(), DroidCharacter->GetActorLocation(), DroidCharacter->GetActorRotation());
		DroidCharacter->MainHandWeaponReference->AttachToComponent(DroidCharacter->GetMesh(), FAttachmentTransformRules::SnapToTargetIncludingScale, sockets.MainHand);
		

	}

}

bool UCharacterInventoryComponent::Server_InitInventory_Validate(int32 InventorySize)
{
	return true;
}

void UCharacterInventoryComponent::Server_InitInventory_Implementation(int32 InventorySize)
{
	InitInventory(InventorySize);
}

