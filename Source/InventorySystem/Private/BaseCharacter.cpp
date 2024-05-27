// Copyright Epic Games, Inc. All Rights Reserved.

#include "BaseCharacter.h"
#include "Components/StaticMeshComponent.h"
#include "BaseInventoryComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/SpringArmComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Net/UnrealNetwork.h"


//////////////////////////////////////////////////////////////////////////
// ATestProjectCharacter

ABaseCharacter::ABaseCharacter(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer.SetDefaultSubobjectClass<UCharacterMovementComponent>(CharacterMovementComponentName))
{
	// Set size for collision capsule
	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.0f);

	// Don't rotate when the controller rotates. Let that just affect the camera.
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	// Configure character movement
	GetCharacterMovement()->bOrientRotationToMovement = true; // Character moves in the direction of input...	
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 500.0f, 0.0f); // ...at this rotation rate

	// Note: For faster iteration times these variables, and many more, can be tweaked in the Character Blueprint
	// instead of recompiling to adjust them
	GetCharacterMovement()->JumpZVelocity = 700.f;
	GetCharacterMovement()->AirControl = 0.35f;
	GetCharacterMovement()->MaxWalkSpeed = 500.f;
	GetCharacterMovement()->MinAnalogWalkSpeed = 20.f;
	GetCharacterMovement()->BrakingDecelerationWalking = 2000.f;

	Head = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Head"));
	Torso = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Torso"));
	L_LowerLeg = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("L_LowerLeg"));
	L_UpperLeg = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("L_UpperLeg"));
	L_Foot = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("L_Foot"));
	L_Hand = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("L_Hand"));
	L_UpperArm = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("L_UpperArm"));
	L_LowerArm = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("L_LowerArm"));
	L_Clavicle = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("L_Clavicle"));
	R_LowerLeg = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("R_LowerLeg"));
	R_UpperLeg = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("R_UpperLeg"));
	R_Foot = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("R_Foot"));
	R_Hand = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("R_Hand"));
	R_UpperArm = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("R_UpperArm"));
	R_LowerArm = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("R_LowerArm"));
	R_Clavicle = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("R_Clavicle"));
	Pelvis = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Pelvis"));
	Belly = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Belly"));
	R_Toes = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("R_Toes"));
	L_Toes = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("L_Toes"));
	Neck = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Neck"));
	
	Head->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), FName("head"));
	Torso->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), FName("spine_03"));
	L_LowerLeg->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), FName("calf_l"));
	L_UpperLeg->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), FName("thigh_l"));
	L_Foot->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), FName("foot_l"));
	L_Hand->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), FName("hand_l"));
	L_UpperArm->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), FName("upperarm_l"));
	L_LowerArm->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), FName("lowerarm_l"));
	R_LowerLeg->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), FName("calf_r"));
	R_UpperLeg->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), FName("thigh_r"));
	R_Foot->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), FName("foot_r"));
	R_Hand->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), FName("hand_r"));
	R_UpperArm->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), FName("upperarm_r"));
	R_LowerArm->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), FName("lowerarm_r"));
	Pelvis->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), FName("pelvis"));
	Belly->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), FName("spine_01"));
	R_Toes->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), FName("ball_r"));
	L_Toes->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), FName("ball_l"));
	Neck->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), FName("neck_01"));
	L_Clavicle->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), FName("clavicle_l"));
	R_Clavicle->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), FName("clavicle_r"));

}



void ABaseCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ABaseCharacter, HeadMesh);
	DOREPLIFETIME(ABaseCharacter, TorsoMesh);
	DOREPLIFETIME(ABaseCharacter, LLowerArmMesh);
	DOREPLIFETIME(ABaseCharacter, RLowerArmMesh);
	DOREPLIFETIME(ABaseCharacter, LUpperArmMesh);
	DOREPLIFETIME(ABaseCharacter, RUpperArmMesh);
	DOREPLIFETIME(ABaseCharacter, LLowerLegMesh);
	DOREPLIFETIME(ABaseCharacter, RLowerLegMesh);
	DOREPLIFETIME(ABaseCharacter, LUpperLegMesh);
	DOREPLIFETIME(ABaseCharacter, RUpperLegMesh);
	DOREPLIFETIME(ABaseCharacter, LFootMesh);
	DOREPLIFETIME(ABaseCharacter, RFootMesh);
	DOREPLIFETIME(ABaseCharacter, LHandMesh);
	DOREPLIFETIME(ABaseCharacter, RHandMesh);
	DOREPLIFETIME(ABaseCharacter, BellyMesh);
	DOREPLIFETIME(ABaseCharacter, PelvisMesh);
	DOREPLIFETIME(ABaseCharacter, NeckMesh);
	DOREPLIFETIME(ABaseCharacter, LToesMesh);
	DOREPLIFETIME(ABaseCharacter, RToesMesh);
	DOREPLIFETIME(ABaseCharacter, LClavicleMesh);
	DOREPLIFETIME(ABaseCharacter, RClavicleMesh);
}


