#include "GeneratedCampaign.h"
#include "BaseInventoryComponent.h"
#include "DroidInstructions.h"
#include "DroidChipWidget.h"
#include "DroidSessionWidget.h"
#include "DroidSessionRecovery.h"
#include "DroidGuestProfile.h"
#include "Engine/GameInstance.h"
#include "HAL/PlatformTime.h"
#include "HAL/FileManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "GeneratedLevel.h"
#include "LevelBuilder.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "AIController.h"
#include "Components/StaticMeshComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Components/InputComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "EngineUtils.h"

AGeneratedCampaignPlayer::AGeneratedCampaignPlayer()
{
	PrimaryActorTick.bCanEverTick = true;
	GetCapsuleComponent()->InitCapsuleSize(34, 88);
	AIControllerClass = AAIController::StaticClass();
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(GetCapsuleComponent());
	CameraBoom->SetRelativeLocation(FVector(0, 0, 60));
	CameraBoom->TargetArmLength = 220;
	CameraBoom->bUsePawnControlRotation = true;
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(CameraBoom);
	Camera->bUsePawnControlRotation = false;
	UStaticMeshComponent* Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DroidBody"));
	Body->SetupAttachment(GetCapsuleComponent());
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	Body->SetStaticMesh(Cube.Object);
	Body->SetRelativeScale3D(FVector(0.45, 0.45, 0.8));
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	auto Part = [&](FName Name, const FVector& Position, const FVector& Scale)
	{
		UStaticMeshComponent* Component = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Component->SetupAttachment(GetCapsuleComponent()); Component->SetStaticMesh(Cube.Object);
		Component->SetRelativeLocation(Position); Component->SetRelativeScale3D(Scale);
		Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	};
	Part(TEXT("DroidHead"), FVector(0, 0, 62), FVector(.36, .36, .36));
	Part(TEXT("DroidLeftArm"), FVector(0, -31, 0), FVector(.22, .16, .7));
	Part(TEXT("DroidRightArm"), FVector(0, 31, 0), FVector(.22, .16, .7));
	Part(TEXT("DroidLeftLeg"), FVector(0, -13, -62), FVector(.25, .2, .45));
	Part(TEXT("DroidRightLeg"), FVector(0, 13, -62), FVector(.25, .2, .45));
	UPointLightComponent* Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Light"));
	Light->SetupAttachment(Camera);
	Light->SetIntensity(12000);
	Light->SetAttenuationRadius(2500);
	GetCharacterMovement()->MaxWalkSpeed = 400;
	Items = CreateDefaultSubobject<UItemEquipmentComponent>(TEXT("Equipment"));
	Bag = CreateDefaultSubobject<UBaseInventoryComponent>(TEXT("DroidBag"));
}

void AGeneratedCampaignPlayer::BeginPlay()
{
	Super::BeginPlay();
	Bag->InitInventory(64);
	FString Error;
	F_InventoryItem Starter;
	if (UItemisationLibrary::RollItem(UItemCatalog::CreateDefault(this), TEXT("Weapon.Knuckle-Duster"), 0, 1, E_Quality::Q_Common, Starter, Error))
	{ Items->Equipment[int32(E_EquipmentSlot::ES_Weapon)] = Starter; }
	else { UE_LOG(LogTemp, Error, TEXT("Cannot initialize starter equipment: %s"), *Error); }
}

void AGeneratedCampaignPlayer::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AGeneratedCampaignPlayer, Health);
	DOREPLIFETIME(AGeneratedCampaignPlayer, DroidId);
	DOREPLIFETIME(AGeneratedCampaignPlayer, SquadSlot);
	DOREPLIFETIME(AGeneratedCampaignPlayer, HoldPosition);
	DOREPLIFETIME(AGeneratedCampaignPlayer, Rallying);
	DOREPLIFETIME(AGeneratedCampaignPlayer, InstructionStatus);
	DOREPLIFETIME_CONDITION(AGeneratedCampaignPlayer, OwnerInventory, COND_OwnerOnly);
}

