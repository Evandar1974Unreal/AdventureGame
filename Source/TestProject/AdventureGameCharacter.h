// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "DroidCharacter.h"
#include "InputActionValue.h"
#include "MovementInterface.h"
#include "AdventureGameCharacter.generated.h"

class UInputMappingContext;
class UInputAction;
struct FInputActionValue;
/**
 * 
 */
UCLASS()
class TESTPROJECT_API AAdventureGameCharacter : public ADroidCharacter, public IMovementInterface
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	UInputMappingContext* DefaultMappingContext;

	/** Move Input Action */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	UInputAction* MoveAction;

	/** Look Input Action */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	UInputAction* LookAction;

	/** Jump Input Action */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	class UInputAction* JumpAction;

	APlayerController* PlayerController;

public:
	AAdventureGameCharacter(const FObjectInitializer& ObjectInitializer);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DroidComponent")
	class UCameraComponent* FollowCamera = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DroidComponent")
	class USpringArmComponent* CameraBoom = nullptr;



	void BeginPlay() override;

	virtual void OnMovementModeChanged(EMovementMode PrevMovementMode, uint8 PreviousCustomMode = 0) override;


	void Jump_Implementation() override;


	void Look_Implementation(const FInputActionValue& Value) override;


	void Move_Implementation(const struct FInputActionValue& Value) override;


	void StopJumping_Implementation() override;

protected:
	void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	/** Called for movement input */
	void Move(const FInputActionValue& Value);

	/** Called for looking input */
	void Look(const FInputActionValue& Value);

	//input movement interface and value replication for animation
	void InputAxisForward(float Value);
	void InputAxisRight(float Value);

	//input look interface and value replication for animation
	void TurnAtRate(float Rate);
	void LookUpAtRate(float Rate);
};
