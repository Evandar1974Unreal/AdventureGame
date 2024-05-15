// Copyright Epic Games, Inc. All Rights Reserved.

#include "DroidCharacter.h"
#include "Components/StaticMeshComponent.h"
#include "InventoryComponent.h"
#include "Camera/CameraComponent.h"
#include "InventorySystem/Public/GlobalValues.h"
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

ADroidCharacter::ADroidCharacter(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer.SetDefaultSubobjectClass<UCharacterMovementComponent>(CharacterMovementComponentName))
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
	R_LowerLeg = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("R_LowerLeg"));
	R_UpperLeg = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("R_UpperLeg"));
	R_Foot = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("R_Foot"));
	R_Hand = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("R_Hand"));
	R_UpperArm = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("R_UpperArm"));
	R_LowerArm = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("R_LowerArm"));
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

}



void ADroidCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ADroidCharacter, HeadMesh);
	DOREPLIFETIME(ADroidCharacter, TorsoMesh);
	DOREPLIFETIME(ADroidCharacter, LLowerArmMesh);
	DOREPLIFETIME(ADroidCharacter, RLowerArmMesh);
	DOREPLIFETIME(ADroidCharacter, LUpperArmMesh);
	DOREPLIFETIME(ADroidCharacter, RUpperArmMesh);
	DOREPLIFETIME(ADroidCharacter, LLowerLegMesh);
	DOREPLIFETIME(ADroidCharacter, RLowerLegMesh);
	DOREPLIFETIME(ADroidCharacter, LUpperLegMesh);
	DOREPLIFETIME(ADroidCharacter, RUpperLegMesh);
	DOREPLIFETIME(ADroidCharacter, LFootMesh);
	DOREPLIFETIME(ADroidCharacter, RFootMesh);
	DOREPLIFETIME(ADroidCharacter, LHandMesh);
	DOREPLIFETIME(ADroidCharacter, RHandMesh);
	DOREPLIFETIME(ADroidCharacter, BellyMesh);
	DOREPLIFETIME(ADroidCharacter, PelvisMesh);
	DOREPLIFETIME(ADroidCharacter, NeckMesh);
	DOREPLIFETIME(ADroidCharacter, LToesMesh);
	DOREPLIFETIME(ADroidCharacter, RToesMesh);
	DOREPLIFETIME(ADroidCharacter, LClavicleMesh);
	DOREPLIFETIME(ADroidCharacter, RClavicleMesh);
}


void ADroidCharacter::Server_SetHeadMesh_Implementation(class UStaticMesh* NewMesh)
{
	HeadMesh = NewMesh;
	OnRep_HeadMesh();
}

void ADroidCharacter::Server_SetTorsoMesh_Implementation(class UStaticMesh* NewMesh)
{

}

void ADroidCharacter::Server_SetLLowerArmMesh_Implementation(class UStaticMesh* NewMesh)
{

}

void ADroidCharacter::Server_SetRLowerArmMesh_Implementation(class UStaticMesh* NewMesh)
{

}

void ADroidCharacter::Server_SetLUpperArmMesh_Implementation(class UStaticMesh* NewMesh)
{

}

void ADroidCharacter::Server_SetRUpperArmMesh_Implementation(class UStaticMesh* NewMesh)
{

}

void ADroidCharacter::Server_SetLHandMesh_Implementation(class UStaticMesh* NewMesh)
{

}

void ADroidCharacter::Server_SetRHandMesh_Implementation(class UStaticMesh* NewMesh)
{

}

void ADroidCharacter::Server_SetLLowerLegMesh_Implementation(class UStaticMesh* NewMesh)
{

}

void ADroidCharacter::Server_SetRLowerLegMesh_Implementation(class UStaticMesh* NewMesh)
{

}

void ADroidCharacter::Server_SetLUpperLegMesh_Implementation(class UStaticMesh* NewMesh)
{

}

void ADroidCharacter::Server_SetRUpperLegMesh_Implementation(class UStaticMesh* NewMesh)
{

}

void ADroidCharacter::Server_SetLFootMesh_Implementation(class UStaticMesh* NewMesh)
{

}

void ADroidCharacter::Server_SetRFootMesh_Implementation(class UStaticMesh* NewMesh)
{

}

void ADroidCharacter::Server_SetPelvisMesh_Implementation(class UStaticMesh* NewMesh)
{

}

void ADroidCharacter::Server_SetBellyMesh_Implementation(class UStaticMesh* NewMesh)
{

}

void ADroidCharacter::Server_SetNeckMesh_Implementation(class UStaticMesh* NewMesh)
{

}

void ADroidCharacter::Server_SetLClavicleMesh_Implementation(class UStaticMesh* NewMesh)
{

}