void AGeneratedCampaignPlayer::OnRep_OwnerInventory()
{
	if (Bag && OwnerInventory.Num() == 64) { Bag->Inventory = OwnerInventory; }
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
	Component->BindKey(EKeys::LeftMouseButton, IE_Released, this, &AGeneratedCampaignPlayer::StopFire);
	Component->BindKey(EKeys::R, IE_Pressed, this, &AGeneratedCampaignPlayer::ReloadWeapon);
	Component->BindKey(EKeys::I, IE_Pressed, this, &AGeneratedCampaignPlayer::ToggleInventory);
	Component->BindKey(EKeys::Down, IE_Pressed, this, &AGeneratedCampaignPlayer::NextItem);
	Component->BindKey(EKeys::Up, IE_Pressed, this, &AGeneratedCampaignPlayer::PreviousItem);
	Component->BindKey(EKeys::Enter, IE_Pressed, this, &AGeneratedCampaignPlayer::EquipSelected);
	Component->BindKey(EKeys::C, IE_Pressed, this, &AGeneratedCampaignPlayer::ConsumeSelected);
	Component->BindKey(EKeys::X, IE_Pressed, this, &AGeneratedCampaignPlayer::DropSelected);
	Component->BindKey(EKeys::V, IE_Pressed, this, &AGeneratedCampaignPlayer::Scan);
	Component->BindKey(EKeys::F5, IE_Pressed, this, &AGeneratedCampaignPlayer::Save);
	Component->BindKey(EKeys::F9, IE_Pressed, this, &AGeneratedCampaignPlayer::Load);
	Component->BindKey(EKeys::F1, IE_Pressed, this, &AGeneratedCampaignPlayer::SwitchOne);
	Component->BindKey(EKeys::F2, IE_Pressed, this, &AGeneratedCampaignPlayer::SwitchTwo);
	Component->BindKey(EKeys::F3, IE_Pressed, this, &AGeneratedCampaignPlayer::SwitchThree);
	Component->BindKey(EKeys::F4, IE_Pressed, this, &AGeneratedCampaignPlayer::SwitchFour);
	Component->BindKey(EKeys::H, IE_Pressed, this, &AGeneratedCampaignPlayer::ToggleSquadHold);
	Component->BindKey(EKeys::G, IE_Pressed, this, &AGeneratedCampaignPlayer::RallySquad);
	Component->BindKey(EKeys::P, IE_Pressed, this, &AGeneratedCampaignPlayer::ProgramChip);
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
	Firing = false; AIPathGoal.Reset();
	if (AAIController* AI = Cast<AAIController>(Controller)) { AI->StopMovement(); }
	GetCharacterMovement()->StopMovementImmediately();
}

void AGeneratedCampaignPlayer::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (HasAuthority() && GetNetMode() != NM_Standalone && Bag && (InventoryReplicationWait -= DeltaSeconds) <= 0)
	{ OwnerInventory = Bag->Inventory; InventoryReplicationWait = .1f; }
	if (!Controller || Health <= 0) { return; }
	if (Controller->IsA<AAIController>())
	{
		AIDecision -= DeltaSeconds;
		if (AIDecision <= 0) { AIDecision = .2f; EvaluateInstructions(); }
		return;
	}
	if (const AGeneratedCampaignController* PC = Cast<AGeneratedCampaignController>(Controller); PC && PC->IsProgramming()) { return; }
	const FRotator Rotation(0, Controller->GetControlRotation().Yaw, 0);
	AddMovementInput(Rotation.Vector(), Forward);
	AddMovementInput(FRotationMatrix(Rotation).GetUnitAxis(EAxis::Y), Right);
	const EItemWeaponFamily Family = Items->Equipment[int32(E_EquipmentSlot::ES_Weapon)].Instance.Family;
	if (HasAuthority() && Firing && !ShowInventory && Items->AttackWait == 0 && Items->ReloadWait == 0 && (Family == EItemWeaponFamily::Automatic || Family == EItemWeaponFamily::Spray)) { Fire(); }
}

void AGeneratedCampaignPlayer::Use()
{
	AGeneratedCampaignController* PC = Cast<AGeneratedCampaignController>(Controller);
	if (!PC || Health <= 0 || PC->IsProgramming()) { return; }
	if (!HasAuthority()) { PC->ServerDroidAction(PC->LocalWorldEpoch(), DroidId, EDroidRemoteAction::Use, INDEX_NONE, NAME_None, FGuid()); return; }
	FHitResult Hit;
	FCollisionQueryParams Query(SCENE_QUERY_STAT(GeneratedUse), false, this);
	GetWorld()->LineTraceSingleByChannel(Hit, Camera->GetComponentLocation(),
		Camera->GetComponentLocation() + Camera->GetForwardVector() * 600, ECC_Visibility, Query);
	if (ABaseUsableActor* Actor = Cast<ABaseUsableActor>(Hit.GetActor()); Actor && FVector::DistSquared(Hit.ImpactPoint, GetActorLocation()) <= FMath::Square(350.0))
	{
		FHitResult Reach;
		const FVector Origin = GetActorLocation() + FVector(0, 0, 45);
		if (GetWorld()->LineTraceSingleByChannel(Reach, Origin, Hit.ImpactPoint + (Hit.ImpactPoint - Origin).GetSafeNormal() * 5, ECC_Visibility, Query) && Reach.GetActor() == Actor)
		{ IUsableInterface::Execute_OnActorUsed(Actor, PC); }
		else { PC->Message(TEXT("The control is obstructed.")); }
	}
	else { PC->Message(TEXT("Look at a control, pickup, or doorway terminal and press E.")); }
}

