#include "GeneratedCampaign.h"
#include "CampaignItemPresentation.h"
#include "CampaignSaveBrowser.h"
#include "BaseInventoryComponent.h"
#include "DroidInstructions.h"
#include "DroidChipWidget.h"
#include "DroidSessionWidget.h"
#include "DroidSessionRecovery.h"
#include "DroidGuestProfile.h"
#include "InventoryLayoutWidget.h"
#include "InventoryWidget.h"
#include "EquipmentWidget.h"
#include "HotbarWidget.h"
#include "Animation/AnimInstance.h"
#include "Engine/SkeletalMesh.h"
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
#include "Engine/DataTable.h"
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

AGeneratedCampaignPlayer::AGeneratedCampaignPlayer(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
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
	static ConstructorHelpers::FObjectFinder<USkeletalMesh> Frame(TEXT("/Game/InventorySystem/Items/Frames/BR_Frame01/Mesh/BR_Frame01_SK.BR_Frame01_SK"));
	static ConstructorHelpers::FClassFinder<UAnimInstance> FrameAnimation(TEXT("/Game/Characters/Droid/ABP_DroidTest"));
	if (Frame.Succeeded()) { GetMesh()->SetSkeletalMesh(Frame.Object); }
	GetMesh()->SetRelativeLocation(FVector(0, 0, -90));
	GetMesh()->SetRelativeRotation(FRotator(0, -90, 0));
	if (FrameAnimation.Succeeded()) { GetMesh()->SetAnimInstanceClass(FrameAnimation.Class); }
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	RolledWeaponVisual = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("RolledWeaponVisual"));
	RolledWeaponVisual->SetupAttachment(GetMesh(), TEXT("hand_r"));
	RolledWeaponVisual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	for (UStaticMeshComponent* ArmourPart : {Head, Torso, L_LowerLeg, L_UpperLeg, L_Foot, L_Hand, L_UpperArm, L_LowerArm,
		L_Clavicle, R_LowerLeg, R_UpperLeg, R_Foot, R_Hand, R_UpperArm, R_LowerArm, R_Clavicle, Pelvis, Belly, R_Toes, L_Toes, Neck})
	{ ArmourPart->SetCollisionEnabled(ECollisionEnabled::NoCollision); }
	static ConstructorHelpers::FObjectFinder<UDataTable> ArmourTable(TEXT("/Game/Items/ItemLists/ItemDataTable.ItemDataTable"));
	if (ArmourTable.Succeeded()) { ArmourPresentationTable = ArmourTable.Object; }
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
	Items->OnAttackPerformed.AddDynamic(this, &AGeneratedCampaignPlayer::HandleWeaponAttack);
	Items->OnReloadPerformed.AddDynamic(this, &AGeneratedCampaignPlayer::HandleWeaponReload);
	Bag->InitInventory(64);
	FString Error;
	F_InventoryItem Starter;
	if (UItemisationLibrary::RollItem(UItemCatalog::CreateDefault(this), TEXT("Weapon.Knuckle-Duster"), 0, 1, E_Quality::Q_Common, Starter, Error))
	{ Items->Equipment[int32(E_EquipmentSlot::ES_Weapon)] = Starter; }
	else { UE_LOG(LogTemp, Error, TEXT("Cannot initialize starter equipment: %s"), *Error); }
	RefreshArmourVisuals();
}

void AGeneratedCampaignPlayer::HandleWeaponAttack(EItemWeaponFamily Family) { PlayWeaponActionAnimation(false); }
void AGeneratedCampaignPlayer::HandleWeaponReload() { PlayWeaponActionAnimation(true); }

void AGeneratedCampaignPlayer::PlayWeaponActionAnimation(bool Reload)
{
	const AGeneratedCampaignGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<AGeneratedCampaignGameMode>() : nullptr;
	const F_InventoryItem& Weapon = Items->Equipment[int32(E_EquipmentSlot::ES_Weapon)];
	const FCampaignItemVisual* Art = Mode && Mode->ItemPresentation && Weapon.Instance.Version ? Mode->ItemPresentation->Find(Weapon.ID) : nullptr;
	UAnimSequenceBase* Animation = Art ? (Reload ? Art->WeaponReloadAnimation.Get() : Art->WeaponAttackAnimation.Get()) : nullptr;
	if (!Animation) { return; }
	RefreshArmourVisuals();
	if (RolledWeaponVisual->GetSkeletalMeshAsset() == Art->WeaponMesh) { RolledWeaponVisual->PlayAnimation(Animation, false); }
}