void ABaseCharacter::Server_SetHeadMesh_Implementation(class UStaticMesh* NewMesh)
{
	HeadMesh = NewMesh;
	OnRep_HeadMesh();
}

void ABaseCharacter::Server_SetTorsoMesh_Implementation(class UStaticMesh* NewMesh)
{
	TorsoMesh = NewMesh;
	OnRep_TorsoMesh();
}

void ABaseCharacter::Server_SetLLowerArmMesh_Implementation(class UStaticMesh* NewMesh)
{
	LLowerArmMesh = NewMesh;
	OnRep_LLowerArmMesh();
}

void ABaseCharacter::Server_SetRLowerArmMesh_Implementation(class UStaticMesh* NewMesh)
{
	RLowerArmMesh = NewMesh;
	OnRep_RLowerArmMesh();
}

void ABaseCharacter::Server_SetLUpperArmMesh_Implementation(class UStaticMesh* NewMesh)
{
	LUpperArmMesh = NewMesh;
	OnRep_LUpperArmMesh();
}

void ABaseCharacter::Server_SetRUpperArmMesh_Implementation(class UStaticMesh* NewMesh)
{
	RUpperArmMesh = NewMesh;
	OnRep_RUpperArmMesh();
}

void ABaseCharacter::Server_SetLHandMesh_Implementation(class UStaticMesh* NewMesh)
{
	LHandMesh = NewMesh;
	OnRep_LHandMesh();
}

void ABaseCharacter::Server_SetRHandMesh_Implementation(class UStaticMesh* NewMesh)
{
	RHandMesh = NewMesh;
	OnRep_RHandMesh();
}

void ABaseCharacter::Server_SetLLowerLegMesh_Implementation(class UStaticMesh* NewMesh)
{
	LLowerLegMesh = NewMesh;
	OnRep_LLowerLegMesh();
}

void ABaseCharacter::Server_SetRLowerLegMesh_Implementation(class UStaticMesh* NewMesh)
{
	RLowerLegMesh = NewMesh;
	OnRep_RLowerLegMesh();
}

void ABaseCharacter::Server_SetLUpperLegMesh_Implementation(class UStaticMesh* NewMesh)
{
	LUpperLegMesh = NewMesh;
	OnRep_LUpperLegMesh();
}

void ABaseCharacter::Server_SetRUpperLegMesh_Implementation(class UStaticMesh* NewMesh)
{
	RUpperLegMesh = NewMesh;
	OnRep_RUpperLegMesh();
}

void ABaseCharacter::Server_SetLFootMesh_Implementation(class UStaticMesh* NewMesh)
{
	LFootMesh = NewMesh;
	OnRep_LFootMesh();
}

void ABaseCharacter::Server_SetRFootMesh_Implementation(class UStaticMesh* NewMesh)
{
	RFootMesh = NewMesh;
	OnRep_RFootMesh();
}

void ABaseCharacter::Server_SetPelvisMesh_Implementation(class UStaticMesh* NewMesh)
{
	PelvisMesh = NewMesh;
	OnRep_PelvisMesh();
}

void ABaseCharacter::Server_SetBellyMesh_Implementation(class UStaticMesh* NewMesh)
{
	BellyMesh = NewMesh;
	OnRep_BellyMesh();
}

void ABaseCharacter::Server_SetNeckMesh_Implementation(class UStaticMesh* NewMesh)
{
	NeckMesh = NewMesh;
	OnRep_NeckMesh();
}

void ABaseCharacter::Server_SetLClavicleMesh_Implementation(class UStaticMesh* NewMesh)
{
	if (NewMesh != nullptr)
	{
		LClavicleMesh = NewMesh;
		OnRep_LClavicleMesh();	
	}

}

void ABaseCharacter::Server_SetRClavicleMesh_Implementation(class UStaticMesh* NewMesh)
{
	RClavicleMesh = NewMesh;		
	OnRep_RClavicleMesh();
}

void ABaseCharacter::Server_SetLToesMesh_Implementation(class UStaticMesh* NewMesh)
{
	LToesMesh = NewMesh;
	OnRep_LToesMesh();
}

void ABaseCharacter::Server_SetRToesMesh_Implementation(class UStaticMesh* NewMesh)
{
	RToesMesh = NewMesh;
	OnRep_RToesMesh();
}

void ABaseCharacter::Server_SetMainHandMesh_Implementation(class USkeletalMesh* NewMesh)
{
	MainHandMesh = NewMesh;
	OnRep_MainHandMesh();
}

void ABaseCharacter::OnRep_HeadMesh()
{
	Head->SetStaticMesh(HeadMesh);
	Head->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), sockets.Head);
}

void ABaseCharacter::OnRep_TorsoMesh()
{
	Torso->SetStaticMesh(TorsoMesh);
	Torso->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), sockets.Torso);
}