void AGeneratedCampaignPlayer::Fire()
{
	AGeneratedCampaignController* PC = Cast<AGeneratedCampaignController>(Controller);
	if (Health <= 0 || ShowInventory || (PC && PC->IsProgramming())) { return; }
	Firing = true;
	if (!HasAuthority()) { if (PC) { PC->ServerDroidAction(PC->LocalWorldEpoch(), DroidId, EDroidRemoteAction::Fire, INDEX_NONE, NAME_None, FGuid()); } return; }
	FHitResult AimHit;
	FCollisionQueryParams Query(SCENE_QUERY_STAT(GeneratedAim), false, this);
	const FVector ViewEnd = Camera->GetComponentLocation() + Camera->GetForwardVector() * 10000;
	GetWorld()->LineTraceSingleByChannel(AimHit, Camera->GetComponentLocation(), ViewEnd, ECC_Visibility, Query);
	const FVector Origin = GetActorLocation() + FVector(0, 0, 45);
	const FVector Target = AimHit.bBlockingHit ? AimHit.ImpactPoint : ViewEnd;
	if (!Items->Attack(Origin, Target - Origin, Controller))
	{
		Firing = false;
		if (PC) { PC->Message(Items->LastError); }
	}
}

void AGeneratedCampaignPlayer::StopFire()
{
	Firing = false;
	if (!HasAuthority())
	{ if (AGeneratedCampaignController* PC = Cast<AGeneratedCampaignController>(Controller)) { PC->ServerDroidAction(PC->LocalWorldEpoch(), DroidId, EDroidRemoteAction::StopFire, INDEX_NONE, NAME_None, FGuid()); } }
}

void AGeneratedCampaignPlayer::ReloadWeapon()
{
	if (Health <= 0) { return; }
	if (AGeneratedCampaignController* PC = Cast<AGeneratedCampaignController>(Controller))
	{
		if (!HasAuthority()) { PC->ServerDroidAction(PC->LocalWorldEpoch(), DroidId, EDroidRemoteAction::Reload, INDEX_NONE, NAME_None, FGuid()); return; }
		PC->Message(Items->Reload() ? TEXT("Reloading...") : Items->LastError);
	}
}

void AGeneratedCampaignPlayer::ToggleInventory() { ShowInventory = !ShowInventory; StopFire(); }
void AGeneratedCampaignPlayer::NextItem() { if (ShowInventory) { SelectedItem = (SelectedItem + 1) % (64 + Items->Equipment.Num()); } }
void AGeneratedCampaignPlayer::PreviousItem() { if (ShowInventory) { SelectedItem = (SelectedItem + 63 + Items->Equipment.Num()) % (64 + Items->Equipment.Num()); } }

void AGeneratedCampaignPlayer::RequestSelectedAction(EDroidRemoteAction Action)
{
	AGeneratedCampaignController* PC = Cast<AGeneratedCampaignController>(Controller);
	if (!PC || !ShowInventory || Health <= 0) { return; }
	const F_InventoryItem* Item = SelectedItem >= 0 && SelectedItem < 64 && Bag->Inventory.IsValidIndex(SelectedItem) ? &Bag->Inventory[SelectedItem] :
		SelectedItem >= 64 && Items->Equipment.IsValidIndex(SelectedItem - 64) ? &Items->Equipment[SelectedItem - 64] : nullptr;
	if (Item && !Item->ID.IsNone()) { PC->ServerDroidAction(PC->LocalWorldEpoch(), DroidId, Action, SelectedItem, Item->ID, Item->Instance.Identity); }
}

void AGeneratedCampaignPlayer::EquipSelected()
{
	AGeneratedCampaignController* PC = Cast<AGeneratedCampaignController>(Controller);
	if (!PC || !ShowInventory || Health <= 0) { return; }
	if (!HasAuthority()) { RequestSelectedAction(EDroidRemoteAction::Equip); return; }
	const bool Success = SelectedItem < 64 ? Items->EquipFromBag(PC->Inventory, SelectedItem) : Items->UnequipToBag(PC->Inventory, SelectedItem - 64);
	PC->Message(Success ? TEXT("Equipment updated.") : Items->LastError);
}

