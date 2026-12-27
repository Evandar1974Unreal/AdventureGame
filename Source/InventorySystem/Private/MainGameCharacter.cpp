// Fill out your copyright notice in the Description page of Project Settings.


#include "MainGameCharacter.h"
#include "Camera/CameraComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Net/UnrealNetwork.h"
#include "DroidAnimInstance.h"
#include "GameFramework/SpringArmComponent.h"
#include "MainGamePlayerController.h"
#include "CharacterInventoryComponent.h"
#include "Components/InputComponent.h"
#include "InputCoreTypes.h"

AMainGameCharacter::AMainGameCharacter(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer.SetDefaultSubobjectClass<UCharacterMovementComponent>(CharacterMovementComponentName))
{
	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	CameraBoom->SetupAttachment(RootComponent);
	PlayerController = Cast<APlayerController>(GetController());
	Items = CreateDefaultSubobject<UItemEquipmentComponent>(TEXT("ItemEquipment"));
}

void AMainGameCharacter::BeginPlay()
{
	Super::BeginPlay();
	PlayerController = Cast<APlayerController>(GetController());	
	if (PlayerController) { PlayerController->EnableInput(PlayerController); }
	animInstance = Cast<UDroidAnimInstance>(GetMesh()->GetAnimInstance());
}

void AMainGameCharacter::OnMovementModeChanged(EMovementMode PrevMovementMode, uint8 PreviousCustomMode)
{
	Super::OnMovementModeChanged(PrevMovementMode, PreviousCustomMode);
}

void AMainGameCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AMainGameCharacter, forwardValue);
	DOREPLIFETIME(AMainGameCharacter, rightValue);
}

void AMainGameCharacter::StopJumping_Implementation()
{
	Super::StopJumping();
}

void AMainGameCharacter::Move_Implementation(const struct FInputActionValue& Value)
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
		forwardValue = MovementVector.Y;
		rightValue = MovementVector.X;
		AddMovementInput(ForwardDirection, MovementVector.Y);
		AddMovementInput(RightDirection, MovementVector.X);
	}
}

void AMainGameCharacter::Look_Implementation(const FInputActionValue& Value)
{

	// input is a Vector2D
	FVector2D LookAxisVector = Value.Get<FVector2D>();
	Look(Value);
}

void AMainGameCharacter::Jump_Implementation()
{
	Super::Jump();
}

void AMainGameCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	PlayerInputComponent->BindKey(EKeys::LeftMouseButton, IE_Pressed, this, &AMainGameCharacter::AttackItem);
	PlayerInputComponent->BindKey(EKeys::LeftMouseButton, IE_Released, this, &AMainGameCharacter::StopItemAttack);
	PlayerInputComponent->BindKey(EKeys::R, IE_Pressed, this, &AMainGameCharacter::ReloadItem);
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{


	}
}

void AMainGameCharacter::AttackItem()
{
	AMainGamePlayerController* PC = Cast<AMainGamePlayerController>(Controller);
	if (!PC || PC->bIsMouseOverUI || PC->Health <= 0 || !PC->CharacterInventoryComponent) { ItemFiring = false; return; }
	if (!Items->BindEquipmentInventory(PC->CharacterInventoryComponent)) { ItemFiring = false; return; }
	if (PC->CharacterInventoryComponent->Inventory[int32(E_EquipmentSlot::ES_Weapon)].Instance.Version)
	{ ItemFiring = Items->Attack(FollowCamera->GetComponentLocation(), FollowCamera->GetForwardVector(), PC); }
}

void AMainGameCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const EItemWeaponFamily Family = Items->Equipment[int32(E_EquipmentSlot::ES_Weapon)].Instance.Family;
	if (ItemFiring && Items->AttackWait == 0 && Items->ReloadWait == 0 && (Family == EItemWeaponFamily::Automatic || Family == EItemWeaponFamily::Spray)) { AttackItem(); }
}

void AMainGameCharacter::ReloadItem()
{
	AMainGamePlayerController* PC = Cast<AMainGamePlayerController>(Controller);
	if (!PC || PC->bIsMouseOverUI || PC->Health <= 0 || !PC->CharacterInventoryComponent) { return; }
	Items->BindEquipmentInventory(PC->CharacterInventoryComponent); Items->Reload();
}

float AMainGameCharacter::TakeDamage(float Damage, const FDamageEvent& Event, AController* EventInstigator, AActor* Causer)
{
	AMainGamePlayerController* PC = Cast<AMainGamePlayerController>(Controller);
	if (!PC || !PC->CharacterInventoryComponent) { return Super::TakeDamage(Damage, Event, EventInstigator, Causer); }
	Items->BindEquipmentInventory(PC->CharacterInventoryComponent);
	const bool Rolled = Items->Equipment.ContainsByPredicate([](const F_InventoryItem& Item) { return Item.Instance.Version != 0; });
	if (!Rolled) { return Super::TakeDamage(Damage, Event, EventInstigator, Causer); }
	if (!FMath::IsFinite(Damage) || Damage <= 0 || PC->Health <= 0) { return 0; }
	const float Applied = FMath::Min(PC->Health, Items->Mitigate(Damage)); PC->Health -= Applied;
	if (PC->Health == 0) { UE_LOG(LogTemp, Warning, TEXT("Droid disabled by itemised combat.")); }
	return Applied;
}

void AMainGameCharacter::Move(const FInputActionValue& Value)
{
	// input is a Vector2D
	FVector2D MovementVector = Value.Get<FVector2D>();
	InputAxisForward(MovementVector.Y);
	InputAxisRight(MovementVector.X);
}

void AMainGameCharacter::Look(const FInputActionValue& Value)
{

	FVector2D LookAxisVector = Value.Get<FVector2D>();
	TurnAtRate(LookAxisVector.X);
	LookUpAtRate(LookAxisVector.Y * -1.0f);
}

void AMainGameCharacter::InputAxisForward(float Value)
{
	UE_LOG(LogTemp, Warning, TEXT("Forward %f"), Value);
	if (animInstance != nullptr)
	{
		Value != 0.0f ? animInstance->bShouldMove = true : animInstance->bShouldMove = false;
	}
	UE_LOG(LogTemp, Warning, TEXT("Forward %f"), Value);
	forwardValue = Value;
	ServerMoveForward(Value);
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

void AMainGameCharacter::InputAxisRight(float Value)
{
	if (animInstance != nullptr)
	{
		Value != 0.0f ? animInstance->bShouldMove = true : animInstance->bShouldMove = false;
	}
	UE_LOG(LogTemp, Warning, TEXT("Right %f"), Value);
	rightValue = Value;
	ServerMoveRight(Value);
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
void AMainGameCharacter::TurnAtRate(float Rate)
{
	AddControllerYawInput(Rate * BaseTurnRate * GetWorld()->GetDeltaSeconds());
}

void AMainGameCharacter::LookUpAtRate(float Rate)
{
	AddControllerPitchInput(Rate * BaseTurnRate * GetWorld()->GetDeltaSeconds());
}

void AMainGameCharacter::ServerMoveForward_Implementation(float Value)
{
	forwardValue = Value;
}

void AMainGameCharacter::ServerMoveRight_Implementation(float Value)
{
	rightValue = Value;
}
