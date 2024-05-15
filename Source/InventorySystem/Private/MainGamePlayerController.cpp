// Fill out your copyright notice in the Description page of Project Settings.
#include "MainGamePlayerController.h"
#include "BaseUsableActor.h"
#include "MainGameCharacter.h"
#include "CharacterInventoryComponent.h"
#include "BaseInventoryManagementComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Kismet/KismetSystemLibrary.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "StartingEquipment.h"
#include "ItemisationList.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "TimerManager.h"
#include "MainInventoryHUD.h"
#include "InventoryLayoutWidget.h"
#include "InteractiveTextWidget.h"
#include "CharacterInfoFrame.h"
#include "HudLayoutWidget.h"
#include "GlobalValues.h"
#include "Blueprint/UserWidget.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h" 

#include "PlayerMovementInterface.h"


void AMainGamePlayerController::UIClearHotbarItem_Implementation(int32 Slot)
{
	InventoryManagementComponent->Client_ClearHotbarSlot(Slot);
}

void AMainGamePlayerController::UICloseContainer_Implementation()
{
	InventoryManagementComponent->Client_CloseContainer();
}

void AMainGamePlayerController::UICloseEquipment_Implementation()
{
	UE_LOG(LogTemp, Warning, TEXT("UICloseEquipment_Implementation"));
	InventoryManagementComponent->Client_CloseEquipment();
}

void AMainGamePlayerController::UICloseInventory_Implementation()
{
	InventoryManagementComponent->Client_CloseInventory();
}

void AMainGamePlayerController::UIDepositContainerItem_Implementation(int32 FromSlot, int32 ToSlot)
{
	InventoryManagementComponent->Server_DepositContainerItem(FromSlot, ToSlot);
}

void AMainGamePlayerController::UIDropInventoryItem_Implementation(int32 Slot)
{
	InventoryManagementComponent->Server_DropItemFromInventory(Slot);
}

void AMainGamePlayerController::UIEquipFromContainer_Implementation(int32 FromSlot, int32 ToSlot)
{
	InventoryManagementComponent->Server_EquipFromContainer(FromSlot, ToSlot);
}

void AMainGamePlayerController::UIEquipInventoryItem_Implementation(int32 FromSlot, int32 ToSlot)
{
	InventoryManagementComponent->Server_EquipFromInventory(FromSlot, ToSlot);
}

void AMainGamePlayerController::UIGetIsShiftKeyDown_Implementation(bool& IsShiftKeyDown)
{
	IsShiftKeyDown = bIsShiftKeyDown;
}

void AMainGamePlayerController::UIGetPlayerStats_Implementation(int32& Gold, int32& Damage, int32& Armour, int32& Strength, int32& Dexterity, int32& Inteligence, int32& InventorySize)
{
	Gold = InventoryManagementComponent->Curency;
	Damage = InventoryManagementComponent->Damage;
	Armour = InventoryManagementComponent->Armour;
	Strength = InventoryManagementComponent->Strength;
	Dexterity = InventoryManagementComponent->Dexterity;
	Inteligence = InventoryManagementComponent->Intelligence;
	InventorySize = InventoryManagementComponent->InventoryCapacity;
}

void AMainGamePlayerController::UIGetToolTipInfo_Implementation(FName ItemID, F_InventoryItem& InventoryItem)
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

void AMainGamePlayerController::UIMoveContainerItem_Implementation(int32 FromSlot, int32 ToSlot)
{
	InventoryManagementComponent->Server_MoveContainerItem(FromSlot, ToSlot);
}

void AMainGamePlayerController::UIMoveHotbarItem_Implementation(int32 FromSlot, int32 ToSlot, bool bIsDraggedFromInventory, bool bIsDraggedFromHotbar)
{
	InventoryManagementComponent->Client_MoveHotbarSlotItem(FromSlot, ToSlot, bIsDraggedFromInventory, bIsDraggedFromHotbar);
}

void AMainGamePlayerController::UIMoveInventoryItem_Implementation(int32 FromSlot, int32 ToSlot)
{
	InventoryManagementComponent->Server_MoveInventoryItem(FromSlot, ToSlot);
}

void AMainGamePlayerController::UISetIsMouseOverUI_Implementation(bool IsMouseOverUI)
{
	bIsMouseOverUI = IsMouseOverUI;
}