void AGeneratedCampaignPlayer::ConsumeSelected()
{
	AGeneratedCampaignController* PC = Cast<AGeneratedCampaignController>(Controller);
	if (!PC || !ShowInventory || Health <= 0 || !PC->Inventory->Inventory.IsValidIndex(SelectedItem)) { return; }
	if (!HasAuthority()) { RequestSelectedAction(EDroidRemoteAction::Consume); return; }
	const F_InventoryItem& Item = PC->Inventory->Inventory[SelectedItem];
	if (Item.Instance.Version || !Item.ID.ToString().StartsWith(TEXT("GeneratedSupplies"))) { PC->Message(TEXT("Select a supply pack.")); return; }
	Items->Supply(); Health = FMath::Min(100.f, Health + 25); PC->Inventory->ClearInventoryItem(SelectedItem);
	PC->Message(TEXT("Supplies restored energy, reserve ammunition and 25 health."));
}

void AGeneratedCampaignPlayer::DropSelected()
{
	AGeneratedCampaignController* PC = Cast<AGeneratedCampaignController>(Controller);
	if (!PC || !ShowInventory || Health <= 0 || !PC->Inventory->Inventory.IsValidIndex(SelectedItem)) { return; }
	if (!HasAuthority()) { RequestSelectedAction(EDroidRemoteAction::Drop); return; }
	AGeneratedCampaignGameMode* Mode = GetWorld()->GetAuthGameMode<AGeneratedCampaignGameMode>();
	if (!Mode || !Mode->Builder || !Mode->Builder->CurrentLevel) { return; }
	const F_InventoryItem Item = PC->Inventory->Inventory[SelectedItem];
	if (!Item.Icon || !Item.bIsDropable) { PC->Message(TEXT("Selected item cannot be dropped.")); return; }
	AGeneratedLevel* Level = Mode->Builder->CurrentLevel;
	int32 Id = 9000;
	for (AActor* Actor : Level->GameplayActors) { if (const AGeneratedLevelLoot* Loot = Cast<AGeneratedLevelLoot>(Actor)) { Id = FMath::Max(Id, Loot->StableId + 1); } }
	if (Id >= 10000) { PC->Message(TEXT("This base has reached its dropped-item limit.")); return; }
	FVector Location = GetActorLocation() + GetActorForwardVector() * 130;
	FHitResult Hit; FCollisionQueryParams Query(SCENE_QUERY_STAT(ItemDrop), false, this);
	if (GetWorld()->SweepSingleByChannel(Hit, GetActorLocation(), Location, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(35), Query))
	{ PC->Message(TEXT("Move away from obstacles before dropping.")); return; }
	FActorSpawnParameters Parameters; Parameters.Owner = Level;
	AGeneratedLevelLoot* Loot = GetWorld()->SpawnActor<AGeneratedLevelLoot>(Location, FRotator::ZeroRotator, Parameters);
	if (!Loot) { PC->Message(TEXT("Cannot spawn dropped item."), true); return; }
	Loot->StableId = Id; Loot->InventoryItem = Item; Loot->ID = Item.ID; Loot->ActorName = Item.Name; Loot->WorldMesh = Item.WorldMesh; Loot->StaticMesh->SetStaticMesh(Item.WorldMesh);
	Level->GameplayActors.Add(Loot); PC->Inventory->ClearInventoryItem(SelectedItem); PC->Message(TEXT("Item dropped with its exact rolls and ammunition."));
}

void AGeneratedCampaignPlayer::Scan()
{
	AGeneratedCampaignController* PC = Cast<AGeneratedCampaignController>(Controller);
	if (!PC || Health <= 0) { return; }
	float Nearest = Items->Stats().SensorRange;
	FString Name;
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		if (It->IsHidden() || (!It->IsA<AGeneratedLevelLoot>() && !It->IsA<AGeneratedLevelEnemy>())) { continue; }
		const float Distance = FVector::Dist(GetActorLocation(), It->GetActorLocation());
		if (Distance < Nearest) { Nearest = Distance; Name = It->IsA<AGeneratedLevelLoot>() ? TEXT("Pickup") : TEXT("Enemy"); }
	}
	PC->Message(Name.IsEmpty() ? TEXT("Sensor: no nearby targets.") : FString::Printf(TEXT("Sensor: %s %.0f units away (range %.0f)."), *Name, Nearest, Items->Stats().SensorRange));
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
	if (!HasAuthority() || !FMath::IsFinite(Damage) || Damage <= 0 || Health <= 0) { return 0; }
	if ((EventInstigator && Cast<AGeneratedCampaignPlayer>(EventInstigator->GetPawn())) || Cast<AGeneratedCampaignPlayer>(Causer) ||
		(Causer && Cast<AGeneratedCampaignPlayer>(Causer->GetInstigator()))) { return 0; }
	const float Applied = FMath::Min(Health, Items->Mitigate(Damage));
	Health -= Applied;
	if (Health == 0)
	{
		if (AGeneratedCampaignGameMode* Mode = GetWorld()->GetAuthGameMode<AGeneratedCampaignGameMode>()) { Mode->CancelDroidLift(this); }
		ResetMovement(); GetCharacterMovement()->DisableMovement();
		if (AAIController* AI = Cast<AAIController>(Controller)) { AI->StopMovement(); }
		if (AGeneratedCampaignController* PC = Cast<AGeneratedCampaignController>(Controller))
		{
			bool Switched = false;
			if (AGeneratedCampaignGameMode* Mode = GetWorld()->GetAuthGameMode<AGeneratedCampaignGameMode>())
			{
				for (int32 Slot = 0; Slot < Mode->Squad.Num(); ++Slot)
				{
					if (Mode->Squad[Slot] && Mode->Squad[Slot]->Health > 0 && Mode->SwitchDroid(PC, Slot)) { Switched = true; break; }
				}
			}
			if (!Switched) { PC->Message(TEXT("Squad disabled. Press F9 to restore your checkpoint."), true); }
		}
	}
	return Applied;
}

