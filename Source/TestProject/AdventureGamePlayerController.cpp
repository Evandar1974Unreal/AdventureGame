// Fill out your copyright notice in the Description page of Project Settings.
#include "AdventureGamePlayerController.h"
#include "UsableActor.h"
#include "AdventureGameCharacter.h"
#include "EquipmentInventoryComponent.h"
#include "InventoryManagementComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Kismet/KismetSystemLibrary.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "ClassStartingEquipment.h"
#include "ItemList.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "TimerManager.h"
#include "InventoryHUD.h"
#include "InventoryLayout.h"
#include "InteractiveText.h"
#include "PlayerFrame.h"
#include "HudLayout.h"
#include "InventorySystem/Public/GlobalValues.h"
#include "Blueprint/UserWidget.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h" 

#include "MovementInterface.h"


void AAdventureGamePlayerController::UIClearHotbarItem_Implementation(int32 Slot)
{
	InventoryManagementComponent->Client_ClearHotbarSlot(Slot);
}

void AAdventureGamePlayerController::UICloseContainer_Implementation()
{
	InventoryManagementComponent->Client_CloseContainer();
}

void AAdventureGamePlayerController::UICloseEquipment_Implementation()
{
	UE_LOG(LogTemp, Warning, TEXT("UICloseEquipment_Implementation"));
	InventoryManagementComponent->Client_CloseEquipment();
}

void AAdventureGamePlayerController::UICloseInventory_Implementation()
{
	InventoryManagementComponent->Client_CloseInventory();
}

void AAdventureGamePlayerController::UIDepositContainerItem_Implementation(int32 FromSlot, int32 ToSlot)
{
	InventoryManagementComponent->Server_DepositContainerItem(FromSlot, ToSlot);
}

void AAdventureGamePlayerController::UIDropInventoryItem_Implementation(int32 Slot)
{
	InventoryManagementComponent->Server_DropItemFromInventory(Slot);
}

void AAdventureGamePlayerController::UIEquipFromContainer_Implementation(int32 FromSlot, int32 ToSlot)
{
	InventoryManagementComponent->Server_EquipFromContainer(FromSlot, ToSlot);
}

void AAdventureGamePlayerController::UIEquipInventoryItem_Implementation(int32 FromSlot, int32 ToSlot)
{
	InventoryManagementComponent->Server_EquipFromInventory(FromSlot, ToSlot);
}

void AAdventureGamePlayerController::UIGetIsShiftKeyDown_Implementation(bool& IsShiftKeyDown)
{
	IsShiftKeyDown = bIsShiftKeyDown;
}

void AAdventureGamePlayerController::UIGetPlayerStats_Implementation(int32& Gold, int32& Damage, int32& Armour, int32& Strength, int32& Dexterity, int32& Inteligence, int32& InventorySize)
{
	Gold = InventoryManagementComponent->Curency;
	Damage = InventoryManagementComponent->Damage;
	Armour = InventoryManagementComponent->Armour;
	Strength = InventoryManagementComponent->Strength;
	Dexterity = InventoryManagementComponent->Dexterity;
	Inteligence = InventoryManagementComponent->Intelligence;
	InventorySize = InventoryManagementComponent->InventoryCapacity;
}

void AAdventureGamePlayerController::UIGetToolTipInfo_Implementation(FName ItemID, F_InventoryItem& InventoryItem)
{

	UDataTable* LocalItemList = ItemList;
	if (LocalItemList == nullptr)
	{
		UE_LOG(LogTemp, Warning, TEXT("ItemList not found"));
		return;
	}
	auto list = LocalItemList->GetRowMap();
	if (list.Num() > 0)
	{
		for (auto& Elem : list)
		{
			F_InventoryItem* Item = LocalItemList->FindRow<F_InventoryItem>(Elem.Key, "");
			if (Item != nullptr)
			{
				if (Item->ID == ItemID)
				{
					InventoryItem = *Item;
				}
			}
		}
	}
}

