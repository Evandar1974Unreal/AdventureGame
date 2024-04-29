// Fill out your copyright notice in the Description page of Project Settings.


#include "AdventureGameCharacter.h"
#include "Camera/CameraComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"

AAdventureGameCharacter::AAdventureGameCharacter(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer.SetDefaultSubobjectClass<UCharacterMovementComponent>(CharacterMovementComponentName))
{
	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	CameraBoom->SetupAttachment(RootComponent);
	PlayerController = Cast<APlayerController>(GetController());
	
}

void AAdventureGameCharacter::BeginPlay()
{
	Super::BeginPlay();
	PlayerController = Cast<APlayerController>(GetController());
	
	PlayerController->EnableInput(PlayerController);
}

void AAdventureGameCharacter::OnMovementModeChanged(EMovementMode PrevMovementMode, uint8 PreviousCustomMode)
{
	Super::OnMovementModeChanged(PrevMovementMode, PreviousCustomMode);
}

void AAdventureGameCharacter::StopJumping_Implementation()
{
	Super::StopJumping();
}

void AAdventureGameCharacter::Move_Implementation(const struct FInputActionValue& Value)
{
	// input is a Vector2D
	FVector2D MovementVector = Value.Get<FVector2D>();

	if (Controller != nullptr)
	{
		// find out which way is forward
		const FRotator Rotation = Controller->GetControlRotation();
		const FRotator YawRotation(0, Rotation.Yaw, 0);

		// get forward vector
		const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);

		// get right vector 
		const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

		// add movement 
		AddMovementInput(ForwardDirection, MovementVector.Y);
		AddMovementInput(RightDirection, MovementVector.X);
	}
}

void AAdventureGameCharacter::Look_Implementation(const FInputActionValue& Value)
{
	UE_LOG(LogTemp, Warning, TEXT("Look"));
	// input is a Vector2D
	FVector2D LookAxisVector = Value.Get<FVector2D>();
	Look(Value);
	if (Controller != nullptr)
	{
		// add yaw and pitch input to controller
		AddControllerYawInput(LookAxisVector.X);
		AddControllerPitchInput(LookAxisVector.Y);
	}
}

void AAdventureGameCharacter::Jump_Implementation()
{
	Super::Jump();
}

void AAdventureGameCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{


	}
}

void AAdventureGameCharacter::Move(const FInputActionValue& Value)
{
	UE_LOG(LogTemp, Warning, TEXT("Move"));
	// input is a Vector2D
	FVector2D MovementVector = Value.Get<FVector2D>();
	InputAxisForward(MovementVector.Y);
	InputAxisRight(MovementVector.X);
}

void AAdventureGameCharacter::Look(const FInputActionValue& Value)
{
	UE_LOG(LogTemp, Warning, TEXT("Look"));
	FVector2D LookAxisVector = Value.Get<FVector2D>();
	TurnAtRate(LookAxisVector.X);
	LookUpAtRate(LookAxisVector.Y);
}

void AAdventureGameCharacter::InputAxisForward(float Value)
{

	FRotator rawRotation;
	FRotator rotation;
	FVector direction;
	switch (GetCharacterMovement()->MovementMode)
	{
	case EMovementMode::MOVE_Flying:
		rawRotation = Controller->GetControlRotation();
		rotation = FRotator{ rawRotation.Pitch,rawRotation.Yaw,0 };
		direction = FRotationMatrix{ rotation }.GetUnitAxis(EAxis::X);;
		AddMovementInput(direction, Value);
		break;
	case EMovementMode::MOVE_Walking:
		rawRotation = Controller->GetControlRotation();
		rotation = FRotator{ 0,rawRotation.Yaw,0 };
		direction = FRotationMatrix{ rotation }.GetUnitAxis(EAxis::X);
		AddMovementInput(direction, Value);
		break;
	default:
		break;
	}
}

void AAdventureGameCharacter::InputAxisRight(float Value)
{
	FRotator rawRightRotation;
	FRotator rightRotation;
	FVector rightDirection;
	switch (GetCharacterMovement()->MovementMode)
	{
	case EMovementMode::MOVE_Flying:
		rawRightRotation = Controller->GetControlRotation();
		rightRotation = FRotator{ rawRightRotation.Pitch,rawRightRotation.Yaw,0 };
		rightDirection = FRotationMatrix{ rightRotation }.GetUnitAxis(EAxis::Y);;
		AddMovementInput(rightDirection, Value);
		break;
	case EMovementMode::MOVE_Walking:
		rawRightRotation = Controller->GetControlRotation();
		rightRotation = FRotator{ 0,rawRightRotation.Yaw,0 };
		rightDirection = FRotationMatrix{ rightRotation }.GetUnitAxis(EAxis::Y);
		AddMovementInput(rightDirection, Value);
		break;
	default:
		break;
	}
}
void AAdventureGameCharacter::TurnAtRate(float Rate)
{
	AddControllerYawInput(Rate * BaseTurnRate * GetWorld()->GetDeltaSeconds());
}

void AAdventureGameCharacter::LookUpAtRate(float Rate)
{
	AddControllerPitchInput(Rate * BaseTurnRate * GetWorld()->GetDeltaSeconds());
}