AGeneratedCampaignController::AGeneratedCampaignController()
{
	PrimaryActorTick.bCanEverTick = true;
	Inventory = CreateDefaultSubobject<UBaseInventoryComponent>(TEXT("Inventory"));
}

void AGeneratedCampaignController::SquadSmoke()
{
	if (!IsLocalController() || GetNetMode() != NM_Standalone)
	{ UE_LOG(LogTemp, Error, TEXT("SquadSmoke FAIL: requires a local standalone controller.")); return; }
	if (SmokePhase != 0)
	{ UE_LOG(LogTemp, Warning, TEXT("SquadSmoke already running.")); return; }
	SmokeScreenshotDir.Empty();
	if (FParse::Value(FCommandLine::Get(), TEXT("SquadScreenshotDir="), SmokeScreenshotDir))
	{
		if (SmokeScreenshotDir.IsEmpty() || FPaths::IsRelative(SmokeScreenshotDir) || !IFileManager::Get().DirectoryExists(*SmokeScreenshotDir) ||
			IFileManager::Get().FileExists(*FPaths::Combine(SmokeScreenshotDir, TEXT("SquadBody.png"))) ||
			IFileManager::Get().FileExists(*FPaths::Combine(SmokeScreenshotDir, TEXT("SquadEditor.png"))))
		{ UE_LOG(LogTemp, Error, TEXT("SquadSmoke FAIL: screenshot directory must exist, be absolute and contain neither output file.")); SmokeScreenshotDir.Empty(); return; }
	}
	SmokePhase = 1; SmokeFrames = 0; SmokeStartedAt = FPlatformTime::Seconds();
	UE_LOG(LogTemp, Display, TEXT("SquadSmoke START: waiting for squad readiness."));
}

void AGeneratedCampaignController::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (IsLocalController() && LeaveRequestPending && FPlatformTime::Seconds() - LeaveRequestedAt > 15.0)
	{
		LeaveRequestPending = false; LeaveRequestId.Invalidate();
		Message(TEXT("Host did not confirm the leave checkpoint. Retry departure; profile locks are unchanged."));
	}
	if (IsLocalController() && GetWorld() && GetWorld()->GetGameInstance())
	{
		UDroidSessionRecovery* Recovery = GetWorld()->GetGameInstance()->GetSubsystem<UDroidSessionRecovery>();
		FString Failure;
		if (Recovery && Recovery->TakeFailure(GetWorld(), Failure))
		{
			if (!SessionPanel) { ToggleSessionPanel(); }
			Message(Failure);
#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
			if (FParse::Param(FCommandLine::Get(), TEXT("SquadUIExitSmoke")))
			{
				const bool IsHostReturn = Failure.Contains(TEXT("Hosted session ended"));
				bool Valid = GetNetMode() == NM_Standalone && SessionPanel && SessionPanel->IsInViewport();
				if (!IsHostReturn)
				{
					UGeneratedDroidProfile* ProfileData = nullptr; FString ProfileError;
					Valid &= FDroidGuestProfileStore::Load(Recovery->SmokeExportProfile, ProfileData, ProfileError) && ProfileData &&
						(ProfileData->PendingTransfer.IsValid() == FParse::Param(FCommandLine::Get(), TEXT("SquadUIExitLockedSmoke")));
				}
				ListenSmokePhase = -1; ListenSmokeNetMode = int32(GetNetMode());
				UE_LOG(LogTemp, Display, TEXT("ListenExit %s: %s source campaign restored and profile lock verified."), Valid ? TEXT("PASS") : TEXT("FAIL"), IsHostReturn ? TEXT("host") : TEXT("guest"));
			}
			if (FParse::Param(FCommandLine::Get(), TEXT("SquadUIFailureSmoke")))
			{
				ListenSmokePhase = -1; ListenSmokeNetMode = int32(GetNetMode());
				UE_LOG(LogTemp, Display, TEXT("ListenUI recovery %s: failure visible in source campaign panel."), SessionPanel && SessionPanel->IsInViewport() ? TEXT("PASS") : TEXT("FAIL"));
			}
#endif
		}
	}