void AAdventureGamePlayerController::UIMoveContainerItem_Implementation(int32 FromSlot, int32 ToSlot)
{
	InventoryManagementComponent->Server_MoveContainerItem(FromSlot, ToSlot);
}

void AAdventureGamePlayerController::UIMoveHotbarItem_Implementation(int32 FromSlot, int32 ToSlot, bool bIsDraggedFromInventory, bool bIsDraggedFromHotbar)
{
	InventoryManagementComponent->Client_MoveHotbarSlotItem(FromSlot, ToSlot, bIsDraggedFromInventory, bIsDraggedFromHotbar);
}

void AAdventureGamePlayerController::UIMoveInventoryItem_Implementation(int32 FromSlot, int32 ToSlot)
{
	InventoryManagementComponent->Server_MoveInventoryItem(FromSlot, ToSlot);
}

void AAdventureGamePlayerController::UISetIsMouseOverUI_Implementation(bool IsMouseOverUI)
{
	bIsMouseOverUI = IsMouseOverUI;
}

void AAdventureGamePlayerController::UISplitContainerItem_Implementation(int32 FromSlot, int32 ToSlot, int32 Amount)
{
	InventoryManagementComponent->Server_SplitContainerItem(FromSlot, ToSlot, Amount);
}

void AAdventureGamePlayerController::UISplitInventoryItem_Implementation(int32 FromSlot, int32 ToSlot, int32 Amount)
{
	InventoryManagementComponent->Server_SplitInventoryItem(FromSlot, ToSlot, Amount);
}

void AAdventureGamePlayerController::UISplitItemFromContainer_Implementation(int32 FromSlot, int32 ToSlot, int32 Amount)
{
	InventoryManagementComponent->Server_SplitItemFromContainer(FromSlot, ToSlot, Amount);
}

void AAdventureGamePlayerController::UISplitItemFromInventory_Implementation(int32 FromSlot, int32 ToSlot, int32 Amount)
{
	InventoryManagementComponent->Server_SplitItemFromInventory(FromSlot, ToSlot, Amount);
}

void AAdventureGamePlayerController::UITakeContainerItem_Implementation(int32 FromSlot, int32 ToSlot)
{
	InventoryManagementComponent->Server_TakeContainerItem(FromSlot, ToSlot);
}

void AAdventureGamePlayerController::UIUnEquipToContainer_Implementation(int32 FromSlot, int32 ToSlot)
{
	InventoryManagementComponent->Server_UnequipToContainer(FromSlot, ToSlot);
}

void AAdventureGamePlayerController::UIUnequipInventoryItem_Implementation(int32 FromSlot, int32 ToSlot)
{
	InventoryManagementComponent->Server_UnequipToInventory(FromSlot, ToSlot);
}

void AAdventureGamePlayerController::UIUseContainerItem_Implementation(int32 Slot)
{
	InventoryManagementComponent->Server_UseContainerItem(Slot);
}

void AAdventureGamePlayerController::UIUseInventoryItem_Implementation(int32 Slot)
{
	InventoryManagementComponent->Server_UseInventoryItem(Slot);
}

AAdventureGamePlayerController::AAdventureGamePlayerController(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	PlayerInventoryComponent = CreateDefaultSubobject<UEquipmentInventoryComponent>(TEXT("PlayerInventoryComponent"));
	InventoryManagementComponent = CreateDefaultSubobject<UInventoryManagementComponent>(TEXT("InventoryManagementComponent"));
}

void AAdventureGamePlayerController::Move(const FInputActionValue& Value)
{
	APawn* pawn = GetPawn();
	if (UKismetSystemLibrary::DoesImplementInterface(pawn, UMovementInterface::StaticClass())) {
		IMovementInterface::Execute_Move(pawn, Value);
	}
}