void AMainGamePlayerController::UISplitContainerItem_Implementation(int32 FromSlot, int32 ToSlot, int32 Amount)
{
	InventoryManagementComponent->Server_SplitContainerItem(FromSlot, ToSlot, Amount);
}

void AMainGamePlayerController::UISplitInventoryItem_Implementation(int32 FromSlot, int32 ToSlot, int32 Amount)
{
	InventoryManagementComponent->Server_SplitInventoryItem(FromSlot, ToSlot, Amount);
}

void AMainGamePlayerController::UISplitItemFromContainer_Implementation(int32 FromSlot, int32 ToSlot, int32 Amount)
{
	InventoryManagementComponent->Server_SplitItemFromContainer(FromSlot, ToSlot, Amount);
}

void AMainGamePlayerController::UISplitItemFromInventory_Implementation(int32 FromSlot, int32 ToSlot, int32 Amount)
{
	InventoryManagementComponent->Server_SplitItemFromInventory(FromSlot, ToSlot, Amount);
}

void AMainGamePlayerController::UITakeContainerItem_Implementation(int32 FromSlot, int32 ToSlot)
{
	InventoryManagementComponent->Server_TakeContainerItem(FromSlot, ToSlot);
}

void AMainGamePlayerController::UIUnEquipToContainer_Implementation(int32 FromSlot, int32 ToSlot)
{
	InventoryManagementComponent->Server_UnequipToContainer(FromSlot, ToSlot);
}

void AMainGamePlayerController::UIUnequipInventoryItem_Implementation(int32 FromSlot, int32 ToSlot)
{
	InventoryManagementComponent->Server_UnequipToInventory(FromSlot, ToSlot);
}

void AMainGamePlayerController::UIUseContainerItem_Implementation(int32 Slot)
{
	InventoryManagementComponent->Server_UseContainerItem(Slot);
}

void AMainGamePlayerController::UIUseInventoryItem_Implementation(int32 Slot)
{
	InventoryManagementComponent->Server_UseInventoryItem(Slot);
}

AMainGamePlayerController::AMainGamePlayerController(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	CharacterInventoryComponent = CreateDefaultSubobject<UCharacterInventoryComponent>(TEXT("CharacterInventoryComponent"));
	InventoryManagementComponent = CreateDefaultSubobject<UBaseInventoryManagementComponent>(TEXT("InventoryManagementComponent"));
}

void AMainGamePlayerController::Move(const FInputActionValue& Value)
{
	APawn* pawn = GetPawn();
	if (UKismetSystemLibrary::DoesImplementInterface(pawn, UPlayerMovementInterface::StaticClass())) {
		IPlayerMovementInterface::Execute_Move(pawn, Value);
	}
}

void AMainGamePlayerController::Look(const FInputActionValue& Value)
{
	APawn* pawn = GetPawn();
	if (UKismetSystemLibrary::DoesImplementInterface(pawn, UPlayerMovementInterface::StaticClass())) {
		IPlayerMovementInterface::Execute_Look(pawn, Value);
	}
}

void AMainGamePlayerController::Jump()
{
	APawn* pawn = GetPawn();
	if (UKismetSystemLibrary::DoesImplementInterface(pawn, UPlayerMovementInterface::StaticClass())) {
		IPlayerMovementInterface::Execute_Jump(pawn);
	}
}

void AMainGamePlayerController::StopJumping()
{
	APawn* pawn = GetPawn();
	if (UKismetSystemLibrary::DoesImplementInterface(pawn, UPlayerMovementInterface::StaticClass())) {
		IPlayerMovementInterface::Execute_StopJumping(pawn);
	}
}


void AMainGamePlayerController::Sprint()
{

}

void AMainGamePlayerController::OpenCloseInventoryEquipment()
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

void AMainGamePlayerController::OpenCloseInventory()
{
	if (InventoryManagementComponent->bInventoryOpen)
	{
		InventoryManagementComponent->Client_CloseInventory();
		return;
	}
	InventoryManagementComponent->Client_OpenInventory();
}

void AMainGamePlayerController::OpenCloseEquipment()
{
	if (InventoryManagementComponent->bEquipmentOpen)
	{
		InventoryManagementComponent->Client_CloseEquipment();
		return;
	}
	InventoryManagementComponent->Client_OpenEquipment();
}