#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
	TickListenSmoke();
#endif
	if (SmokePhase == 0) { return; }
	auto Fail = [this](const FString& Reason)
	{
		UE_LOG(LogTemp, Error, TEXT("SquadSmoke FAIL: %s"), *Reason);
		SmokePhase = 0;
	};
	if (FPlatformTime::Seconds() - SmokeStartedAt > 120.0)
	{ Fail(TEXT("Timed out waiting for readiness or rendered frames.")); return; }
	AGeneratedCampaignGameMode* Mode = GetWorld()->GetAuthGameMode<AGeneratedCampaignGameMode>();
	if (!Mode || Mode->IsLoading() || Mode->Squad.Num() != 4 || !GetPawn()) { return; }
	if (SmokePhase <= 4)
	{
		if (++SmokeFrames < (SmokePhase == 1 ? 60 : 15)) { return; }
		SmokeFrames = 0;
		const int32 Slot = SmokePhase - 1;
		AGeneratedCampaignPlayer* Droid = Mode->Squad[Slot];
		if (!IsValid(Droid) || Droid->IsHidden() || Droid->Health <= 0 || !Droid->Camera || !Droid->CameraBoom)
		{ Fail(FString::Printf(TEXT("Droid %d is unavailable or hidden."), Slot + 1)); return; }
		const FName PartNames[] = {TEXT("DroidBody"), TEXT("DroidHead"), TEXT("DroidLeftArm"), TEXT("DroidRightArm"), TEXT("DroidLeftLeg"), TEXT("DroidRightLeg")};
		TInlineComponentArray<UStaticMeshComponent*> Components(Droid);
		for (const FName PartName : PartNames)
		{
			UStaticMeshComponent* const* Part = Components.FindByPredicate([PartName](const UStaticMeshComponent* Component) { return Component && Component->GetFName() == PartName; });
			if (!Part || !(*Part)->IsRegistered() || !(*Part)->IsVisible() || (*Part)->bHiddenInGame || !(*Part)->GetStaticMesh())
			{ Fail(FString::Printf(TEXT("Droid %d missing visible native part %s."), Slot + 1, *PartName.ToString())); return; }
		}
		if (!Mode->SwitchDroid(this, Slot) || GetPawn() != Droid || Inventory != Droid->Bag)
		{ Fail(FString::Printf(TEXT("Cannot switch to droid %d and its bag."), Slot + 1)); return; }
		UE_LOG(LogTemp, Display, TEXT("SquadSmoke SWITCH slot=%d visible_parts=6"), Slot + 1);
		++SmokePhase;
		return;
	}
	if (SmokePhase == 5)
	{
		if (++SmokeFrames < 60) { return; }
		AGeneratedCampaignPlayer* Droid = Cast<AGeneratedCampaignPlayer>(GetPawn());
		if (!Droid || !Droid->Camera->IsActive() || GetViewTarget() != Droid)
		{ Fail(TEXT("Third-person droid camera is not the active view target.")); return; }
		SmokeFrames = 0; SmokePhase = 6; SmokeBodyAt = FPlatformTime::Seconds();
		if (!SmokeScreenshotDir.IsEmpty())
		{
			const FString Path = FPaths::Combine(SmokeScreenshotDir, TEXT("SquadBody.png"));
			if (IFileManager::Get().FileExists(*Path)) { Fail(TEXT("Body screenshot already exists; refusing to overwrite.")); return; }
			FScreenshotRequest::RequestScreenshot(Path, true, false);
			UE_LOG(LogTemp, Display, TEXT("SquadSmoke BODY_SCREENSHOT_REQUESTED %s"), *Path);
		}
		UE_LOG(LogTemp, Display, TEXT("SquadSmoke BODY_READY slot=4: capture rendered view now; structural checks are not pixel verification."));
		return;
	}
	if (SmokePhase == 6)
	{
		if (++SmokeFrames < 300 || FPlatformTime::Seconds() - SmokeBodyAt < 8.0) { return; }
		AGeneratedCampaignPlayer* Droid = Cast<AGeneratedCampaignPlayer>(GetPawn());
		if (!Droid) { Fail(TEXT("Droid lost before editor open.")); return; }
		Droid->ResetMovement();
		if (IsProgramming()) { CloseProgramEditor(); }
		ToggleProgramEditor();
		if (!ProgramEditor || !ProgramEditor->IsInViewport()) { Fail(TEXT("Native chip editor did not open in viewport.")); return; }
		SmokeFrames = 0; SmokePhase = 7; return;
	}
	if (++SmokeFrames >= 30)
	{
		if (!ProgramEditor || !ProgramEditor->IsInViewport()) { Fail(TEXT("Native chip editor closed before capture.")); return; }
		if (!SmokeScreenshotDir.IsEmpty())
		{
			const FString Path = FPaths::Combine(SmokeScreenshotDir, TEXT("SquadEditor.png"));
			if (IFileManager::Get().FileExists(*Path)) { Fail(TEXT("Editor screenshot already exists; refusing to overwrite.")); return; }
			FScreenshotRequest::RequestScreenshot(Path, true, false);
			UE_LOG(LogTemp, Display, TEXT("SquadSmoke EDITOR_SCREENSHOT_REQUESTED %s"), *Path);
		}
		SmokePhase = 0;
		UE_LOG(LogTemp, Display, TEXT("SquadSmoke EDITOR_READY: capture rendered editor now; use external automation to quit."));
	}
}

