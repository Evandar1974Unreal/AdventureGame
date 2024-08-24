// Fill out your copyright notice in the Description page of Project Settings.


#include "DroidAnimInstance.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "MainGameCharacter.h"

void UDroidAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();
	character = Cast<ACharacter>(GetOwningActor());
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
		AMainGameCharacter* LocalChar = Cast<AMainGameCharacter>(character);
		right = LocalChar->rightValue * groundSpeed;
		forward = LocalChar->forwardValue * groundSpeed;
		UE_LOG(LogTemp, Warning, TEXT("Right %f"), right);
		UE_LOG(LogTemp, Warning, TEXT("Froward %f"), forward);
		bShouldMove = (groundSpeed > moveThreshold) && (characterMovementComponent->GetCurrentAcceleration() != FVector(0.0f, 0.0f, 0.0f));
		bIsFalling = characterMovementComponent->IsFalling();
	}
}
