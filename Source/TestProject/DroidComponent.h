// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DroidComponent.generated.h"

UENUM(BlueprintType)
enum class EDroidComponentType : uint8
{
	CT_Head UMETA(DisplayName = "Head"),
	CT_Neck UMETA(DisplayName = "Neck"),
	CT_Torso UMETA(DisplayName = "Torso"),
	CT_LeftShoulder UMETA(DisplayName = "Left Shoulder"),
	CT_RightShoulder UMETA(DisplayName = "Right Shoulder"),
	CT_Pelvis UMETA(DisplayName = "Pelvis"),
	CT_Belly UMETA(DisplayName = "Belly"),
	CT_LeftUpperArm UMETA(DisplayName = "Left Upper Arm"),
	CT_RightUpperArm UMETA(DisplayName = "Right Upper Arm"),
	CT_LeftLowerArm UMETA(DisplayName = "Left Lower Arm"),
	CT_RightLowerArm UMETA(DisplayName = "Right Lower Arm"),
	CT_LeftHand UMETA(DisplayName = "Left Hand"),
	CT_RightHand UMETA(DisplayName = "Right Hand"),
	CT_LeftUpperLeg UMETA(DisplayName = "Left Upper Leg"),
	CT_RightUpperLeg UMETA(DisplayName = "Right Upper Leg"),
	CT_LeftLowerLeg UMETA(DisplayName = "Left Lower Leg"),
	CT_RightLowerLeg UMETA(DisplayName = "Right Lower Leg"),
	CT_LeftFoot UMETA(DisplayName = "Left Foot"),
	CT_RightFoot UMETA(DisplayName = "Right Foot"),
	CT_LeftToes UMETA(DisplayName = "Left Toes"),
	CT_RightToes UMETA(DisplayName = "Right Toes")
};


UCLASS(Blueprintable)
class TESTPROJECT_API ADroidComponent : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	ADroidComponent();

	
	

	
protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DroidComponent")
	FString ComponentName;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DroidComponent")
	FString ComponentDescription;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DroidComponent")
	EDroidComponentType ComponentType;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DroidComponent")
	int32 ComponentID;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DroidComponent")
	float ComponentWeight;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DroidComponent")
	float ComponentCost;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DroidComponent")
	float ComponentHealth;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DroidComponent")
	float ComponentPower;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DroidComponent")
	float ComponentAgility;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DroidComponent")
	float ComponentStrength;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DroidComponent")
	float ComponentIntelligence;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DroidComponent")
	float ComponentEndurance;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DroidComponent")
	float ComponentLuck;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DroidComponent")
	int32 ComponentLevel;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DroidComponent")
	int32 ModuleSlots;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DroidComponent")
	int32 ModuleSlotsUsed;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DroidComponent")
	int32 ModuleSlotsAvailable;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DroidComponent")
	int32 ModuleSlotsMax;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DroidComponent")
	int32 ModuleSlotsMin;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DroidComponent")
	int32 ModuleSlotsDefault;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DroidComponent")
	int32 ComponentLevelRequired;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DroidComponent")
	int32 ComponentLevelMax;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DroidComponent")
	int32 ComponentLevelMin;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DroidComponent")
	int32 ComponentLevelDefault;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DroidComponent")
	int32 ComponentLevelCurrent;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DroidComponent")
	class UStaticMeshComponent* DroidComponentMesh = nullptr;


};