void AGeneratedCampaignController::BeginPlay()
{
	Super::BeginPlay();
	if (!GetPawn()) { Inventory->InitInventory(64); }
	SetInputMode(FInputModeGameOnly());
}

void AGeneratedCampaignController::SetupInputComponent()
{
	Super::SetupInputComponent();
	InputComponent->BindKey(EKeys::F10, IE_Pressed, this, &AGeneratedCampaignController::ToggleSessionPanel);
}

void AGeneratedCampaignController::ToggleSessionPanel()
{
	if (!IsLocalController()) { return; }
	if (SessionPanel) { CloseSessionPanel(); return; }
	CloseProgramEditor();
	if (AGeneratedCampaignPlayer* Droid = Cast<AGeneratedCampaignPlayer>(GetPawn())) { Droid->StopFire(); Droid->ResetMovement(); }
	SessionPanel = CreateWidget<UDroidSessionWidget>(this, UDroidSessionWidget::StaticClass());
	if (!SessionPanel) { Message(TEXT("Cannot create session panel."), true); return; }
	SessionPanel->AddToViewport(); SessionPanel->RefreshState();
	FInputModeUIOnly Mode; Mode.SetWidgetToFocus(SessionPanel->TakeWidget()); SetInputMode(Mode); bShowMouseCursor = true;
}

void AGeneratedCampaignController::CloseSessionPanel()
{
	if (!SessionPanel) { return; }
	SessionPanel->RemoveFromParent(); SessionPanel = nullptr;
	bShowMouseCursor = false; SetInputMode(FInputModeGameOnly());
}

void AGeneratedCampaignController::OnRep_Pawn()
{
	CloseProgramEditor();
	Super::OnRep_Pawn();
	if (AGeneratedCampaignPlayer* Droid = Cast<AGeneratedCampaignPlayer>(GetPawn())) { Inventory = Droid->Bag; }
}

void AGeneratedCampaignController::OnPossess(APawn* InPawn)
{
	CloseProgramEditor();
	Super::OnPossess(InPawn);
	if (AGeneratedCampaignPlayer* Droid = Cast<AGeneratedCampaignPlayer>(InPawn)) { Inventory = Droid->Bag; }
}

void AGeneratedCampaignController::OnUnPossess()
{
	CloseProgramEditor();
	Super::OnUnPossess();
}

void AGeneratedCampaignController::PawnLeavingGame()
{
	if (HasAuthority())
	{
		if (AGeneratedCampaignGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<AGeneratedCampaignGameMode>() : nullptr)
		{
			if (Mode->Squad.Contains(Cast<AGeneratedCampaignPlayer>(GetPawn()))) { Mode->ReleaseNetworkGuest(this); }
		}
	}
	Super::PawnLeavingGame();
}