void AAdventureGamePlayerController::Look(const FInputActionValue& Value)
{
	APawn* pawn = GetPawn();
	if (UKismetSystemLibrary::DoesImplementInterface(pawn, UMovementInterface::StaticClass())) {
		IMovementInterface::Execute_Look(pawn, Value);
	}
}

void AAdventureGamePlayerController::Jump()
{
	APawn* pawn = GetPawn();
	if (UKismetSystemLibrary::DoesImplementInterface(pawn, UMovementInterface::StaticClass())) {
		IMovementInterface::Execute_Jump(pawn);
	}
}

void AAdventureGamePlayerController::StopJumping()
{
	APawn* pawn = GetPawn();
	if (UKismetSystemLibrary::DoesImplementInterface(pawn, UMovementInterface::StaticClass())) {
		IMovementInterface::Execute_StopJumping(pawn);
	}
}


void AAdventureGamePlayerController::Sprint()
{

}

void AAdventureGamePlayerController::OpenCloseInventoryEquipment()
{
	if (InventoryManagementComponent->bInventoryOpen)
	{
		InventoryManagementComponent->Client_CloseInventory();
		InventoryManagementComponent->Client_CloseEquipment();
		return;
	}
	InventoryManagementComponent->Client_OpenInventory();
	InventoryManagementComponent->Client_OpenEquipment();
}

void AAdventureGamePlayerController::OpenCloseInventory()
{
	if (InventoryManagementComponent->bInventoryOpen)
	{
		InventoryManagementComponent->Client_CloseInventory();
		return;
	}
	InventoryManagementComponent->Client_OpenInventory();
}

void AAdventureGamePlayerController::OpenCloseEquipment()
{
	if (InventoryManagementComponent->bEquipmentOpen)
	{
		InventoryManagementComponent->Client_CloseEquipment();
		return;
	}
	InventoryManagementComponent->Client_OpenEquipment();
}

void AAdventureGamePlayerController::Usable()
{
	Server_OnActorUsed();
}

void AAdventureGamePlayerController::ViewChange()
{
	Server_SetThirdPerson(!bIsThirdPersonView);
}

void AAdventureGamePlayerController::SplitItems()
{
	bIsShiftKeyDown = true;
}

void AAdventureGamePlayerController::StopSplitItems()
{
	bIsShiftKeyDown = false;
}

void AAdventureGamePlayerController::HotbarSlot1()
{
	InventoryManagementComponent->Client_UseHotbarSlot(0);
}

void AAdventureGamePlayerController::HotbarSlot2()
{
	InventoryManagementComponent->Client_UseHotbarSlot(1);
}

void AAdventureGamePlayerController::HotbarSlot3()
{
	InventoryManagementComponent->Client_UseHotbarSlot(2);
}

void AAdventureGamePlayerController::HotbarSlot4()
{
	InventoryManagementComponent->Client_UseHotbarSlot(3);
}

void AAdventureGamePlayerController::HotbarSlot5()
{
	InventoryManagementComponent->Client_UseHotbarSlot(4);
}

void AAdventureGamePlayerController::HotbarSlot6()
{
	InventoryManagementComponent->Client_UseHotbarSlot(5);
}

void AAdventureGamePlayerController::HotbarSlot7()
{
	InventoryManagementComponent->Client_UseHotbarSlot(6);
}

void AAdventureGamePlayerController::HotbarSlot8()
{
	InventoryManagementComponent->Client_UseHotbarSlot(7);
}

void AAdventureGamePlayerController::RMBSteer()
{
	bIsRightMouseButtonDown = true;
}

void AAdventureGamePlayerController::StopRMBSteer()
{
	bIsRightMouseButtonDown = false;
}

void AAdventureGamePlayerController::IncreaseInventorySize()
{
	InventoryManagementComponent->Server_IncreaseInventorySize(1);
}

void AAdventureGamePlayerController::DecreaseInventorySize()
{
	InventoryManagementComponent->Server_DecreaseInventorySize(1);
}