void AGeneratedCampaignPlayer::RefreshArmourVisuals()
{
	if (!Items || !ArmourPresentationTable) { return; }
	const AGeneratedCampaignGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<AGeneratedCampaignGameMode>() : nullptr;
	const UCampaignItemPresentation* Presentation = Mode ? Mode->ItemPresentation.Get() : nullptr;
	const F_InventoryItem& Weapon = Items->Equipment[int32(E_EquipmentSlot::ES_Weapon)];
	const FCampaignItemVisual* WeaponArt = Presentation && Weapon.Instance.Version ? Presentation->Find(Weapon.ID) : nullptr;
	const bool HasWeaponArt = WeaponArt && WeaponArt->WeaponMesh && GetMesh()->DoesSocketExist(WeaponArt->WeaponSocket);
	const FName NextWeaponId = HasWeaponArt ? Weapon.ID : NAME_None;
	if (VisualizedWeaponId != NextWeaponId || (HasWeaponArt && RolledWeaponVisual->GetSkeletalMeshAsset() != WeaponArt->WeaponMesh))
	{
		RolledWeaponVisual->Stop();
		RolledWeaponVisual->SetAnimation(nullptr);
		VisualizedWeaponId = NextWeaponId;
	}
	if (HasWeaponArt)
	{
		MissingWeaponSocketWarning = NAME_None;
		if (RolledWeaponVisual->GetSkeletalMeshAsset() != WeaponArt->WeaponMesh || RolledWeaponVisual->GetAttachSocketName() != WeaponArt->WeaponSocket || !RolledWeaponVisual->GetRelativeTransform().Equals(WeaponArt->WeaponTransform))
		{ RolledWeaponVisual->SetSkeletalMesh(WeaponArt->WeaponMesh); RolledWeaponVisual->AttachToComponent(GetMesh(), FAttachmentTransformRules::SnapToTargetNotIncludingScale, WeaponArt->WeaponSocket); RolledWeaponVisual->SetRelativeTransform(WeaponArt->WeaponTransform); }
	}
	else
	{
		if (RolledWeaponVisual->GetSkeletalMeshAsset()) { RolledWeaponVisual->SetSkeletalMesh(nullptr); }
		if (WeaponArt && WeaponArt->WeaponMesh && MissingWeaponSocketWarning != Weapon.ID)
		{ MissingWeaponSocketWarning = Weapon.ID; UE_LOG(LogTemp, Error, TEXT("Weapon presentation %s requires missing socket %s"), *Weapon.ID.ToString(), *WeaponArt->WeaponSocket.ToString()); }
		else if (!WeaponArt || !WeaponArt->WeaponMesh) { MissingWeaponSocketWarning = NAME_None; }
	}
	if (VisualizedArmourIds.Num() != 21) { VisualizedArmourIds.Init(NAME_None, 21); }
	TArray<FName> RowNames;
	ArmourPresentationTable->GetRowMap().GetKeys(RowNames);
	RowNames.Sort(FNameLexicalLess());
	for (int32 Slot = 0; Slot < 21; ++Slot)
	{
		const F_InventoryItem& Equipped = Items->Equipment[Slot];
		if (VisualizedArmourIds[Slot] == Equipped.ID) { continue; }
		VisualizedArmourIds[Slot] = Equipped.ID;
		UStaticMeshComponent* Component = nullptr;
		switch (E_EquipmentSlot(Slot))
		{
		case E_EquipmentSlot::ES_Head: Component = Head; break;
		case E_EquipmentSlot::ES_Neck: Component = Neck; break;
		case E_EquipmentSlot::ES_Torso: Component = Torso; break;
		case E_EquipmentSlot::ES_LeftShoulder: Component = L_Clavicle; break;
		case E_EquipmentSlot::ES_RightShoulder: Component = R_Clavicle; break;
		case E_EquipmentSlot::ES_Pelvis: Component = Pelvis; break;
		case E_EquipmentSlot::ES_Belly: Component = Belly; break;
		case E_EquipmentSlot::ES_LeftUpperArm: Component = L_UpperArm; break;
		case E_EquipmentSlot::ES_RightUpperArm: Component = R_UpperArm; break;
		case E_EquipmentSlot::ES_LeftLowerArm: Component = L_LowerArm; break;
		case E_EquipmentSlot::ES_RightLowerArm: Component = R_LowerArm; break;
		case E_EquipmentSlot::ES_LeftHand: Component = L_Hand; break;
		case E_EquipmentSlot::ES_RightHand: Component = R_Hand; break;
		case E_EquipmentSlot::ES_LeftUpperLeg: Component = L_UpperLeg; break;
		case E_EquipmentSlot::ES_RightUpperLeg: Component = R_UpperLeg; break;
		case E_EquipmentSlot::ES_LeftLowerLeg: Component = L_LowerLeg; break;
		case E_EquipmentSlot::ES_RightLowerLeg: Component = R_LowerLeg; break;
		case E_EquipmentSlot::ES_LeftFoot: Component = L_Foot; break;
		case E_EquipmentSlot::ES_RightFoot: Component = R_Foot; break;
		case E_EquipmentSlot::ES_LeftToes: Component = L_Toes; break;
		case E_EquipmentSlot::ES_RightToes: Component = R_Toes; break;
		default: break;
		}
		if (!Component) { continue; }
		UStaticMesh* PresentationMesh = nullptr;
		UMaterialInterface* Material = nullptr;
		if (!Equipped.ID.IsNone() && Equipped.EquipmentType == E_EquipmentType::ET_Armor)
		{
			const FCampaignItemVisual* ArmourArt = Presentation && Equipped.Instance.Version ? Presentation->Find(Equipped.ID) : nullptr;
			if (ArmourArt && ArmourArt->ArmourMesh) { PresentationMesh = ArmourArt->ArmourMesh; }
			for (const FName RowName : RowNames)
			{
				if (PresentationMesh) { break; }
				const F_InventoryItem* Row = ArmourPresentationTable->FindRow<F_InventoryItem>(RowName, TEXT("Campaign armour presentation"), false);
				if (Row && int32(Row->EquipmentSlot) == Slot && Row->EquipmentMesh)
				{ PresentationMesh = Row->EquipmentMesh; Material = Row->EquipmentMaterial; break; }
			}
		}
		Component->SetStaticMesh(PresentationMesh);
		Component->EmptyOverrideMaterials();
		if (Material) { Component->SetMaterial(0, Material); }
	}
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
	if (Bag && OwnerInventory.Num() >= 64 && OwnerInventory.Num() <= 128) { Bag->Inventory = OwnerInventory; }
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
	Component->BindKey(EKeys::T, IE_Pressed, this, &AGeneratedCampaignPlayer::RechargeSquadmateInput);
	Component->BindKey(EKeys::I, IE_Pressed, this, &AGeneratedCampaignPlayer::ToggleInventory);
	Component->BindKey(EKeys::Down, IE_Pressed, this, &AGeneratedCampaignPlayer::NextItem);
	Component->BindKey(EKeys::Up, IE_Pressed, this, &AGeneratedCampaignPlayer::PreviousItem);
	Component->BindKey(EKeys::Enter, IE_Pressed, this, &AGeneratedCampaignPlayer::EquipSelected);
	Component->BindKey(EKeys::C, IE_Pressed, this, &AGeneratedCampaignPlayer::ConsumeSelected);
	Component->BindKey(EKeys::X, IE_Pressed, this, &AGeneratedCampaignPlayer::DropSelected);
	Component->BindKey(EKeys::V, IE_Pressed, this, &AGeneratedCampaignPlayer::Scan);
	Component->BindKey(EKeys::F5, IE_Pressed, this, &AGeneratedCampaignPlayer::Save);
	Component->BindKey(EKeys::F6, IE_Pressed, this, &AGeneratedCampaignPlayer::NextManualSlot);
	Component->BindKey(EKeys::F7, IE_Pressed, this, &AGeneratedCampaignPlayer::SaveManualSlot);
	Component->BindKey(EKeys::F8, IE_Pressed, this, &AGeneratedCampaignPlayer::LoadManualSlot);
	Component->BindKey(EKeys::F9, IE_Pressed, this, &AGeneratedCampaignPlayer::Load);
	Component->BindKey(EKeys::PageUp, IE_Pressed, this, &AGeneratedCampaignPlayer::NextAutosaveSlot);
	Component->BindKey(EKeys::PageDown, IE_Pressed, this, &AGeneratedCampaignPlayer::LoadAutosaveSlot);
	Component->BindKey(EKeys::Home, IE_Pressed, this, &AGeneratedCampaignPlayer::ChangeAutosaveInterval);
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
	if ((ArmourVisualRefreshWait -= DeltaSeconds) <= 0) { ArmourVisualRefreshWait = .5f; RefreshArmourVisuals(); }
	if (HasAuthority() && Items->PhysicalPower)
	{
		if (Health > 0 && GetCharacterMovement()->MovementMode == MOVE_Walking)
		{ Items->ConsumeMovementPower(GetVelocity().Size2D() * DeltaSeconds); }
		GetCharacterMovement()->MaxWalkSpeed = Items->Energy > 0 ? 400 : 150;
	}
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
	if (ShowInventory) { Forward = Right = 0; return; }
	const FRotator Rotation(0, Controller->GetControlRotation().Yaw, 0);
	AddMovementInput(Rotation.Vector(), Forward);
	AddMovementInput(FRotationMatrix(Rotation).GetUnitAxis(EAxis::Y), Right);
	const EItemWeaponFamily Family = Items->Equipment[int32(E_EquipmentSlot::ES_Weapon)].Instance.Family;
	if (HasAuthority() && Firing && !ShowInventory && Items->AttackWait == 0 && Items->ReloadWait == 0 && (Family == EItemWeaponFamily::Automatic || Family == EItemWeaponFamily::Spray)) { Fire(); }
}

