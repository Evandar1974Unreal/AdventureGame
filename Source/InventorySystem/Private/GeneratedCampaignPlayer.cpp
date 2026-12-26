#include "GeneratedCampaign.h"
#include "BaseInventoryComponent.h"
#include "GeneratedLevel.h"
#include "LevelBuilder.h"
#include "Camera/CameraComponent.h"
#include "Components/InputComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"

AGeneratedCampaignPlayer::AGeneratedCampaignPlayer()
{
	PrimaryActorTick.bCanEverTick = true;
	GetCapsuleComponent()->InitCapsuleSize(34, 88);
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(GetCapsuleComponent());
	Camera->SetRelativeLocation(FVector(0, 0, 65));
	Camera->bUsePawnControlRotation = true;
	UPointLightComponent* Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Light"));
	Light->SetupAttachment(Camera);
	Light->SetIntensity(12000);
	Light->SetAttenuationRadius(2500);
	GetCharacterMovement()->MaxWalkSpeed = 400;
}

void AGeneratedCampaignPlayer::SetupPlayerInputComponent(UInputComponent* Component)
{
	Super::SetupPlayerInputComponent(Component);
	Component->BindKey(EKeys::W, IE_Pressed, this, &AGeneratedCampaignPlayer::ForwardDown);
	Component->BindKey(EKeys::W, IE_Released, this, &AGeneratedCampaignPlayer::ForwardUp);
	Component->BindKey(EKeys::S, IE_Pressed, this, &AGeneratedCampaignPlayer::BackDown);
	Component->BindKey(EKeys::S, IE_Released, this, &AGeneratedCampaignPlayer::BackUp);
	Component->BindKey(EKeys::D, IE_Pressed, this, &AGeneratedCampaignPlayer::RightDown);
	Component->BindKey(EKeys::D, IE_Released, this, &AGeneratedCampaignPlayer::RightUp);
	Component->BindKey(EKeys::A, IE_Pressed, this, &AGeneratedCampaignPlayer::LeftDown);
	Component->BindKey(EKeys::A, IE_Released, this, &AGeneratedCampaignPlayer::LeftUp);
	Component->BindAxisKey(EKeys::MouseX, this, &AGeneratedCampaignPlayer::Yaw);
	Component->BindAxisKey(EKeys::MouseY, this, &AGeneratedCampaignPlayer::Pitch);
	Component->BindKey(EKeys::E, IE_Pressed, this, &AGeneratedCampaignPlayer::Use);
	Component->BindKey(EKeys::LeftMouseButton, IE_Pressed, this, &AGeneratedCampaignPlayer::Fire);
	Component->BindKey(EKeys::F5, IE_Pressed, this, &AGeneratedCampaignPlayer::Save);
	Component->BindKey(EKeys::F9, IE_Pressed, this, &AGeneratedCampaignPlayer::Load);
}

void AGeneratedCampaignPlayer::ForwardDown() { Forward = 1; }
void AGeneratedCampaignPlayer::ForwardUp() { if (Forward > 0) { Forward = 0; } }
void AGeneratedCampaignPlayer::BackDown() { Forward = -1; }
void AGeneratedCampaignPlayer::BackUp() { if (Forward < 0) { Forward = 0; } }
void AGeneratedCampaignPlayer::RightDown() { Right = 1; }
void AGeneratedCampaignPlayer::RightUp() { if (Right > 0) { Right = 0; } }
void AGeneratedCampaignPlayer::LeftDown() { Right = -1; }
void AGeneratedCampaignPlayer::LeftUp() { if (Right < 0) { Right = 0; } }
void AGeneratedCampaignPlayer::Yaw(float Value) { AddControllerYawInput(Value); }
void AGeneratedCampaignPlayer::Pitch(float Value) { AddControllerPitchInput(-Value); }

void AGeneratedCampaignPlayer::ResetMovement()
{
	Forward = Right = 0;
	GetCharacterMovement()->StopMovementImmediately();
}

void AGeneratedCampaignPlayer::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!Controller || Health <= 0) { return; }
	const FRotator Rotation(0, Controller->GetControlRotation().Yaw, 0);
	AddMovementInput(Rotation.Vector(), Forward);
	AddMovementInput(FRotationMatrix(Rotation).GetUnitAxis(EAxis::Y), Right);
}

void AGeneratedCampaignPlayer::Use()
{
	AGeneratedCampaignController* PC = Cast<AGeneratedCampaignController>(Controller);
	if (!PC || Health <= 0) { return; }
	FHitResult Hit;
	FCollisionQueryParams Query(SCENE_QUERY_STAT(GeneratedUse), false, this);
	GetWorld()->LineTraceSingleByChannel(Hit, Camera->GetComponentLocation(),
		Camera->GetComponentLocation() + Camera->GetForwardVector() * 350, ECC_Visibility, Query);
	if (ABaseUsableActor* Actor = Cast<ABaseUsableActor>(Hit.GetActor()))
	{
		IUsableInterface::Execute_OnActorUsed(Actor, PC);
	}
	else { PC->Message(TEXT("Look at a control, pickup, or doorway terminal and press E.")); }
}

