// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "GlobalValues.h"
#include "DroidAnimInstance.generated.h"

/**
 *
 */
UCLASS()
class INVENTORYSYSTEM_API UDroidAnimInstance : public UAnimInstance
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "References")
	class UCharacterMovementComponent* characterMovementComponent;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "References")
	class ACharacter* character;


	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement Variable")
	FVector velocity;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement Variable")
	float groundSpeed;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement Variable")
	float forward;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement Variable")
	float right;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement Variable")
	bool bIsFalling;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement Variable")
	bool bShouldMove;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement Variable")
	bool bIsAiming;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement Variable")
	bool bIsArmed;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement Variable")
	bool bIsCrouching;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement Variable")
	bool bIsSprinting;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement Variable")
	bool bIsLockedOn;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement Variable")
	float moveThreshold = 0.1f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement Variable")
	E_EquipedWeaponClass equipedWeaponClass;


	void NativeInitializeAnimation() override;


	void NativeUpdateAnimation(float DeltaSeconds) override;
};