void ADroidCharacter::Server_SetRClavicleMesh_Implementation(class UStaticMesh* NewMesh)
{

}

void ADroidCharacter::Server_SetLToesMesh_Implementation(class UStaticMesh* NewMesh)
{

}

void ADroidCharacter::Server_SetRToesMesh_Implementation(class UStaticMesh* NewMesh)
{

}

void ADroidCharacter::Server_SetMainHandMesh_Implementation(class USkeletalMesh* NewMesh)
{

}

void ADroidCharacter::OnRep_HeadMesh()
{
	Head->SetStaticMesh(HeadMesh);
	Head->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), sockets.Head);
}

void ADroidCharacter::OnRep_TorsoMesh()
{
	Torso->SetStaticMesh(TorsoMesh);
	Torso->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), sockets.Torso);
}

void ADroidCharacter::OnRep_LLowerArmMesh()
{
	L_LowerArm->SetStaticMesh(LLowerArmMesh);
	L_LowerArm->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), sockets.L_LowerArm);
}

void ADroidCharacter::OnRep_RLowerArmMesh()
{
	R_LowerArm->SetStaticMesh(RLowerArmMesh);
	R_LowerArm->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), sockets.R_LowerArm);
}

void ADroidCharacter::OnRep_LUpperArmMesh()
{
	L_UpperArm->SetStaticMesh(LUpperArmMesh);
	L_UpperArm->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), sockets.L_UpperArm);
}

void ADroidCharacter::OnRep_RUpperArmMesh()
{
	R_UpperArm->SetStaticMesh(RUpperArmMesh);
	R_UpperArm->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), sockets.R_UpperArm);
}

void ADroidCharacter::OnRep_LHandMesh()
{
	L_Hand->SetStaticMesh(LHandMesh);
	L_Hand->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), sockets.L_Hand);
}

void ADroidCharacter::OnRep_RHandMesh()
{
	R_Hand->SetStaticMesh(RHandMesh);
	R_Hand->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), sockets.R_Hand);
}

void ADroidCharacter::OnRep_LLowerLegMesh()
{
	L_LowerLeg->SetStaticMesh(LLowerLegMesh);
	L_LowerLeg->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), sockets.L_LowerLeg);
}

void ADroidCharacter::OnRep_RLowerLegMesh()
{
	R_LowerLeg->SetStaticMesh(RLowerLegMesh);
	R_LowerLeg->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), sockets.R_LowerLeg);
}

void ADroidCharacter::OnRep_LUpperLegMesh()
{
	L_UpperLeg->SetStaticMesh(LUpperLegMesh);
	L_UpperLeg->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), sockets.L_UpperLeg);
}

void ADroidCharacter::OnRep_RUpperLegMesh()
{
	R_UpperLeg->SetStaticMesh(RUpperLegMesh);
	R_UpperLeg->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), sockets.R_UpperLeg);
}

void ADroidCharacter::OnRep_LFootMesh()
{
	L_Foot->SetStaticMesh(LFootMesh);
	L_Foot->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), sockets.L_Foot);
}

void ADroidCharacter::OnRep_RFootMesh()
{
	R_Foot->SetStaticMesh(RFootMesh);
	R_Foot->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), sockets.R_Foot);
}

void ADroidCharacter::OnRep_PelvisMesh()
{
	Pelvis->SetStaticMesh(PelvisMesh);
	Pelvis->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), sockets.Pelvis);
}

void ADroidCharacter::OnRep_BellyMesh()
{
	Belly->SetStaticMesh(BellyMesh);
	Belly->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), sockets.Belly);
}

void ADroidCharacter::OnRep_NeckMesh()
{
	Neck->SetStaticMesh(NeckMesh);
	Neck->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), sockets.Neck);
}

void ADroidCharacter::OnRep_LClavicleMesh()
{
	L_Clavicle->SetStaticMesh(LClavicleMesh);
	L_Clavicle->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), sockets.L_Clavicle);
}

void ADroidCharacter::OnRep_RClavicleMesh()
{
	R_Clavicle->SetStaticMesh(RClavicleMesh);
	R_Clavicle->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), sockets.R_Clavicle);
}

void ADroidCharacter::OnRep_LToesMesh()
{
	L_Toes->SetStaticMesh(LToesMesh);
	L_Toes->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), sockets.L_Toes);
}

void ADroidCharacter::OnRep_RToesMesh()
{
	R_Toes->SetStaticMesh(RToesMesh);
	R_Toes->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), sockets.R_Toes);
}

void ADroidCharacter::OnRep_MainHandMesh()
{
	MainHand->SetSkeletalMesh(MainHandMesh, true);
	MainHand->AttachToComponent(GetMesh(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), sockets.MainHand);
}

void ADroidCharacter::EquipArmour()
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
}