void ABaseCharacter::OnRep_LLowerArmMesh()
{
	L_LowerArm->SetStaticMesh(LLowerArmMesh);
	L_LowerArm->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), sockets.L_LowerArm);
}

void ABaseCharacter::OnRep_RLowerArmMesh()
{
	R_LowerArm->SetStaticMesh(RLowerArmMesh);
	R_LowerArm->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), sockets.R_LowerArm);
}

void ABaseCharacter::OnRep_LUpperArmMesh()
{
	L_UpperArm->SetStaticMesh(LUpperArmMesh);
	L_UpperArm->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), sockets.L_UpperArm);
}

void ABaseCharacter::OnRep_RUpperArmMesh()
{
	R_UpperArm->SetStaticMesh(RUpperArmMesh);
	R_UpperArm->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), sockets.R_UpperArm);
}

void ABaseCharacter::OnRep_LHandMesh()
{
	L_Hand->SetStaticMesh(LHandMesh);
	L_Hand->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), sockets.L_Hand);
}

void ABaseCharacter::OnRep_RHandMesh()
{
	R_Hand->SetStaticMesh(RHandMesh);
	R_Hand->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), sockets.R_Hand);
}

void ABaseCharacter::OnRep_LLowerLegMesh()
{
	L_LowerLeg->SetStaticMesh(LLowerLegMesh);
	L_LowerLeg->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), sockets.L_LowerLeg);
}

void ABaseCharacter::OnRep_RLowerLegMesh()
{
	R_LowerLeg->SetStaticMesh(RLowerLegMesh);
	R_LowerLeg->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), sockets.R_LowerLeg);
}

void ABaseCharacter::OnRep_LUpperLegMesh()
{
	L_UpperLeg->SetStaticMesh(LUpperLegMesh);
	L_UpperLeg->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), sockets.L_UpperLeg);
}

void ABaseCharacter::OnRep_RUpperLegMesh()
{
	R_UpperLeg->SetStaticMesh(RUpperLegMesh);
	R_UpperLeg->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), sockets.R_UpperLeg);
}

void ABaseCharacter::OnRep_LFootMesh()
{
	L_Foot->SetStaticMesh(LFootMesh);
	L_Foot->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), sockets.L_Foot);
}

void ABaseCharacter::OnRep_RFootMesh()
{
	R_Foot->SetStaticMesh(RFootMesh);
	R_Foot->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), sockets.R_Foot);
}

void ABaseCharacter::OnRep_PelvisMesh()
{
	Pelvis->SetStaticMesh(PelvisMesh);
	Pelvis->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), sockets.Pelvis);
}

void ABaseCharacter::OnRep_BellyMesh()
{
	Belly->SetStaticMesh(BellyMesh);
	Belly->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), sockets.Belly);
}

void ABaseCharacter::OnRep_NeckMesh()
{
	Neck->SetStaticMesh(NeckMesh);
	Neck->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), sockets.Neck);
}

void ABaseCharacter::OnRep_LClavicleMesh()
{
	L_Clavicle->SetStaticMesh(LClavicleMesh);
	L_Clavicle->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), sockets.L_Clavicle);
}

void ABaseCharacter::OnRep_RClavicleMesh()
{
	R_Clavicle->SetStaticMesh(RClavicleMesh);
	R_Clavicle->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), sockets.R_Clavicle);
}

void ABaseCharacter::OnRep_LToesMesh()
{
	L_Toes->SetStaticMesh(LToesMesh);
	L_Toes->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), sockets.L_Toes);
}

void ABaseCharacter::OnRep_RToesMesh()
{
	R_Toes->SetStaticMesh(RToesMesh);
	R_Toes->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), sockets.R_Toes);
}

void ABaseCharacter::OnRep_MainHandMesh()
{
	MainHand->SetSkeletalMesh(MainHandMesh, true);
	MainHand->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), sockets.MainHand);
}

void ABaseCharacter::EquipArmour()
{
	Head->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), FName("head"));
	Torso->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), FName("spine_03"));
	L_LowerLeg->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), FName("calf_l"));
	L_UpperLeg->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), FName("thigh_l"));
	L_Foot->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), FName("foot_l"));
	L_Hand->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), FName("hand_l"));
	L_UpperArm->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), FName("upperarm_l"));
	L_LowerArm->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), FName("lowerarm_l"));
	R_LowerLeg->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), FName("calf_r"));
	R_UpperLeg->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), FName("thigh_r"));
	R_Foot->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), FName("foot_r"));
	R_Hand->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), FName("hand_r"));
	R_UpperArm->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), FName("upperarm_r"));
	R_LowerArm->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), FName("lowerarm_r"));
	Pelvis->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), FName("pelvis"));
	Belly->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), FName("spine_01"));
	R_Toes->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), FName("ball_r"));
	L_Toes->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), FName("ball_l"));
	Neck->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), FName("neck_01"));
	L_Clavicle->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), FName("clavicle_l"));
	R_Clavicle->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), FName("clavicle_r"));
}