void AAdventureGamePlayerController::Client_GetUsableActorFocus_Implementation()
{
	AActor* usableActor = GetUsableActor();
	if (usableActor != LastUsableActor)
	{
		bIsNewFocus = true;
		if (LastUsableActor != nullptr)
		{
			if (UKismetSystemLibrary::DoesImplementInterface(LastUsableActor, UUsableActorInterface::StaticClass()))
			{
				IUsableActorInterface::Execute_EndOutlineFocus(LastUsableActor);
				LastUsableActor = nullptr;
				SetInteractText(FText::FromString(""));
				HideInteractText();
			}
		}

	}
	if (usableActor != nullptr)
	{
		LastUsableActor = usableActor;
		if (bIsNewFocus)
		{

			if (UKismetSystemLibrary::DoesImplementInterface(LastUsableActor, UUsableActorInterface::StaticClass()))
			{
				IUsableActorInterface::Execute_BeginOutlineFocus(LastUsableActor);
				bIsNewFocus = false;
				SetInteractText(IUsableActorInterface::Execute_GetUseActionText(LastUsableActor));
				ShowInteractText();
			}
		}
	}
	else
	{
		SetInteractText(FText::FromString(""));
		HideInteractText();
	}
	if (LastUsableActor != nullptr)
	{
		if (UKismetSystemLibrary::DoesImplementInterface(LastUsableActor, UUsableActorInterface::StaticClass()))
		{
			if (!IUsableActorInterface::Execute_GetIsActorUsable(LastUsableActor))
			{
				IUsableActorInterface::Execute_EndOutlineFocus(LastUsableActor);
				if (InventoryManagementComponent->CurrentContainer == LastUsableActor)
				{
					InventoryManagementComponent->Server_CloseContainer();
				}
				SetInteractText(FText::FromString(""));
				HideInteractText();
				return;
			}
		}
	}
}

void AAdventureGamePlayerController::Server_OnActorUsed_Implementation()
{
	if (!HasAuthority()) { return; }
	{
		AActor* usableActor = GetUsableActor();
		if (usableActor != nullptr)
		{
			if (UKismetSystemLibrary::DoesImplementInterface(usableActor, UUsableActorInterface::StaticClass()))
			{
				IUsableActorInterface::Execute_OnActorUsed(usableActor, this);
			}
		}
	}
}

void AAdventureGamePlayerController::Server_SetThirdPerson_Implementation(bool bIsThirdPerson)
{
	if (HasAuthority())
	{
		bIsThirdPersonView = bIsThirdPerson;
		OnRep_IsThirdPerson();
	}
	else
	{
		Server_SetThirdPerson(bIsThirdPerson);
	}
}

void AAdventureGamePlayerController::Server_StopRegenHealth_Implementation()
{
	GetWorldTimerManager().ClearTimer(RegenHealthTimerHandle);
	RegenHealthTimerHandle.Invalidate();
}

void AAdventureGamePlayerController::Server_StartRegenHealth_Implementation()
{
	if (RegenTickCount >= RegenDuration) { Server_StopRegenHealth(); return; }
	FMath::Clamp(Health + HealthTick, 0, MaxHealth);
	RegenTickCount++;
}

void AAdventureGamePlayerController::Server_RegenHealth_Implementation()
{
	GetWorldTimerManager().SetTimer(RegenHealthTimerHandle, this, &AAdventureGamePlayerController::Server_StartRegenHealth, 1.0f, true);
}

void AAdventureGamePlayerController::SetPlayerViewMode(bool bIsThirdPerson)
{

	if (bIsThirdPerson)
	{
		CharacterReference->bUseControllerRotationYaw = false;
		CharacterReference->GetCharacterMovement()->bOrientRotationToMovement = true;
		CharacterReference->FollowCamera->bUsePawnControlRotation = false;
		CharacterReference->FollowCamera->AddLocalOffset(FVector(0, 24, 16), false, false);
		CharacterReference->CameraBoom->TargetArmLength = 372;
		return;
	}
	CharacterReference->bUseControllerRotationYaw = true;
	CharacterReference->GetCharacterMovement()->bOrientRotationToMovement = false;
	CharacterReference->FollowCamera->bUsePawnControlRotation = true;
	CharacterReference->FollowCamera->AddLocalOffset(FVector(0, -24, -16), false, false);
	CharacterReference->CameraBoom->TargetArmLength = 0;
}

