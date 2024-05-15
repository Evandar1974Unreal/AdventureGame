// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "InputActionValue.h"
#include "InventorySystem/Public/GlobalValues.h"
#include "DroidCharacter.generated.h"



UCLASS(config=Game)
class ADroidCharacter : public ACharacter
{
	GENERATED_BODY()



public:
	ADroidCharacter(const FObjectInitializer& ObjectInitializer);
	
	void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:

		
	F_EquipmentSockets sockets;
protected:
	// APawn interface


public:

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DroidComponent")
	class UStaticMeshComponent* R_Toes = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DroidComponent")
	class UStaticMeshComponent* R_Foot = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DroidComponent")
	class UStaticMeshComponent* R_LowerLeg = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DroidComponent")
	class UStaticMeshComponent* R_UpperLeg = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DroidComponent")
	class UStaticMeshComponent* L_Toes = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DroidComponent")
	class UStaticMeshComponent* L_Foot = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DroidComponent")
	class UStaticMeshComponent* L_LowerLeg = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DroidComponent")
	class UStaticMeshComponent* L_UpperLeg = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DroidComponent")
	class UStaticMeshComponent* Pelvis = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DroidComponent")
	class UStaticMeshComponent* Belly = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DroidComponent")
	class UStaticMeshComponent* Torso = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DroidComponent")
	class UStaticMeshComponent* Neck = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DroidComponent")
	class UStaticMeshComponent* Head = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DroidComponent")
	class UStaticMeshComponent* R_Hand = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DroidComponent")
	class UStaticMeshComponent* R_LowerArm = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DroidComponent")
	class UStaticMeshComponent* R_UpperArm = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DroidComponent")
	class UStaticMeshComponent* L_Hand = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DroidComponent")
	class UStaticMeshComponent* L_LowerArm = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DroidComponent")
	class UStaticMeshComponent* L_UpperArm = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DroidComponent")
	class UStaticMeshComponent* R_Clavicle = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DroidComponent")
	class UStaticMeshComponent* L_Clavicle = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DroidComponent")
	class USkeletalMeshComponent* MainHand = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ArmourArrays")
	TArray<class UMaterialInstance*> FrameMaterials;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ArmourArrays")
	TArray<class UMaterialInstance*> LightMaterials;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ArmourArrays")
	TArray<class UMaterialInstance*> MediumMaterials;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ArmourArrays")
	TArray<class UMaterialInstance*> HeavyMaterials;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ArmourArrays")
	float ArmourSets = 3.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ArmourArrays")
	float MaterialNPerArmour = 3.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	float WalkSpeed = 200.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	float RunSpeed = 400.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	float SprintSpeed = 600.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	float CrouchSpeed = 100.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	float ProneSpeed = 50.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	float JumpHeight = 300.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	float BaseTurnRate = 45.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	float BaseLookUpRate = 45.0f;
	