void AMainGamePlayerController::Usable()
{
	Server_OnActorUsed();
}

void AMainGamePlayerController::ViewChange()
{
	Server_SetThirdPerson(!bIsThirdPersonView);
}

void AMainGamePlayerController::SplitItems()
{
	bIsShiftKeyDown = true;
}

void AMainGamePlayerController::StopSplitItems()
{
	bIsShiftKeyDown = false;
}

void AMainGamePlayerController::HotbarSlot1()
{
	InventoryManagementComponent->Client_UseHotbarSlot(0);
}

void AMainGamePlayerController::HotbarSlot2()
{
	InventoryManagementComponent->Client_UseHotbarSlot(1);
}

void AMainGamePlayerController::HotbarSlot3()
{
	InventoryManagementComponent->Client_UseHotbarSlot(2);
}

void AMainGamePlayerController::HotbarSlot4()
{
	InventoryManagementComponent->Client_UseHotbarSlot(3);
}

void AMainGamePlayerController::HotbarSlot5()
{
	InventoryManagementComponent->Client_UseHotbarSlot(4);
}

void AMainGamePlayerController::HotbarSlot6()
{
	InventoryManagementComponent->Client_UseHotbarSlot(5);
}

void AMainGamePlayerController::HotbarSlot7()
{
	InventoryManagementComponent->Client_UseHotbarSlot(6);
}

void AMainGamePlayerController::HotbarSlot8()
{
	InventoryManagementComponent->Client_UseHotbarSlot(7);
}

void AMainGamePlayerController::RMBSteer()
{
	bIsRightMouseButtonDown = true;
}

void AMainGamePlayerController::StopRMBSteer()
{
	bIsRightMouseButtonDown = false;
}

void AMainGamePlayerController::IncreaseInventorySize()
{
	InventoryManagementComponent->Server_IncreaseInventorySize(1);
}

void AMainGamePlayerController::DecreaseInventorySize()
{
	InventoryManagementComponent->Server_DecreaseInventorySize(1);
}