void AAdventureGamePlayerController::SetInteractText(FText Text)
{

	HudReference->InteractiveText->Message = Text;
}

FText AAdventureGamePlayerController::GetActorActionText(AUsableActor* UsableActor)
{
	FText NewText = FText::FromString(FString::Printf(TEXT("%s %s"), *UsableActor->Action.ToString(), *FText::FromName(UsableActor->ActorName).ToString()));
	return NewText;
}

void AAdventureGamePlayerController::ShowInteractText()
{
	if (HudReference->InteractiveText->Message.IsEmpty())
	{
		return;
	}
	HudReference->InteractiveText->TextVisibility = ESlateVisibility::SelfHitTestInvisible;
}

void AAdventureGamePlayerController::HideInteractText()
{
	HudReference->InteractiveText->TextVisibility = ESlateVisibility::Hidden;
}

void AAdventureGamePlayerController::ServerLoadPlayerItems()
{
	E_Classes LocalStartingClass;
	if (!HasAuthority()) { return; }
	int32 randomClass = FMath::RandRange(0, (uint8)E_Classes::C_Absolute - 1);
	LocalStartingClass = (E_Classes)randomClass;
	TArray<FName> LocalItemIDs;
	TArray<F_Item> LocalItems;
	FName LocalTestID;
	TArray<F_InventoryItem> LocalInventoryItems;
	F_NPCItems* LocalNPCItems = ClassStartingEquipment->FindRow<F_NPCItems>(*UEnum::GetDisplayValueAsText(LocalStartingClass).ToString(), "");
	if (LocalNPCItems)
	{
		LocalItemIDs.Add(LocalNPCItems->Head);
		LocalItemIDs.Add(LocalNPCItems->Neck);
		LocalItemIDs.Add(LocalNPCItems->Torso);
		LocalItemIDs.Add(LocalNPCItems->LeftUpperArm);
		LocalItemIDs.Add(LocalNPCItems->LeftLowerArm);
		LocalItemIDs.Add(LocalNPCItems->LeftHand);
		LocalItemIDs.Add(LocalNPCItems->RightUpperArm);
		LocalItemIDs.Add(LocalNPCItems->RightLowerArm);
		LocalItemIDs.Add(LocalNPCItems->RightHand);
		LocalItemIDs.Add(LocalNPCItems->LeftUpperLeg);
		LocalItemIDs.Add(LocalNPCItems->LeftLowerLeg);
		LocalItemIDs.Add(LocalNPCItems->LeftFoot);
		LocalItemIDs.Add(LocalNPCItems->LeftToes);
		LocalItemIDs.Add(LocalNPCItems->RightUpperLeg);
		LocalItemIDs.Add(LocalNPCItems->RightLowerLeg);
		LocalItemIDs.Add(LocalNPCItems->RightFoot);
		LocalItemIDs.Add(LocalNPCItems->RightToes);
		LocalItemIDs.Add(LocalNPCItems->L_Clavicle);
		LocalItemIDs.Add(LocalNPCItems->R_Clavicle);
		LocalItemIDs.Add(LocalNPCItems->Pelvis);
		LocalItemIDs.Add(LocalNPCItems->Belly);
		LocalItemIDs.Add(LocalNPCItems->MainHand);
		LocalItemIDs.Add(LocalNPCItems->OffHand);
		LocalItems = LocalNPCItems->Inventory;

		for (int32 i = 0; i < LocalItemIDs.Num(); i++)
		{
			F_InventoryItem* LocalItem = ItemList->FindRow<F_InventoryItem>(LocalItemIDs[i], "");
			if (LocalItem)
			{
				SetArrayElement<F_InventoryItem>(*LocalItem, LocalInventoryItems, i);
			}
			if (!LocalItem)
			{

				LocalInventoryItems[i] = F_InventoryItem();
			}
		}
		for (int32 i = 0; i < LocalItems.Num(); i++)
		{
			F_InventoryItem* LocalItem = ItemList->FindRow<F_InventoryItem>(LocalItems[i].ID, "");
			if (LocalItem)
			{
				LocalItem->Amount = LocalItems[i].Amount;

				if (LocalItem->ItemType == E_ItemType::IT_Curency)
				{
					bool bSuccess;
					F_InventoryItem OutItem;
					InventoryManagementComponent->TryToAddItemToInventory(*LocalItem, PlayerInventoryComponent, bSuccess, OutItem);
				}
				else
				{
					LocalInventoryItems.Add(*LocalItem);
				}
			}
		}
		PlayerInventoryComponent->LoadInventoryItems(LocalInventoryItems, InventoryManagementComponent->InventoryCapacity);
		return;
	}
	InventoryManagementComponent->Server_InitInventory();
}