void AGeneratedCampaignPlayer::Fire()
{
	if (Health <= 0) { return; }
	FHitResult Hit;
	FCollisionQueryParams Query(SCENE_QUERY_STAT(GeneratedAttack), false, this);
	if (GetWorld()->LineTraceSingleByChannel(Hit, Camera->GetComponentLocation(),
		Camera->GetComponentLocation() + Camera->GetForwardVector() * 2000, ECC_Visibility, Query))
	{
		if (AGeneratedLevelEnemy* Enemy = Cast<AGeneratedLevelEnemy>(Hit.GetActor()))
		{
			UGameplayStatics::ApplyDamage(Enemy, 10, Controller, this, nullptr);
		}
	}
}

void AGeneratedCampaignPlayer::Save()
{
	if (AGeneratedCampaignGameMode* Mode = GetWorld()->GetAuthGameMode<AGeneratedCampaignGameMode>()) { Mode->SaveCampaign(); }
}

void AGeneratedCampaignPlayer::Load()
{
	if (AGeneratedCampaignGameMode* Mode = GetWorld()->GetAuthGameMode<AGeneratedCampaignGameMode>()) { Mode->LoadCampaign(); }
}

float AGeneratedCampaignPlayer::TakeDamage(float Damage, const FDamageEvent& Event, AController* EventInstigator, AActor* Causer)
{
	if (!FMath::IsFinite(Damage) || Damage <= 0 || Health <= 0) { return 0; }
	const float Applied = FMath::Min(Health, Damage);
	Health -= Applied;
	if (Health == 0)
	{
		if (AGeneratedCampaignController* PC = Cast<AGeneratedCampaignController>(Controller))
		{
			PC->Message(TEXT("Droid disabled. Press F9 to restore your checkpoint."), true);
		}
	}
	return Applied;
}

AGeneratedCampaignController::AGeneratedCampaignController()
{
	Inventory = CreateDefaultSubobject<UBaseInventoryComponent>(TEXT("Inventory"));
}

void AGeneratedCampaignController::BeginPlay()
{
	Super::BeginPlay();
	Inventory->InitInventory(64);
	SetInputMode(FInputModeGameOnly());
}

void AGeneratedCampaignController::Message(const FString& Text, bool bError)
{
	Status = Text;
	if (bError) { UE_LOG(LogTemp, Error, TEXT("Generated campaign: %s"), *Text); }
	else { UE_LOG(LogTemp, Display, TEXT("Generated campaign: %s"), *Text); }
}

bool AGeneratedCampaignController::AddLoot(const F_InventoryItem& Item)
{
	if (!Item.Icon || Item.ID.IsNone() || Item.Amount < 1)
	{
		Message(TEXT("Pickup has invalid inventory metadata."), true);
		return false;
	}
	int32 Index = INDEX_NONE;
	bool Found = false;
	Inventory->GetEmptyInventorySpace(Index, Found);
	if (!Found || !Inventory->Inventory.IsValidIndex(Index))
	{
		Message(TEXT("Inventory is full."));
		return false;
	}
	Inventory->SetInventoryItem(Index, Item);
	Message(FString::Printf(TEXT("Collected %s."), *Item.Name.ToString()));
	return true;
}

void AGeneratedCampaignHUD::DrawHUD()
{
	Super::DrawHUD();
	AGeneratedCampaignController* PC = Cast<AGeneratedCampaignController>(PlayerOwner);
	if (!PC || !Canvas) { return; }
	DrawText(TEXT("WASD move | Mouse look | E use | Click attack | F5 checkpoint | F9 restore"), FColor::White, 20, 20);
	DrawText(PC->Status, FColor::Yellow, 20, 50);
	const AGeneratedCampaignPlayer* Pawn = Cast<AGeneratedCampaignPlayer>(PC->GetPawn());
	const AGeneratedCampaignGameMode* Mode = GetWorld()->GetAuthGameMode<AGeneratedCampaignGameMode>();
	if (Mode && Mode->Builder && Mode->Builder->CurrentLevel)
	{
		const AGeneratedLevel* Level = Mode->Builder->CurrentLevel;
		DrawText(FString::Printf(TEXT("Mission %d Base %d | Health %.0f | Items %d | Card:%d Switch:%d Power:%d Objective:%d"),
			Level->Layout.Recipe.Mission, Level->Layout.Recipe.Base, Pawn ? Pawn->Health : 0,
			PC->Inventory->GetInventoryItemCount(), !!(Level->ProgressFlags & 1), !!(Level->ProgressFlags & 2),
			!!(Level->ProgressFlags & 4), !!(Level->ProgressFlags & 8)), FColor::Cyan, 20, 80);
	}
	DrawText(TEXT("+"), FColor::White, Canvas->SizeX * 0.5f, Canvas->SizeY * 0.5f);
}