void AMainGamePlayerController::Client_GetUsableActorFocus_Implementation()
{
	AActor* usableActor = GetUsableActor();
	if (usableActor != LastUsableActor)
	{
		bIsNewFocus = true;
		if (LastUsableActor != nullptr)
		{
			if (UKismetSystemLibrary::DoesImplementInterface(LastUsableActor, UUsableInterface::StaticClass()))
			{
				IUsableInterface::Execute_EndOutlineFocus(LastUsableActor);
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

			if (UKismetSystemLibrary::DoesImplementInterface(LastUsableActor, UUsableInterface::StaticClass()))
			{
				IUsableInterface::Execute_BeginOutlineFocus(LastUsableActor);
				bIsNewFocus = false;
				SetInteractText(IUsableInterface::Execute_GetUseActionText(LastUsableActor));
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
		if (UKismetSystemLibrary::DoesImplementInterface(LastUsableActor, UUsableInterface::StaticClass()))
		{
			if (!IUsableInterface::Execute_GetIsActorUsable(LastUsableActor))
			{
				IUsableInterface::Execute_EndOutlineFocus(LastUsableActor);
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

void AMainGamePlayerController::Server_OnActorUsed_Implementation()
{
	if (!HasAuthority()) { return; }
	{
		AActor* usableActor = GetUsableActor();
		if (usableActor != nullptr)
		{
			if (UKismetSystemLibrary::DoesImplementInterface(usableActor, UUsableInterface::StaticClass()))
			{
				IUsableInterface::Execute_OnActorUsed(usableActor, this);
			}
		}
	}
}

void AMainGamePlayerController::Server_SetThirdPerson_Implementation(bool bIsThirdPerson)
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

void AMainGamePlayerController::Server_StopRegenHealth_Implementation()
{
	GetWorldTimerManager().ClearTimer(RegenHealthTimerHandle);
	RegenHealthTimerHandle.Invalidate();
}

void AMainGamePlayerController::Server_StartRegenHealth_Implementation()
{
	if (RegenTickCount >= RegenDuration) { Server_StopRegenHealth(); return; }
	FMath::Clamp(Health + HealthTick, 0, MaxHealth);
	RegenTickCount++;
}

void AMainGamePlayerController::Server_RegenHealth_Implementation()
{
	GetWorldTimerManager().SetTimer(RegenHealthTimerHandle, this, &AMainGamePlayerController::Server_StartRegenHealth, 1.0f, true);
}

void AMainGamePlayerController::SetPlayerViewMode(bool bIsThirdPerson)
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

void AMainGamePlayerController::SetInteractText(FText Text)
{

	HudReference->InteractiveText->Message = Text;
}

FText AMainGamePlayerController::GetActorActionText(ABaseUsableActor* UsableActor)
{
	FText NewText = FText::FromString(FString::Printf(TEXT("%s %s"), *UsableActor->Action.ToString(), *FText::FromName(UsableActor->ActorName).ToString()));
	return NewText;
}

void AMainGamePlayerController::ShowInteractText()
{
	if (HudReference->InteractiveText->Message.IsEmpty())
	{
		return;
	}
	HudReference->InteractiveText->TextVisibility = ESlateVisibility::SelfHitTestInvisible;
}

void AMainGamePlayerController::HideInteractText()
{
	HudReference->InteractiveText->TextVisibility = ESlateVisibility::Hidden;
}

void AMainGamePlayerController::ServerLoadPlayerItems()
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
					InventoryManagementComponent->TryToAddItemToInventory(*LocalItem, CharacterInventoryComponent, bSuccess, OutItem);
				}
				else
				{
					LocalInventoryItems.Add(*LocalItem);
				}
			}
		}
		CharacterInventoryComponent->LoadInventoryItems(LocalInventoryItems, InventoryManagementComponent->InventoryCapacity);
		return;
	}
	InventoryManagementComponent->Server_InitInventory();
}

void AMainGamePlayerController::OnActorUsed()
{
	if (!HasAuthority()) { return; }
	AActor* LocalActor = GetUsableActor();
	if (LocalActor != nullptr)
	{
		if (UKismetSystemLibrary::DoesImplementInterface(LocalActor, UUsableInterface::StaticClass()))
		{
			IUsableInterface::Execute_OnActorUsed(LocalActor, this);
		}
	}
}

AActor* AMainGamePlayerController::GetUsableActor()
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
	if (UKismetSystemLibrary::DoesImplementInterface(LocalActor, UUsableInterface::StaticClass()))
	{
		return LocalActor;
	}
	return nullptr;
}

void AMainGamePlayerController::GetUsableActorFocus()
{
	AActor* LocalActor = GetUsableActor();
	if (LocalActor != LastUsableActor)
	{
		bIsNewFocus = true;
		if (UKismetSystemLibrary::DoesImplementInterface(LastUsableActor, UUsableInterface::StaticClass()))
		{
			IUsableInterface::Execute_EndOutlineFocus(LastUsableActor);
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
			if (UKismetSystemLibrary::DoesImplementInterface(LocalActor, UUsableInterface::StaticClass()))
			{
				bIsNewFocus = false;
				IUsableInterface::Execute_BeginOutlineFocus(LocalActor);
				SetInteractText(IUsableInterface::Execute_GetUseActionText(LocalActor));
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
		if (UKismetSystemLibrary::DoesImplementInterface(LastUsableActor, UUsableInterface::StaticClass()))
		{
			if (!IUsableInterface::Execute_GetIsActorUsable(LastUsableActor))
			{
				IUsableInterface::Execute_EndOutlineFocus(LastUsableActor);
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

void AMainGamePlayerController::InitializePlayer()
{
	//initialize player ans setup character reference
	APawn* LocalPawn = GetPawn();
	CharacterReference = Cast<AMainGameCharacter>(LocalPawn);
	if(!CharacterReference)
	{
		UE_LOG(LogTemp, Warning, TEXT("Character Reference is not valid"));
		return;
	}
	//server initialize inventory
	CharacterInventoryComponent->DroidCharacter = CharacterReference;

	//Setup References
	InventoryManagementComponent->InitialzeInventoryManager(CharacterInventoryComponent);

	//initialize empty inventory
	InventoryManagementComponent->Server_InitInventory();

	//initialize hud

	bShowMouseCursor = true;
	SetInputMode(FInputModeGameAndUI());
	AMainInventoryHUD* Hud = Cast<AMainInventoryHUD>(UGameplayStatics::GetPlayerController(GetWorld(), 0)->GetHUD());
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

bool AMainGamePlayerController::ServerSethealth(int32 Amount, float Duration)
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

void AMainGamePlayerController::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (bIsMovementLocked) { return; }
}

void AMainGamePlayerController::OnRep_IsThirdPerson()
{
	SetPlayerViewMode(bIsThirdPersonView);
}

void AMainGamePlayerController::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION_NOTIFY(AMainGamePlayerController, bIsThirdPersonView, COND_None, REPNOTIFY_Always);
}

void AMainGamePlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
	GetWorldTimerManager().ClearAllTimersForObject(this);
}

void AMainGamePlayerController::BeginPlay()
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

void AMainGamePlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	// Set up action bindings
	if (UEnhancedInputComponent* EnhancedInputComponent = CastChecked<UEnhancedInputComponent>(InputComponent)) {

		//Jumping
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &AMainGamePlayerController::Jump);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &AMainGamePlayerController::StopJumping);

		//Moving
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AMainGamePlayerController::Move);

		//Sprinting
		EnhancedInputComponent->BindAction(SprintAction, ETriggerEvent::Triggered, this, &AMainGamePlayerController::Sprint);

		//Looking
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &AMainGamePlayerController::Look);

		//View Change
		EnhancedInputComponent->BindAction(ViewChangeAction, ETriggerEvent::Started, this, &AMainGamePlayerController::ViewChange);

		//Interacting
		EnhancedInputComponent->BindAction(UsableAction, ETriggerEvent::Started, this, &AMainGamePlayerController::Usable);

		//Inventory
		EnhancedInputComponent->BindAction(OpenCloseInventoryEquipmentAction, ETriggerEvent::Started, this, &AMainGamePlayerController::OpenCloseInventoryEquipment);
		EnhancedInputComponent->BindAction(OpenCloseInventoryAction, ETriggerEvent::Started, this, &AMainGamePlayerController::OpenCloseInventory);
		EnhancedInputComponent->BindAction(OpenCloseEquipmentAction, ETriggerEvent::Started, this, &AMainGamePlayerController::OpenCloseEquipment);

		//Inventory Management
		EnhancedInputComponent->BindAction(SplitItemsAction, ETriggerEvent::Started, this, &AMainGamePlayerController::SplitItems);
		EnhancedInputComponent->BindAction(SplitItemsAction, ETriggerEvent::Completed, this, &AMainGamePlayerController::StopSplitItems);

		//Hotbar
		EnhancedInputComponent->BindAction(HotbarSlot1Action, ETriggerEvent::Started, this, &AMainGamePlayerController::HotbarSlot1);
		EnhancedInputComponent->BindAction(HotbarSlot2Action, ETriggerEvent::Started, this, &AMainGamePlayerController::HotbarSlot2);
		EnhancedInputComponent->BindAction(HotbarSlot3Action, ETriggerEvent::Started, this, &AMainGamePlayerController::HotbarSlot3);
		EnhancedInputComponent->BindAction(HotbarSlot4Action, ETriggerEvent::Started, this, &AMainGamePlayerController::HotbarSlot4);
		EnhancedInputComponent->BindAction(HotbarSlot5Action, ETriggerEvent::Started, this, &AMainGamePlayerController::HotbarSlot5);
		EnhancedInputComponent->BindAction(HotbarSlot6Action, ETriggerEvent::Started, this, &AMainGamePlayerController::HotbarSlot6);
		EnhancedInputComponent->BindAction(HotbarSlot7Action, ETriggerEvent::Started, this, &AMainGamePlayerController::HotbarSlot7);
		EnhancedInputComponent->BindAction(HotbarSlot8Action, ETriggerEvent::Started, this, &AMainGamePlayerController::HotbarSlot8);

		//RMB Steer
		EnhancedInputComponent->BindAction(RMBSteerAction, ETriggerEvent::Started, this, &AMainGamePlayerController::RMBSteer);
		EnhancedInputComponent->BindAction(RMBSteerAction, ETriggerEvent::Completed, this, &AMainGamePlayerController::StopRMBSteer);

		//Debug
		EnhancedInputComponent->BindAction(TestActionIncreaseInventorySizeAction, ETriggerEvent::Started, this, &AMainGamePlayerController::IncreaseInventorySize);
		EnhancedInputComponent->BindAction(TestActionDecreaseInventorySizeAction, ETriggerEvent::Started, this, &AMainGamePlayerController::DecreaseInventorySize);

	}
}