	UPROPERTY(Replicated, ReplicatedUsing = OnRep_HeadMesh,  EditAnywhere, BlueprintReadWrite, Category = "InventoryEquipment")
	class UStaticMesh* HeadMesh;
	UPROPERTY(Replicated, ReplicatedUsing = OnRep_TorsoMesh,  EditAnywhere, BlueprintReadWrite, Category = "InventoryEquipment")
	class UStaticMesh* TorsoMesh;
	UPROPERTY(Replicated, ReplicatedUsing = OnRep_LLowerArmMesh,  EditAnywhere, BlueprintReadWrite, Category = "InventoryEquipment")
	class UStaticMesh* LLowerArmMesh;
	UPROPERTY(Replicated, ReplicatedUsing = OnRep_RLowerArmMesh,  EditAnywhere, BlueprintReadWrite, Category = "InventoryEquipment")
	class UStaticMesh* RLowerArmMesh;
	UPROPERTY(Replicated, ReplicatedUsing = OnRep_LUpperArmMesh,  EditAnywhere, BlueprintReadWrite, Category = "InventoryEquipment")
	class UStaticMesh* LUpperArmMesh;
	UPROPERTY(Replicated, ReplicatedUsing = OnRep_RUpperArmMesh,  EditAnywhere, BlueprintReadWrite, Category = "InventoryEquipment")
	class UStaticMesh* RUpperArmMesh;
	UPROPERTY(Replicated, ReplicatedUsing = OnRep_LHandMesh,  EditAnywhere, BlueprintReadWrite, Category = "InventoryEquipment")
	class UStaticMesh* LHandMesh;
	UPROPERTY(Replicated, ReplicatedUsing = OnRep_RHandMesh,  EditAnywhere, BlueprintReadWrite, Category = "InventoryEquipment")
	class UStaticMesh* RHandMesh;
	UPROPERTY(Replicated, ReplicatedUsing = OnRep_LLowerLegMesh,  EditAnywhere, BlueprintReadWrite, Category = "InventoryEquipment")
	class UStaticMesh* LLowerLegMesh;
	UPROPERTY(Replicated, ReplicatedUsing = OnRep_RLowerLegMesh,  EditAnywhere, BlueprintReadWrite, Category = "InventoryEquipment")
	class UStaticMesh* RLowerLegMesh;
	UPROPERTY(Replicated, ReplicatedUsing = OnRep_LUpperLegMesh,  EditAnywhere, BlueprintReadWrite, Category = "InventoryEquipment")
	class UStaticMesh* LUpperLegMesh;
	UPROPERTY(Replicated, ReplicatedUsing = OnRep_RUpperLegMesh, EditAnywhere, BlueprintReadWrite, Category = "InventoryEquipment")
	class UStaticMesh* RUpperLegMesh;
	UPROPERTY(Replicated, ReplicatedUsing = OnRep_LFootMesh,  EditAnywhere, BlueprintReadWrite, Category = "InventoryEquipment")
	class UStaticMesh* LFootMesh;
	UPROPERTY(Replicated, ReplicatedUsing = OnRep_RFootMesh,  EditAnywhere, BlueprintReadWrite, Category = "InventoryEquipment")
	class UStaticMesh* RFootMesh;
	UPROPERTY(Replicated, ReplicatedUsing = OnRep_PelvisMesh,  EditAnywhere, BlueprintReadWrite, Category = "InventoryEquipment")
	class UStaticMesh* PelvisMesh;
	UPROPERTY(Replicated, ReplicatedUsing = OnRep_BellyMesh,  EditAnywhere, BlueprintReadWrite, Category = "InventoryEquipment")
	class UStaticMesh* BellyMesh;
	UPROPERTY(Replicated, ReplicatedUsing = OnRep_NeckMesh,  EditAnywhere, BlueprintReadWrite, Category = "InventoryEquipment")
	class UStaticMesh* NeckMesh;
	UPROPERTY(Replicated, ReplicatedUsing = OnRep_LClavicleMesh,  EditAnywhere, BlueprintReadWrite, Category = "InventoryEquipment")
	class UStaticMesh* LClavicleMesh;
	UPROPERTY(Replicated, ReplicatedUsing = OnRep_RClavicleMesh,  EditAnywhere, BlueprintReadWrite, Category = "InventoryEquipment")
	class UStaticMesh* RClavicleMesh;
	UPROPERTY(Replicated, ReplicatedUsing = OnRep_LToesMesh,  EditAnywhere, BlueprintReadWrite, Category = "InventoryEquipment")
	class UStaticMesh* LToesMesh;
	UPROPERTY(Replicated, ReplicatedUsing = OnRep_RToesMesh,  EditAnywhere, BlueprintReadWrite, Category = "InventoryEquipment")
	class UStaticMesh* RToesMesh;
	UPROPERTY(Replicated, ReplicatedUsing = OnRep_MainHandMesh,  EditAnywhere, BlueprintReadWrite, Category = "InventoryEquipment")
	class USkeletalMesh* MainHandMesh;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InventoryEquipment")
	class AWeaponActor* MainHandWeaponReference;