void AGeneratedCampaignController::Message(const FString& Text, bool bError)
{
	if (HasAuthority() && !IsLocalController()) { ClientCampaignStatus(Text); }
	Status = Text;
	if (SessionPanel) { SessionPanel->ShowStatus(Text); SessionPanel->RefreshState(); }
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
	if (Item.Instance.Version)
	{
		FString Error;
		if (!UItemisationLibrary::ValidateItem(Item, *UItemCatalog::CreateDefault(this), Error)) { Message(Error, true); return false; }
		const AGeneratedCampaignPlayer* CampaignPawn = Cast<AGeneratedCampaignPlayer>(GetPawn());
		const auto Duplicate = [&](const F_InventoryItem& Existing) { return Existing.Instance.Version && Existing.Instance.Identity == Item.Instance.Identity; };
		if (Inventory->Inventory.ContainsByPredicate(Duplicate) || (CampaignPawn && CampaignPawn->Items->Equipment.ContainsByPredicate(Duplicate)))
		{ Message(TEXT("This item instance is already owned.")); return false; }
		if (const AGeneratedCampaignGameMode* Mode = GetWorld()->GetAuthGameMode<AGeneratedCampaignGameMode>())
		{
			for (const AGeneratedCampaignPlayer* Droid : Mode->Squad)
			{
				if (Droid && Droid != CampaignPawn && (Droid->Bag->Inventory.ContainsByPredicate(Duplicate) || Droid->Items->Equipment.ContainsByPredicate(Duplicate)))
				{ Message(TEXT("This item instance is already owned by another droid.")); return false; }
			}
		}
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
	DrawText(TEXT("WASD move | Mouse look | E use | Click attack | F5 checkpoint | F9 restore | F10 session"), FColor::White, 20, 20);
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
	const AGeneratedCampaignWorldState* State = GetWorld()->GetGameState<AGeneratedCampaignWorldState>();
	const TArray<TObjectPtr<AGeneratedCampaignPlayer>>* Roster = Mode ? &Mode->Squad : State ? &State->Roster : nullptr;
	if (Roster && Roster->Num() == 4)
	{
		const float X = FMath::Max(20.f, Canvas->SizeX - 440.f);
		DrawText(TEXT("F1-F4 select | H hold | G rally | P program"), FColor::White, X, 150);
		for (int32 Slot = 0; Slot < Roster->Num(); ++Slot)
		{
			const AGeneratedCampaignPlayer* Droid = (*Roster)[Slot];
			if (!Droid) { continue; }
			const F_InventoryItem Chip = Droid->GetProcessorChip();
			const FString ChipText = UDroidInstructions::IsChip(Chip) ? FString::Printf(TEXT("Mk%d %d/%d"), Chip.Instance.Mark, Chip.Instance.Program.Rules.Num(), UDroidInstructions::Capacity(Chip.Instance.Mark)) : TEXT("no chip");
			const FString Control = Droid->Health <= 0 ? TEXT("disabled") : Droid == Pawn ? TEXT("controlled") : Droid->InstructionStatus;
			DrawText(FString::Printf(TEXT("%d  HP %.0f  %s  %s"), Slot + 1, Droid->Health, *ChipText, *Control), Droid->Health <= 0 ? FColor::Red : FColor::Cyan, X, 175 + Slot * 24);
		}
	}
	if (Pawn)
	{
		const F_InventoryItem& Weapon = Pawn->Items->Equipment[int32(E_EquipmentSlot::ES_Weapon)];
		DrawText(FString::Printf(TEXT("%s | Energy %.0f/%.0f | Ammo %d/%d +%d | R reload | V sensor | I inventory"),
			Weapon.ID.IsNone() ? TEXT("Fist") : *Weapon.Name.ToString(), Pawn->Items->Energy, Pawn->Items->Stats().Capacity, Weapon.Instance.Ammo, Weapon.Instance.MagazineSize, Weapon.Instance.Reserve), FColor::White, 20, 110);
		if (Pawn->ShowInventory)
		{
			DrawText(TEXT("Up/Down select | Enter equip/unequip | C use supplies | X drop | I close"), FColor::White, 20, 150);
			const int32 Page = Pawn->SelectedItem / 10 * 10;
			for (int32 Index = Page; Index < FMath::Min(Page + 10, 64 + Pawn->Items->Equipment.Num()); ++Index)
			{
				const F_InventoryItem& Item = Index < 64 ? PC->Inventory->Inventory[Index] : Pawn->Items->Equipment[Index - 64];
				const FString Slot = Index < 64 ? FString::Printf(TEXT("Bag %d"), Index + 1) : StaticEnum<E_EquipmentSlot>()->GetDisplayNameTextByValue(Index - 64).ToString();
				DrawText(FString::Printf(TEXT("%s %s: %s"), Index == Pawn->SelectedItem ? TEXT(">") : TEXT(" "), *Slot, Item.ID.IsNone() ? TEXT("Empty") : *Item.Name.ToString()),
					UItemisationLibrary::QualityColour(Item.Quality).ToFColor(true), 20, 180 + (Index - Page) * 22);
			}
			const F_InventoryItem& Selected = Pawn->SelectedItem < 64 ? PC->Inventory->Inventory[Pawn->SelectedItem] : Pawn->Items->Equipment[Pawn->SelectedItem - 64];
			DrawText(UItemisationLibrary::DescribeItem(Selected).ToString(), FColor::White, 20, 420);
		}
	}
	DrawText(TEXT("+"), FColor::White, Canvas->SizeX * 0.5f, Canvas->SizeY * 0.5f);
}
