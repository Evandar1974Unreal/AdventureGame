// Fill out your copyright notice in the Description page of Project Settings.


#include "DroidAnimInstance.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "MainGameCharacter.h"

void UDroidAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();
	character = Cast<AMainGameCharacter>(GetOwningActor());
	if (character)
	{
		characterMovementComponent = character->GetCharacterMovement();
	}
}

void UDroidAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);
	if (character)
	{
		velocity = characterMovementComponent->Velocity;
		groundSpeed = velocity.Length();
		right = character->rightValue * groundSpeed;
		forward = character->forwardValue * groundSpeed;
		bShouldMove = (groundSpeed > moveThreshold) && (characterMovementComponent->GetCurrentAcceleration() != FVector(0.0f, 0.0f, 0.0f));
		bIsFalling = characterMovementComponent->IsFalling();
	}
}