	UFUNCTION(Reliable, Server)
	void Server_SetHeadMesh(class UStaticMesh* NewMesh);
	UFUNCTION(Reliable, Server)
	void Server_SetTorsoMesh(class UStaticMesh* NewMesh);
	UFUNCTION(Reliable, Server)
	void Server_SetLLowerArmMesh(class UStaticMesh* NewMesh);
	UFUNCTION(Reliable, Server)
	void Server_SetRLowerArmMesh(class UStaticMesh* NewMesh);
	UFUNCTION(Reliable, Server)
	void Server_SetLUpperArmMesh(class UStaticMesh* NewMesh);
	UFUNCTION(Reliable, Server)
	void Server_SetRUpperArmMesh(class UStaticMesh* NewMesh);
	UFUNCTION(Reliable, Server)
	void Server_SetLHandMesh(class UStaticMesh* NewMesh);
	UFUNCTION(Reliable, Server)
	void Server_SetRHandMesh(class UStaticMesh* NewMesh);
	UFUNCTION(Reliable, Server)
	void Server_SetLLowerLegMesh(class UStaticMesh* NewMesh);
	UFUNCTION(Reliable, Server)
	void Server_SetRLowerLegMesh(class UStaticMesh* NewMesh);
	UFUNCTION(Reliable, Server)
	void Server_SetLUpperLegMesh(class UStaticMesh* NewMesh);
	UFUNCTION(Reliable, Server)
	void Server_SetRUpperLegMesh(class UStaticMesh* NewMesh);
	UFUNCTION(Reliable, Server)
	void Server_SetLFootMesh(class UStaticMesh* NewMesh);
	UFUNCTION(Reliable, Server)
	void Server_SetRFootMesh(class UStaticMesh* NewMesh);
	UFUNCTION(Reliable, Server)
	void Server_SetPelvisMesh(class UStaticMesh* NewMesh);
	UFUNCTION(Reliable, Server)
	void Server_SetBellyMesh(class UStaticMesh* NewMesh);
	UFUNCTION(Reliable, Server)
	void Server_SetNeckMesh(class UStaticMesh* NewMesh);
	UFUNCTION(Reliable, Server)
	void Server_SetLClavicleMesh(class UStaticMesh* NewMesh);
	UFUNCTION(Reliable, Server)
	void Server_SetRClavicleMesh(class UStaticMesh* NewMesh);
	UFUNCTION(Reliable, Server)
	void Server_SetLToesMesh(class UStaticMesh* NewMesh);
	UFUNCTION(Reliable, Server)
	void Server_SetRToesMesh(class UStaticMesh* NewMesh);
	UFUNCTION(Reliable, Server)
	void Server_SetMainHandMesh(class USkeletalMesh* NewMesh);



	UFUNCTION()
	void OnRep_HeadMesh();
	UFUNCTION()
	void OnRep_TorsoMesh();
	UFUNCTION()
	void OnRep_LLowerArmMesh();
	UFUNCTION()
	void OnRep_RLowerArmMesh();
	UFUNCTION()
	void OnRep_LUpperArmMesh();
	UFUNCTION()
	void OnRep_RUpperArmMesh();
	UFUNCTION()
	void OnRep_LHandMesh();
	UFUNCTION()
	void OnRep_RHandMesh();
	UFUNCTION()
	void OnRep_LLowerLegMesh();
	UFUNCTION()
	void OnRep_RLowerLegMesh();
	UFUNCTION()
	void OnRep_LUpperLegMesh();
	UFUNCTION()
	void OnRep_RUpperLegMesh();
	UFUNCTION()
	void OnRep_LFootMesh();
	UFUNCTION()
	void OnRep_RFootMesh();
	UFUNCTION()
	void OnRep_PelvisMesh();
	UFUNCTION()
	void OnRep_BellyMesh();
	UFUNCTION()
	void OnRep_NeckMesh();
	UFUNCTION()
	void OnRep_LClavicleMesh();
	UFUNCTION()
	void OnRep_RClavicleMesh();
	UFUNCTION()
	void OnRep_LToesMesh();
	UFUNCTION()
	void OnRep_RToesMesh();
	UFUNCTION()
	void OnRep_MainHandMesh();


	UFUNCTION(BlueprintCallable, Category = "DroidComponent")
	void EquipArmour();

};