void AAdventureGamePlayerController::OnActorUsed()
{
	if (!HasAuthority()) { return; }
	AActor* LocalActor = GetUsableActor();
	if (LocalActor != nullptr)
	{
		if (UKismetSystemLibrary::DoesImplementInterface(LocalActor, UUsableActorInterface::StaticClass()))
		{
			IUsableActorInterface::Execute_OnActorUsed(LocalActor, this);
		}
	}
}

AActor* AAdventureGamePlayerController::GetUsableActor()
{
	FVector CamLocation = CharacterReference->FollowCamera->GetComponentLocation();
	FRotator CamRotation = CharacterReference->FollowCamera->GetComponentRotation();
	float CamDistance = CharacterReference->CameraBoom->TargetArmLength + MaxUseDistance;
	FVector TraceStart = CamLocation;
	FVector TraceEnd = CamLocation + (CamRotation.Vector() * CamDistance);
	FHitResult HitResult;
	TArray<AActor*> ActorsToIgnore;
	ActorsToIgnore.Add(CharacterReference);
	FCollisionQueryParams* TraceParams = new FCollisionQueryParams();
	TraceParams->AddIgnoredActors(ActorsToIgnore);
	GetWorld()->LineTraceSingleByChannel(HitResult, TraceStart, TraceEnd, ECC_Visibility, *TraceParams);
	AActor* LocalActor = HitResult.GetActor();
	if (UKismetSystemLibrary::DoesImplementInterface(LocalActor, UUsableActorInterface::StaticClass()))
	{
		return LocalActor;
	}
	return nullptr;
}

void AAdventureGamePlayerController::GetUsableActorFocus()
{
	AActor* LocalActor = GetUsableActor();
	if (LocalActor != LastUsableActor)
	{
		bIsNewFocus = true;
		if (UKismetSystemLibrary::DoesImplementInterface(LastUsableActor, UUsableActorInterface::StaticClass()))
		{
			IUsableActorInterface::Execute_EndOutlineFocus(LastUsableActor);
			LastUsableActor = nullptr;
			SetInteractText(FText::FromString(""));
			HideInteractText();
		}

	}
	if (LocalActor != nullptr)
	{
		LastUsableActor = LocalActor;
		if (bIsNewFocus)
		{
			if (UKismetSystemLibrary::DoesImplementInterface(LocalActor, UUsableActorInterface::StaticClass()))
			{
				bIsNewFocus = false;
				IUsableActorInterface::Execute_BeginOutlineFocus(LocalActor);
				SetInteractText(IUsableActorInterface::Execute_GetUseActionText(LocalActor));
				ShowInteractText();
			}
		}
	}
	else
	{
		SetInteractText(FText::FromString(""));
		HideInteractText();
	}
	if (LastUsableActor != nullptr)
	{
		if (UKismetSystemLibrary::DoesImplementInterface(LastUsableActor, UUsableActorInterface::StaticClass()))
		{
			if (!IUsableActorInterface::Execute_GetIsActorUsable(LastUsableActor))
			{
				IUsableActorInterface::Execute_EndOutlineFocus(LastUsableActor);
				if (InventoryManagementComponent->CurrentContainer == LastUsableActor)
				{
					InventoryManagementComponent->Server_CloseContainer();
				}
				SetInteractText(FText::FromString(""));
				HideInteractText();
			}
		}

	}

}