void AGeneratedCampaignPlayer::Use()
{
	AGeneratedCampaignController* PC = Cast<AGeneratedCampaignController>(Controller);
	if (!PC || Health <= 0 || ShowInventory || PC->IsProgramming()) { return; }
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

bool AGeneratedCampaignPlayer::RechargeSquadmate(AGeneratedCampaignPlayer* Target, FString& Error)
{
	Error.Empty();
	AGeneratedCampaignController* PC = Cast<AGeneratedCampaignController>(Controller);
	AGeneratedCampaignGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<AGeneratedCampaignGameMode>() : nullptr;
	if (!HasAuthority() || GetNetMode() != NM_Standalone || !PC || !PC->IsLocalController() || Health <= 0 || ShowInventory || PC->IsProgramming() ||
		!Mode || Mode->IsLoading() || !Mode->Squad.Contains(this) || !IsValid(Target) || Target == this || Target->GetWorld() != GetWorld() ||
		!Mode->Squad.Contains(Target) || Target->Health <= 0 || !Items || !Target->Items)
	{ Error = TEXT("Charging requires two living squad droids in a ready standalone campaign."); return false; }
	if (FVector::DistSquared(GetActorLocation(), Target->GetActorLocation()) > FMath::Square(250.0))
	{ Error = TEXT("Squadmate is too far away to recharge."); return false; }
	FHitResult Hit;
	FCollisionQueryParams Query(SCENE_QUERY_STAT(DroidChargeReach), false, this);
	if (GetWorld()->LineTraceSingleByChannel(Hit, GetActorLocation(), Target->GetActorLocation(), ECC_Visibility, Query) && Hit.GetActor() != Target)
	{ Error = TEXT("Squadmate is obstructed; move into clear reach."); return false; }
	float Transferred = 0;
	if (!Items->TransferToDroid(Target->Items, 25.f, Transferred)) { Error = Items->LastError; return false; }
	PC->Message(FString::Printf(TEXT("Transferred %.2f battery energy to droid %d."), Transferred, Target->SquadSlot + 1));
	PC->RefreshCampaignInventoryUI();
	return true;
}

void AGeneratedCampaignPlayer::RechargeSquadmateInput()
{
	AGeneratedCampaignController* PC = Cast<AGeneratedCampaignController>(Controller);
	if (!PC || Health <= 0 || ShowInventory || PC->IsProgramming()) { return; }
	if (GetNetMode() != NM_Standalone) { PC->Message(TEXT("Squad recharge is available in standalone only.")); return; }
	FCollisionQueryParams Query(SCENE_QUERY_STAT(DroidChargeAim), false, this);
	TArray<FHitResult> Hits;
	const FVector Start = Camera->GetComponentLocation();
	GetWorld()->SweepMultiByObjectType(Hits, Start, Start + Camera->GetForwardVector() * 600, FQuat::Identity,
		FCollisionObjectQueryParams(ECC_Pawn), FCollisionShape::MakeSphere(24), Query);
	for (const FHitResult& Hit : Hits)
	{
		if (AGeneratedCampaignPlayer* Target = Cast<AGeneratedCampaignPlayer>(Hit.GetActor()))
		{
			FString Error;
			if (!RechargeSquadmate(Target, Error)) { PC->Message(Error); }
			return;
		}
	}
	PC->Message(TEXT("Look at a nearby squadmate and press T to transfer battery charge."));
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
	if (Health <= 0 || ShowInventory) { return; }
	if (AGeneratedCampaignController* PC = Cast<AGeneratedCampaignController>(Controller))
	{
		if (!HasAuthority()) { PC->ServerDroidAction(PC->LocalWorldEpoch(), DroidId, EDroidRemoteAction::Reload, INDEX_NONE, NAME_None, FGuid()); return; }
		PC->Message(Items->Reload() ? TEXT("Reloading...") : Items->LastError);
	}
}

void AGeneratedCampaignPlayer::ToggleInventory()
{
	if (AGeneratedCampaignController* PC = Cast<AGeneratedCampaignController>(Controller)) { PC->ToggleCampaignInventory(); }
	StopFire();
}
void AGeneratedCampaignPlayer::NextItem() { if (ShowInventory) { SelectedItem = (SelectedItem + 1) % (Bag->Inventory.Num() + Items->Equipment.Num()); } }
void AGeneratedCampaignPlayer::PreviousItem() { if (ShowInventory) { SelectedItem = (SelectedItem + Bag->Inventory.Num() + Items->Equipment.Num() - 1) % (Bag->Inventory.Num() + Items->Equipment.Num()); } }

void AGeneratedCampaignPlayer::RequestSelectedAction(EDroidRemoteAction Action)
{
	AGeneratedCampaignController* PC = Cast<AGeneratedCampaignController>(Controller);
	if (!PC || !ShowInventory || Health <= 0) { return; }
	const int32 BagSize = Bag->Inventory.Num();
	const F_InventoryItem* Item = Bag->Inventory.IsValidIndex(SelectedItem) ? &Bag->Inventory[SelectedItem] :
		SelectedItem >= BagSize && Items->Equipment.IsValidIndex(SelectedItem - BagSize) ? &Items->Equipment[SelectedItem - BagSize] : nullptr;
	if (Item && !Item->ID.IsNone()) { PC->ServerDroidAction(PC->LocalWorldEpoch(), DroidId, Action, SelectedItem, Item->ID, Item->Instance.Identity); }
}

void AGeneratedCampaignPlayer::EquipSelected()
{
	AGeneratedCampaignController* PC = Cast<AGeneratedCampaignController>(Controller);
	if (!PC || !ShowInventory || Health <= 0) { return; }
	if (!HasAuthority()) { RequestSelectedAction(EDroidRemoteAction::Equip); return; }
	const int32 BagSize = Bag->Inventory.Num();
	const int32 Kind = Bag->Inventory.IsValidIndex(SelectedItem) ? UItemisationLibrary::PowerKind(Bag->Inventory[SelectedItem]) : -1;
	const bool Success = Kind == 0 || Kind == 1 ? Items->ExchangePower(Bag, SelectedItem, Kind) :
		SelectedItem < BagSize ? Items->EquipFromBag(PC->Inventory, SelectedItem) : Items->UnequipToBag(PC->Inventory, SelectedItem - BagSize);
	PC->Message(Success ? TEXT("Equipment updated.") : Items->LastError);
	PC->RefreshCampaignInventoryUI();
}

void AGeneratedCampaignPlayer::ConsumeSelected()
{
	AGeneratedCampaignController* PC = Cast<AGeneratedCampaignController>(Controller);
	if (!PC || !ShowInventory || Health <= 0 || !PC->Inventory->Inventory.IsValidIndex(SelectedItem)) { return; }
	if (!HasAuthority()) { RequestSelectedAction(EDroidRemoteAction::Consume); return; }
	const F_InventoryItem& Item = PC->Inventory->Inventory[SelectedItem];
	const int32 Kind = UItemisationLibrary::PowerKind(Item);
	if (Kind == 2 || Kind == 3)
	{
		const bool Reverse = PC->IsInputKeyDown(EKeys::LeftShift) || PC->IsInputKeyDown(EKeys::RightShift);
		const bool Success = Kind == 2 ? Items->TransferBattery(Bag, SelectedItem, Reverse) : Items->LoadFuel(Bag, SelectedItem);
		PC->Message(Success ? TEXT("Power resources updated.") : Items->LastError); PC->RefreshCampaignInventoryUI(); return;
	}
	if (Item.Instance.Version || !Item.ID.ToString().StartsWith(TEXT("GeneratedSupplies"))) { PC->Message(TEXT("Select supplies, a portable battery or fuel cell.")); return; }
	F_InventoryItem Remaining = Item;
	Items->Supply(); Health = FMath::Min(100.f, Health + 25);
	if (--Remaining.Amount > 0) { PC->Inventory->SetInventoryItem(SelectedItem, Remaining); }
	else { PC->Inventory->ClearInventoryItem(SelectedItem); }
	PC->Message(Items->PhysicalPower ? TEXT("Supplies restored reserve ammunition and 25 health; battery energy is unchanged.") : TEXT("Supplies restored energy, reserve ammunition and 25 health."));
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
	AGeneratedLevelLoot* Loot = Mode->LootClass ? GetWorld()->SpawnActor<AGeneratedLevelLoot>(Mode->LootClass, Location, FRotator::ZeroRotator, Parameters) : nullptr;
	if (!Loot) { PC->Message(TEXT("Cannot spawn dropped item."), true); return; }
	Loot->StableId = Id; Loot->InventoryItem = Item; Loot->ID = Item.ID; Loot->ActorName = Item.Name; Loot->WorldMesh = Item.WorldMesh; Loot->RefreshPresentation();
	Level->GameplayActors.Add(Loot); PC->Inventory->ClearInventoryItem(SelectedItem); PC->Message(TEXT("Item dropped with its exact rolls and ammunition."));
}

void AGeneratedCampaignPlayer::Scan()
{
	AGeneratedCampaignController* PC = Cast<AGeneratedCampaignController>(Controller);
	if (!PC || Health <= 0) { return; }
	if (!HasAuthority()) { PC->Message(TEXT("Sensor power use requires standalone authority.")); return; }
	if (!Items->ScanPower()) { PC->Message(Items->LastError); return; }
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

void AGeneratedCampaignPlayer::NextManualSlot()
{
	AGeneratedCampaignController* PC = Cast<AGeneratedCampaignController>(Controller);
	AGeneratedCampaignGameMode* Mode = GetWorld()->GetAuthGameMode<AGeneratedCampaignGameMode>();
	if (!PC || !Mode || GetNetMode() != NM_Standalone) { return; }
	Mode->ManualSlot = Mode->ManualSlot % 10 + 1;
	FString Description;
	if (!Mode->DescribeSaveSlot(false, Mode->ManualSlot, Description)) { PC->Message(Description, true); return; }
	PC->Message(Description + TEXT(" F7 saves; F8 restores."));
}

void AGeneratedCampaignPlayer::SaveManualSlot()
{
	if (AGeneratedCampaignGameMode* Mode = GetWorld()->GetAuthGameMode<AGeneratedCampaignGameMode>()) { Mode->SaveManualCampaign(Mode->ManualSlot); }
}

void AGeneratedCampaignPlayer::LoadManualSlot()
{
	if (AGeneratedCampaignGameMode* Mode = GetWorld()->GetAuthGameMode<AGeneratedCampaignGameMode>()) { Mode->LoadManualCampaign(Mode->ManualSlot); }
}

void AGeneratedCampaignPlayer::NextAutosaveSlot()
{
	AGeneratedCampaignController* PC = Cast<AGeneratedCampaignController>(Controller);
	AGeneratedCampaignGameMode* Mode = GetWorld()->GetAuthGameMode<AGeneratedCampaignGameMode>();
	if (!PC || !Mode || GetNetMode() != NM_Standalone) { return; }
	Mode->AutosaveSlot = Mode->AutosaveSlot % 3 + 1;
	FString Description;
	if (!Mode->DescribeSaveSlot(true, Mode->AutosaveSlot, Description)) { PC->Message(Description, true); return; }
	PC->Message(Description + TEXT(" Page Down restores it."));
}

void AGeneratedCampaignPlayer::LoadAutosaveSlot()
{
	if (AGeneratedCampaignGameMode* Mode = GetWorld()->GetAuthGameMode<AGeneratedCampaignGameMode>()) { Mode->LoadAutosave(Mode->AutosaveSlot); }
}

void AGeneratedCampaignPlayer::ChangeAutosaveInterval()
{
	AGeneratedCampaignController* PC = Cast<AGeneratedCampaignController>(Controller);
	AGeneratedCampaignGameMode* Mode = GetWorld()->GetAuthGameMode<AGeneratedCampaignGameMode>();
	if (!PC || !Mode || GetNetMode() != NM_Standalone) { return; }
	FString Error;
	if (!Mode->ChangeAutosaveInterval(Error)) { PC->Message(Error, true); return; }
	PC->Message(FString::Printf(TEXT("Autosave interval: %d minutes."), Mode->AutosaveMinutes));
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
			if (!Switched) { PC->Message(TEXT("Squad disabled. Press F9 to restore your checkpoint or F11 to choose a save."), true); }
		}
	}
	OnDroidDamaged(Applied, Health == 0);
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
	if (IsLocalController() && CampaignInventoryUI && (InventoryUIRefreshWait -= DeltaSeconds) <= 0)
	{ InventoryUIRefreshWait = .2f; RefreshCampaignInventoryUI(); }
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
#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
		if (SmokePhase == 1)
		{
			FString Error;
			if (!RunInventoryCallbackSmoke(Error)) { Fail(Error); return; }
			UE_LOG(LogTemp, Display, TEXT("SquadSmoke INVENTORY_CALLBACKS_PASS"));
		}
#endif
		const int32 Slot = SmokePhase - 1;
		AGeneratedCampaignPlayer* Droid = Mode->Squad[Slot];
		if (!IsValid(Droid) || Droid->IsHidden() || Droid->Health <= 0 || !Droid->Camera || !Droid->CameraBoom)
		{ Fail(FString::Printf(TEXT("Droid %d is unavailable or hidden."), Slot + 1)); return; }
		const USkeletalMesh* ExpectedFrame = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/InventorySystem/Items/Frames/BR_Frame01/Mesh/BR_Frame01_SK.BR_Frame01_SK"));
		const UClass* ExpectedAnimation = LoadClass<UAnimInstance>(nullptr, TEXT("/Game/Characters/Droid/ABP_DroidTest.ABP_DroidTest_C"));
		if (!ExpectedFrame || !ExpectedAnimation || !Droid->GetMesh()->GetSkeletalMeshAsset() || Droid->GetMesh()->GetSkeletalMeshAsset() != ExpectedFrame ||
			Droid->GetMesh()->GetAnimClass() != ExpectedAnimation || Droid->GetMesh()->bHiddenInGame || !Droid->GetMesh()->IsVisible())
		{ Fail(FString::Printf(TEXT("Droid %d is missing the animated BR_Frame01 presentation."), Slot + 1)); return; }
		TInlineComponentArray<UStaticMeshComponent*> ArmourComponents(Droid);
		int32 AttachedArmourSlots = 0;
		for (UStaticMeshComponent* Part : ArmourComponents)
		{
			if (!Part || Part->GetAttachParent() != Droid->GetMesh()) { continue; }
			if (!Droid->GetMesh()->DoesSocketExist(Part->GetAttachSocketName()))
			{ Fail(FString::Printf(TEXT("Droid %d armour component %s has a missing frame socket."), Slot + 1, *Part->GetName())); return; }
			++AttachedArmourSlots;
		}
		if (AttachedArmourSlots != 21) { Fail(FString::Printf(TEXT("Droid %d has %d/21 frame-attached armour slots."), Slot + 1, AttachedArmourSlots)); return; }
		if (!CampaignInventoryUI || !CampaignInventoryUI->Hotbar || CampaignInventoryUI->Hotbar->HotbarSlots.Num() != 8)
		{ Fail(TEXT("The campaign drag-and-drop inventory was not fully constructed.")); return; }
		if (!Mode->SwitchDroid(this, Slot) || GetPawn() != Droid || Inventory != Droid->Bag ||
			CampaignInventoryUI->InventorySlots.Num() != int32(E_EquipmentSlot::ES_TotalCount) + Droid->Bag->Inventory.Num())
		{ Fail(FString::Printf(TEXT("Cannot switch to droid %d and its bag."), Slot + 1)); return; }
		UE_LOG(LogTemp, Display, TEXT("SquadSmoke SWITCH slot=%d frame=BR_Frame01 armour_slots=21"), Slot + 1);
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

void AGeneratedCampaignController::ToggleSaveBrowser()
{
	if (!IsLocalController()) { return; }
	if (SaveBrowser) { CloseSaveBrowser(); return; }
	AGeneratedCampaignPlayer* Droid = Cast<AGeneratedCampaignPlayer>(GetPawn());
	AGeneratedCampaignGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<AGeneratedCampaignGameMode>() : nullptr;
	if (GetNetMode() != NM_Standalone || !Mode || !Mode->Builder || !Mode->Builder->CurrentLevel || Mode->IsLoading() || !Mode->CampaignId.IsValid() || !Droid)
	{ Message(TEXT("The save browser requires a ready standalone campaign and controlled droid.")); return; }
	if (Droid->ShowInventory || IsProgramming()) { Message(TEXT("Close the current panel before opening saves.")); return; }
	Droid->StopFire(); Droid->ResetMovement();
	SaveBrowser = CreateWidget<UCampaignSaveBrowser>(this, UCampaignSaveBrowser::StaticClass());
	if (!SaveBrowser) { Message(TEXT("Cannot create save browser."), true); return; }
	SaveBrowser->InitializeBrowser(this); SaveBrowser->AddToViewport();
	FInputModeUIOnly Input; Input.SetWidgetToFocus(SaveBrowser->TakeWidget()); SetInputMode(Input); bShowMouseCursor = true;
}

void AGeneratedCampaignController::CloseSaveBrowser()
{
	if (!SaveBrowser) { return; }
	SaveBrowser->RemoveFromParent(); SaveBrowser = nullptr;
	bShowMouseCursor = false; SetInputMode(FInputModeGameOnly());
}

void AGeneratedCampaignController::OnRep_Pawn()
{
	CloseSaveBrowser();
	CloseChest();
	CloseProgramEditor();
	Super::OnRep_Pawn();
	if (AGeneratedCampaignPlayer* Droid = Cast<AGeneratedCampaignPlayer>(GetPawn()))
	{
		Inventory = Droid->Bag; Droid->ShowInventory = false;
		if (CampaignInventoryUI) { CampaignInventoryUI->Inventory->InventoryVisable = ESlateVisibility::Hidden; CampaignInventoryUI->Equipment->EquipmentVisibility = ESlateVisibility::Hidden; }
	}
	if (IsLocalController()) { SetInputMode(FInputModeGameOnly()); bShowMouseCursor = false; RefreshCampaignInventoryUI(); }
}

void AGeneratedCampaignController::OnPossess(APawn* InPawn)
{
	CloseSaveBrowser();
	CloseChest();
	CloseProgramEditor();
	Super::OnPossess(InPawn);
	if (AGeneratedCampaignPlayer* Droid = Cast<AGeneratedCampaignPlayer>(InPawn))
	{
		Inventory = Droid->Bag; Droid->ShowInventory = false;
		if (CampaignInventoryUI) { CampaignInventoryUI->Inventory->InventoryVisable = ESlateVisibility::Hidden; CampaignInventoryUI->Equipment->EquipmentVisibility = ESlateVisibility::Hidden; }
	}
	if (IsLocalController()) { SetInputMode(FInputModeGameOnly()); bShowMouseCursor = false; RefreshCampaignInventoryUI(); }
}

void AGeneratedCampaignController::OnUnPossess()
{
	CloseSaveBrowser();
	CloseChest();
	CloseProgramEditor();
	if (CampaignInventoryUI) { CampaignInventoryUI->Inventory->InventoryVisable = ESlateVisibility::Hidden; CampaignInventoryUI->Equipment->EquipmentVisibility = ESlateVisibility::Hidden; }
	if (IsLocalController()) { bShowMouseCursor = false; SetInputMode(FInputModeGameOnly()); }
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
	const AGeneratedCampaignGameMode* Mode = GetWorld()->GetAuthGameMode<AGeneratedCampaignGameMode>();
	const FString Controls = Mode && GetNetMode() == NM_Standalone ? FString::Printf(TEXT("WASD mouse | E use | T charge | Click attack | F5/F9 | F6 %d F7/F8 | PgUp %d PgDn | Home %dm | F11 saves"), Mode->ManualSlot, Mode->AutosaveSlot, Mode->AutosaveMinutes) :
		TEXT("WASD move | Mouse look | E use | Click attack | F5 checkpoint | F9 restore | F10 session");
	DrawText(Controls, FColor::White, 20, 140);
	DrawText(PC->Status, FColor::Yellow, 20, 170);
	if (Mode)
	{
		const FString Countdown = Mode->DemolitionCountdownText();
		if (!Countdown.IsEmpty()) { DrawText(Countdown, FColor::Red, 20, 105); }
	}
	const AGeneratedCampaignPlayer* Pawn = Cast<AGeneratedCampaignPlayer>(PC->GetPawn());
	if (Mode && Mode->Builder && Mode->Builder->CurrentLevel)
	{
		const AGeneratedLevel* Level = Mode->Builder->CurrentLevel;
		DrawText(FString::Printf(TEXT("Mission %d Base %d | Health %.0f | Items %d | Card:%d Switch:%d Power:%d Objective:%d"),
			Level->Layout.Recipe.Mission, Level->Layout.Recipe.Base, Pawn ? Pawn->Health : 0,
			PC->Inventory->GetInventoryItemCount(), !!(Level->ProgressFlags & 1), !!(Level->ProgressFlags & 2),
			!!(Level->ProgressFlags & 4), !!(Level->ProgressFlags & 8)), FColor::Cyan, 20, 200);
		if (Pawn && Level->Layout.Recipe.GeneratorVersion >= 2)
		{
			const UCapsuleComponent* Capsule = Pawn->GetCapsuleComponent();
			for (int32 Index = 0; Capsule && Capsule->GetUpVector().Equals(FVector::UpVector) && Index < Level->Layout.Rooms.Num(); ++Index)
			{
				const FLevelRoom& Room = Level->Layout.Rooms[Index];
				if (Room.Role != ELevelRoomRole::Unassigned && Level->ContainsUprightCapsule(Index, Capsule->GetComponentLocation(),
					Capsule->GetScaledCapsuleRadius(), Capsule->GetScaledCapsuleHalfHeight()))
				{
					DrawText(Room.Role == ELevelRoomRole::Entrance ? TEXT("Entrance room") : TEXT("Generator control room (prototype)"), FColor::Cyan, 20, 230);
					break;
				}
			}
		}
	}
	const AGeneratedCampaignWorldState* State = GetWorld()->GetGameState<AGeneratedCampaignWorldState>();
	const TArray<TObjectPtr<AGeneratedCampaignPlayer>>* Roster = Mode ? &Mode->Squad : State ? &State->Roster : nullptr;
	if (Roster && Roster->Num() == 4)
	{
		const float X = FMath::Max(20.f, Canvas->SizeX - 440.f);
		DrawText(TEXT("F1-F4 select | H hold | G rally | P program"), FColor::White, X, 270);
		for (int32 Slot = 0; Slot < Roster->Num(); ++Slot)
		{
			const AGeneratedCampaignPlayer* Droid = (*Roster)[Slot];
			if (!Droid) { continue; }
			const F_InventoryItem Chip = Droid->GetProcessorChip();
			const FString ChipText = UDroidInstructions::IsChip(Chip) ? FString::Printf(TEXT("Mk%d %d/%d"), Chip.Instance.Mark, Chip.Instance.Program.Rules.Num(), UDroidInstructions::Capacity(Chip.Instance.Mark)) : TEXT("no chip");
			const FString Control = Droid->Health <= 0 ? TEXT("disabled") : Droid == Pawn ? TEXT("controlled") : Droid->InstructionStatus;
			DrawText(FString::Printf(TEXT("%d  HP %.0f  %s  %s"), Slot + 1, Droid->Health, *ChipText, *Control), Droid->Health <= 0 ? FColor::Red : FColor::Cyan, X, 295 + Slot * 24);
		}
	}
	if (Pawn)
	{
		const F_InventoryItem& Weapon = Pawn->Items->Equipment[int32(E_EquipmentSlot::ES_Weapon)];
		DrawText(FString::Printf(TEXT("%s | Energy %.0f/%.0f | Ammo %d/%d +%d | R reload | V sensor | I inventory"),
			Weapon.ID.IsNone() ? TEXT("Fist") : *Weapon.Name.ToString(), Pawn->Items->Energy, Pawn->Items->Stats().Capacity, Weapon.Instance.Ammo, Weapon.Instance.MagazineSize, Weapon.Instance.Reserve), FColor::White, 20, 230);
		if (Pawn->ShowInventory)
		{
			DrawText(TEXT("Up/Down select | Enter equip/unequip | C use supplies | X drop | I close"), FColor::White, 20, 270);
			const int32 Page = Pawn->SelectedItem / 10 * 10;
			const int32 BagSize = PC->Inventory->Inventory.Num();
			for (int32 Index = Page; Index < FMath::Min(Page + 10, BagSize + Pawn->Items->Equipment.Num()); ++Index)
			{
				const F_InventoryItem& Item = Index < BagSize ? PC->Inventory->Inventory[Index] : Pawn->Items->Equipment[Index - BagSize];
				const FString Slot = Index < BagSize ? FString::Printf(TEXT("Bag %d"), Index + 1) : StaticEnum<E_EquipmentSlot>()->GetDisplayNameTextByValue(Index - BagSize).ToString();
				DrawText(FString::Printf(TEXT("%s %s: %s"), Index == Pawn->SelectedItem ? TEXT(">") : TEXT(" "), *Slot, Item.ID.IsNone() ? TEXT("Empty") : *Item.Name.ToString()),
					UItemisationLibrary::QualityColour(Item.Quality).ToFColor(true), 20, 300 + (Index - Page) * 22);
			}
			const int32 SelectedIndex = FMath::Clamp(Pawn->SelectedItem, 0, BagSize + Pawn->Items->Equipment.Num() - 1);
			const F_InventoryItem& Selected = SelectedIndex < BagSize ? PC->Inventory->Inventory[SelectedIndex] : Pawn->Items->Equipment[SelectedIndex - BagSize];
			DrawText(UItemisationLibrary::DescribeItem(Selected).ToString(), FColor::White, 20, 540);
		}
	}
	DrawText(TEXT("+"), FColor::White, Canvas->SizeX * 0.5f, Canvas->SizeY * 0.5f);
}