void AAdventureGamePlayerController::InitializePlayer()
{
	//initialize player ans setup character reference
	APawn* LocalPawn = GetPawn();
	CharacterReference = Cast<AAdventureGameCharacter>(LocalPawn);

	//server initialize inventory
	PlayerInventoryComponent->DroidCharacter = CharacterReference;

	//Setup References
	InventoryManagementComponent->InitialzeInventoryManager(PlayerInventoryComponent);

	//initialize empty inventory
	InventoryManagementComponent->Server_InitInventory();

	//initialize hud

	bShowMouseCursor = true;
	SetInputMode(FInputModeGameAndUI());
	AInventoryHUD* Hud = Cast<AInventoryHUD>(UGameplayStatics::GetPlayerController(GetWorld(), 0)->GetHUD());
	HudReference = Hud->HudLayoutInstance;
	if (!HudReference)
	{
		UE_LOG(LogTemp, Warning, TEXT("HUD is not valid"));
	}
	if (HudReference)
	{
		InventoryManagementComponent->InitializeInventoryManagerUI(HudReference->Inventory);
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("HUD Reference is not valid"));
	}
	InventoryManagementComponent->Client_LoadInventory();
	Server_SetThirdPerson(!bIsThirdPersonView);
	bIsMovementLocked = false;


}

bool AAdventureGamePlayerController::ServerSethealth(int32 Amount, float Duration)
{
	if (!HasAuthority()) { return false; }
	int32 LocalAmount = Amount;
	float LocalDuration = Duration;
	if (FMath::RoundToInt(Health) == MaxHealth && LocalAmount > 0) { return false; }
	if (bIsPoisoned) { return false; }
	if (LocalDuration > 0)
	{
		bIsPoisoned = LocalAmount < 0;
		if (((RegenDuration - RegenTickCount) * HealthTick) > LocalAmount && !bIsPoisoned)
		{
			return false;
		}
		HealthTick = LocalAmount / LocalDuration;
		RegenDuration = FMath::TruncToInt(LocalDuration);
		RegenTickCount = 0;
		Server_RegenHealth();
		return true;
	}
	Health = FMath::Clamp(FMath::TruncToInt(Health) + LocalAmount, 0, MaxHealth);
	return true;
}

void AAdventureGamePlayerController::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (bIsMovementLocked) { return; }
}

void AAdventureGamePlayerController::OnRep_IsThirdPerson()
{
	SetPlayerViewMode(bIsThirdPersonView);
}

void AAdventureGamePlayerController::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION_NOTIFY(AAdventureGamePlayerController, bIsThirdPersonView, COND_None, REPNOTIFY_Always);
}

void AAdventureGamePlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
	GetWorldTimerManager().ClearAllTimersForObject(this);
}

void AAdventureGamePlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		Subsystem->AddMappingContext(DefaultMappingContext, 0);
	}
	DisableInput(this);
	InitializePlayer();
	EnableInput(this);
	TickTimerDelegate.BindUFunction(this, FName("Client_GetUsableActorFocus"));
	GetWorldTimerManager().SetTimer(TickTimerHandle, TickTimerDelegate, 0.05f, true);

}

void AAdventureGamePlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	// Set up action bindings
	if (UEnhancedInputComponent* EnhancedInputComponent = CastChecked<UEnhancedInputComponent>(InputComponent)) {

		//Jumping
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &AAdventureGamePlayerController::Jump);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &AAdventureGamePlayerController::StopJumping);

		//Moving
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AAdventureGamePlayerController::Move);

		//Sprinting
		EnhancedInputComponent->BindAction(SprintAction, ETriggerEvent::Triggered, this, &AAdventureGamePlayerController::Sprint);

		//Looking
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &AAdventureGamePlayerController::Look);

		//View Change
		EnhancedInputComponent->BindAction(ViewChangeAction, ETriggerEvent::Started, this, &AAdventureGamePlayerController::ViewChange);

		//Interacting
		EnhancedInputComponent->BindAction(UsableAction, ETriggerEvent::Started, this, &AAdventureGamePlayerController::Usable);

		//Inventory
		EnhancedInputComponent->BindAction(OpenCloseInventoryEquipmentAction, ETriggerEvent::Started, this, &AAdventureGamePlayerController::OpenCloseInventoryEquipment);
		EnhancedInputComponent->BindAction(OpenCloseInventoryAction, ETriggerEvent::Started, this, &AAdventureGamePlayerController::OpenCloseInventory);
		EnhancedInputComponent->BindAction(OpenCloseEquipmentAction, ETriggerEvent::Started, this, &AAdventureGamePlayerController::OpenCloseEquipment);

		//Inventory Management
		EnhancedInputComponent->BindAction(SplitItemsAction, ETriggerEvent::Started, this, &AAdventureGamePlayerController::SplitItems);
		EnhancedInputComponent->BindAction(SplitItemsAction, ETriggerEvent::Completed, this, &AAdventureGamePlayerController::StopSplitItems);

		//Hotbar
		EnhancedInputComponent->BindAction(HotbarSlot1Action, ETriggerEvent::Started, this, &AAdventureGamePlayerController::HotbarSlot1);
		EnhancedInputComponent->BindAction(HotbarSlot2Action, ETriggerEvent::Started, this, &AAdventureGamePlayerController::HotbarSlot2);
		EnhancedInputComponent->BindAction(HotbarSlot3Action, ETriggerEvent::Started, this, &AAdventureGamePlayerController::HotbarSlot3);
		EnhancedInputComponent->BindAction(HotbarSlot4Action, ETriggerEvent::Started, this, &AAdventureGamePlayerController::HotbarSlot4);
		EnhancedInputComponent->BindAction(HotbarSlot5Action, ETriggerEvent::Started, this, &AAdventureGamePlayerController::HotbarSlot5);
		EnhancedInputComponent->BindAction(HotbarSlot6Action, ETriggerEvent::Started, this, &AAdventureGamePlayerController::HotbarSlot6);
		EnhancedInputComponent->BindAction(HotbarSlot7Action, ETriggerEvent::Started, this, &AAdventureGamePlayerController::HotbarSlot7);
		EnhancedInputComponent->BindAction(HotbarSlot8Action, ETriggerEvent::Started, this, &AAdventureGamePlayerController::HotbarSlot8);

		//RMB Steer
		EnhancedInputComponent->BindAction(RMBSteerAction, ETriggerEvent::Started, this, &AAdventureGamePlayerController::RMBSteer);
		EnhancedInputComponent->BindAction(RMBSteerAction, ETriggerEvent::Completed, this, &AAdventureGamePlayerController::StopRMBSteer);

		//Debug
		EnhancedInputComponent->BindAction(TestActionIncreaseInventorySizeAction, ETriggerEvent::Started, this, &AAdventureGamePlayerController::IncreaseInventorySize);
		EnhancedInputComponent->BindAction(TestActionDecreaseInventorySizeAction, ETriggerEvent::Started, this, &AAdventureGamePlayerController::DecreaseInventorySize);

	}
}
