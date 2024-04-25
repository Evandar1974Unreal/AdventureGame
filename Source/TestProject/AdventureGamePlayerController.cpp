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
#include "Globals.h"
#include "Blueprint/UserWidget.h"
#include "Kismet/GameplayStatics.h"

#include "MovementInterface.h"


void AAdventureGamePlayerController::UIClearHotbarItem_Implementation(int32 Slot)
{
	InventoryManagementComponent->Client_ClearHotbarSlot(Slot);
}

void AAdventureGamePlayerController::UICloseContainer_Implementation()
{
	InventoryManagementComponent->Client_CloseInventory();
}

void AAdventureGamePlayerController::UICloseEquipment_Implementation()
{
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
	Gold = InventoryManagementComponent->Gold;
	Damage = InventoryManagementComponent->Damage;
	Armour = InventoryManagementComponent->Armour;
	Strength = InventoryManagementComponent->Strength;
	Dexterity = InventoryManagementComponent->Dexterity;
	Inteligence = InventoryManagementComponent->Intelligence;
	InventorySize = InventoryManagementComponent->InventorySize;
}

void AAdventureGamePlayerController::UIGetToolTipInfo_Implementation(FName ItemID, F_InventoryItem& InventoryItem)
{
	InventoryItem = *ItemList->FindRow<F_InventoryItem>(ItemID, "");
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

AAdventureGamePlayerController::AAdventureGamePlayerController()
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

void AAdventureGamePlayerController::InputAxisForward(float AxisValue)
{
	if (bIsMovementLocked) { return; }
	if (CharacterReference->IsValidLowLevel())
	{
		FRotator rot = GetControlRotation();
		FRotator rot2(0, rot.Yaw, 0);
		FVector forward = FRotationMatrix(rot2).GetUnitAxis(EAxis::X);
		CharacterReference->AddMovementInput(forward, AxisValue);
		if (AxisValue != 0 && InventoryManagementComponent->bContainerOpen)
		{
			InventoryManagementComponent->Server_CloseContainer();
		}
	}
}

void AAdventureGamePlayerController::InputAxisRight(float AxisValue)
{
	if (bIsMovementLocked) { return; }
	if (CharacterReference->IsValidLowLevel())
	{
		FRotator rot = GetControlRotation();
		FRotator rot2(0, rot.Yaw, 0);
		FVector right = FRotationMatrix(rot2).GetUnitAxis(EAxis::Y);
		CharacterReference->AddMovementInput(right, AxisValue);
		if (AxisValue != 0 && InventoryManagementComponent->bContainerOpen)
		{
			InventoryManagementComponent->Server_CloseContainer();
		}
	}
}

void AAdventureGamePlayerController::InputAxisTurn(float AxisValue)
{
	if (!CharacterReference->IsValidLowLevel()) { return; }
	if (!bIsRightMouseButtonDown) { return; }
	CharacterReference->AddControllerYawInput(AxisValue);

}

void AAdventureGamePlayerController::InputAxisLookUp(float AxisValue)
{
	if (!CharacterReference->IsValidLowLevel()) { return; }
	if (!bIsRightMouseButtonDown) { return; }
	CharacterReference->AddControllerPitchInput(AxisValue);
}

void AAdventureGamePlayerController::InputActionJump()
{
	if (bIsMovementLocked) { return; }
	if (CharacterReference->IsValidLowLevel())
	{
		//CharacterReference->Jump();
	}
}

void AAdventureGamePlayerController::InputActionStopJump()
{
	if (bIsMovementLocked) { return; }
	if (CharacterReference->IsValidLowLevel())
	{
		//CharacterReference->StopJumping();
	}
}

void AAdventureGamePlayerController::InputActionSprint()
{

}

void AAdventureGamePlayerController::InputActionOpenCloseInventoryEquipment()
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

void AAdventureGamePlayerController::InputActionOpenCloseInventory()
{
	if (InventoryManagementComponent->bInventoryOpen)
	{
		InventoryManagementComponent->Client_CloseInventory();
		return;
	}
	InventoryManagementComponent->Client_OpenInventory();
}

void AAdventureGamePlayerController::InputActionOpenCloseEquipment()
{
	if (InventoryManagementComponent->bEquipmentOpen)
	{
		InventoryManagementComponent->Client_CloseEquipment();
		return;
	}
	InventoryManagementComponent->Client_OpenEquipment();
}

void AAdventureGamePlayerController::InputActionUsable()
{
	Server_OnActorUsed();
}

void AAdventureGamePlayerController::InputActionViewChange()
{
	Server_SetThirdPerson(!bIsThirdPersonView);
}

void AAdventureGamePlayerController::InputActionSplitItems()
{
	bIsShiftKeyDown = true;
}

void AAdventureGamePlayerController::InputActionStopSplitItems()
{
	bIsShiftKeyDown = false;
}

void AAdventureGamePlayerController::InputActionHotbarSlot1()
{
	InventoryManagementComponent->Client_UseHotbarSlot(0);
}

void AAdventureGamePlayerController::InputActionHotbarSlot2()
{
	InventoryManagementComponent->Client_UseHotbarSlot(1);
}

void AAdventureGamePlayerController::InputActionHotbarSlot3()
{
	InventoryManagementComponent->Client_UseHotbarSlot(2);
}

void AAdventureGamePlayerController::InputActionHotbarSlot4()
{
	InventoryManagementComponent->Client_UseHotbarSlot(3);
}

void AAdventureGamePlayerController::InputActionHotbarSlot5()
{
	InventoryManagementComponent->Client_UseHotbarSlot(4);
}

void AAdventureGamePlayerController::InputActionHotbarSlot6()
{
	InventoryManagementComponent->Client_UseHotbarSlot(5);
}

void AAdventureGamePlayerController::InputActionHotbarSlot7()
{
	InventoryManagementComponent->Client_UseHotbarSlot(6);
}

void AAdventureGamePlayerController::InputActionHotbarSlot8()
{
	InventoryManagementComponent->Client_UseHotbarSlot(7);
}

void AAdventureGamePlayerController::IputActionRMBSteer()
{
	bIsRightMouseButtonDown = true;
}

void AAdventureGamePlayerController::InputActionStopRMBSteer()
{
	bIsRightMouseButtonDown = false;
}

void AAdventureGamePlayerController::TestActionIncreaseInventorySize()
{
	InventoryManagementComponent->Server_IncreaseInventorySize(1);
}

void AAdventureGamePlayerController::TestActionDecreaseInventorySize()
{
	InventoryManagementComponent->Server_DecreaseInventorySize(1);
}

//void AAdventureGamePlayerController::SetupInputComponent()
//{
//	
//	
//	Super::SetupInputComponent();
//
//	InputComponent->BindAction("OpenCloseInventoryEquipment", IE_Pressed, this, &AAdventureGamePlayerController::InputActionOpenCloseInventoryEquipment);
//	InputComponent->BindAction("OpenCloseInventory", IE_Pressed, this, &AAdventureGamePlayerController::InputActionOpenCloseInventory);
//	InputComponent->BindAction("OpenCloseEquipment", IE_Pressed, this, &AAdventureGamePlayerController::InputActionOpenCloseEquipment);
//	InputComponent->BindAction("Usable", IE_Pressed, this, &AAdventureGamePlayerController::InputActionUsable);
//	InputComponent->BindAction("ViewChange", IE_Pressed, this, &AAdventureGamePlayerController::InputActionViewChange);
//	InputComponent->BindAction("SplitItems", IE_Pressed, this, &AAdventureGamePlayerController::InputActionSplitItems);
//	InputComponent->BindAction("SplitItems", IE_Released, this, &AAdventureGamePlayerController::InputActionStopSplitItems);
//	InputComponent->BindAction("HotbarSlot1", IE_Pressed, this, &AAdventureGamePlayerController::InputActionHotbarSlot1);
//	InputComponent->BindAction("HotbarSlot2", IE_Pressed, this, &AAdventureGamePlayerController::InputActionHotbarSlot2);
//	InputComponent->BindAction("HotbarSlot3", IE_Pressed, this, &AAdventureGamePlayerController::InputActionHotbarSlot3);
//	InputComponent->BindAction("HotbarSlot4", IE_Pressed, this, &AAdventureGamePlayerController::InputActionHotbarSlot4);
//	InputComponent->BindAction("HotbarSlot5", IE_Pressed, this, &AAdventureGamePlayerController::InputActionHotbarSlot5);
//	InputComponent->BindAction("HotbarSlot6", IE_Pressed, this, &AAdventureGamePlayerController::InputActionHotbarSlot6);
//	InputComponent->BindAction("HotbarSlot7", IE_Pressed, this, &AAdventureGamePlayerController::InputActionHotbarSlot7);
//	InputComponent->BindAction("HotbarSlot8", IE_Pressed, this, &AAdventureGamePlayerController::InputActionHotbarSlot8);
//	InputComponent->BindAction("RMBSteer", IE_Pressed, this, &AAdventureGamePlayerController::IputActionRMBSteer);
//	InputComponent->BindAction("RMBSteer", IE_Released, this, &AAdventureGamePlayerController::InputActionStopRMBSteer);
//	InputComponent->BindAction("IncreaseInventorySize", IE_Pressed, this, &AAdventureGamePlayerController::TestActionIncreaseInventorySize);
//	InputComponent->BindAction("DecreaseInventorySize", IE_Pressed, this, &AAdventureGamePlayerController::TestActionDecreaseInventorySize);
//	InputComponent->BindAxis("Forward", this, &AAdventureGamePlayerController::InputAxisForward);
//	InputComponent->BindAxis("Right", this, &AAdventureGamePlayerController::InputAxisRight);
//	InputComponent->BindAxis("Turn", this, &AAdventureGamePlayerController::InputAxisTurn);
//	InputComponent->BindAxis("LookUp", this, &AAdventureGamePlayerController::InputAxisLookUp);
//	InputComponent->BindAction("Jump", IE_Pressed, this, &AAdventureGamePlayerController::InputActionJump);
//	InputComponent->BindAction("Jump", IE_Released, this, &AAdventureGamePlayerController::InputActionStopJump);
//
//}

void AAdventureGamePlayerController::Client_GetUsableActorFocus_Implementation()
{
	AActor* usableActor = GetUsableActor();
	if (usableActor != LastUsableActor)
	{
		bIsNewFocus = true;
		if (LastUsableActor->IsValidLowLevel())
		{
			IUsableActorInterface* usableActorInterface = Cast<IUsableActorInterface>(LastUsableActor);
			usableActorInterface->EndOutlineFocus();
			LastUsableActor = nullptr;
			SetInteractText("");
			HideInteractText();
		}

	}
	if (usableActor->IsValidLowLevel())
	{
		LastUsableActor = usableActor;
		if (bIsNewFocus)
		{
			IUsableActorInterface* usableActorInterface = Cast<IUsableActorInterface>(usableActor);
			usableActorInterface->BeginOutlineFocus();
			bIsNewFocus = false;
			SetInteractText(usableActorInterface->GetUseActionText());
			ShowInteractText();
		}
	}
	else
	{
		SetInteractText("");
		HideInteractText();

	}
	if (LastUsableActor->IsValidLowLevel())
	{
		IUsableActorInterface* usableActorInterface = Cast<IUsableActorInterface>(LastUsableActor);
		if (!usableActorInterface->GetIsActorUsable())
		{
			usableActorInterface->EndOutlineFocus();
			if (InventoryManagementComponent->CurrentContainer == LastUsableActor)
			{
				InventoryManagementComponent->Server_CloseContainer();
			}
			SetInteractText("");
			HideInteractText();
			return;
		}
	}
}

void AAdventureGamePlayerController::Server_OnActorUsed_Implementation()
{
	if (!HasAuthority()) { return; }
	{
		AActor* usableActor = GetUsableActor();
		if (usableActor->IsValidLowLevel())
		{
			IUsableActorInterface* usableActorInterface = Cast<IUsableActorInterface>(usableActor);
			usableActorInterface->OnActorUsed(this);
		}
	}
}

void AAdventureGamePlayerController::Server_SetThirdPerson_Implementation(bool bIsThirdPerson)
{
	bIsThirdPersonView = bIsThirdPerson;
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

void AAdventureGamePlayerController::SetInteractText(FString Text)
{
	HudReference->InteractiveText->Message = Text;
}

FString AAdventureGamePlayerController::GetActorActionText(AUsableActor* UsableActor)
{
	FString ReturnText = UsableActor->Action + " " + UsableActor->Name;

	return ReturnText;
}

void AAdventureGamePlayerController::ShowInteractText()
{
	if (HudReference->InteractiveText->Message.IsEmpty()) { HudReference->InteractiveText->SetVisibility(ESlateVisibility::HitTestInvisible); return; }
}

void AAdventureGamePlayerController::HideInteractText()
{
	HudReference->InteractiveText->SetVisibility(ESlateVisibility::Hidden);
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
		PlayerInventoryComponent->LoadInventoryItems(LocalInventoryItems, InventoryManagementComponent->InventorySize);
		return;
	}
	InventoryManagementComponent->Server_InitInventory();
}

void AAdventureGamePlayerController::OnActorUsed()
{
	if (!HasAuthority()) { return; }
	AActor* LocalActor = GetUsableActor();
	if (LocalActor->IsValidLowLevel())
	{
		IUsableActorInterface* LocalInterface = Cast<IUsableActorInterface>(LocalActor);
		if (LocalInterface)
		{
			LocalInterface->OnActorUsed(this);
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
	IUsableActorInterface* LocalInterface = Cast<IUsableActorInterface>(LocalActor);
	if (LocalInterface)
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
		IUsableActorInterface* LocalInterface = Cast<IUsableActorInterface>(LastUsableActor);
		if (LocalInterface)
		{
			LocalInterface->EndOutlineFocus();
			LastUsableActor = nullptr;
			SetInteractText("");
			HideInteractText();
		}

	}
	if (LocalActor->IsValidLowLevel())
	{
		LastUsableActor = LocalActor;
		if (bIsNewFocus)
		{
			IUsableActorInterface* LocalInterface = Cast<IUsableActorInterface>(LocalActor);
			if (LocalInterface)
			{
				bIsNewFocus = false;
				LocalInterface->BeginOutlineFocus();
				SetInteractText(LocalInterface->GetUseActionText());
				ShowInteractText();
			}

		}
	}
	else
	{
		SetInteractText("");
		HideInteractText();
	}
	if (LastUsableActor->IsValidLowLevel())
	{
		IUsableActorInterface* LocalInterface = Cast<IUsableActorInterface>(LastUsableActor);
		if (!LocalInterface->GetIsActorUsable())
		{
			LocalInterface->EndOutlineFocus();
			if (InventoryManagementComponent->CurrentContainer == LastUsableActor)
			{
				InventoryManagementComponent->Server_CloseContainer();
			}
			SetInteractText("");
			HideInteractText();

		}
	}

}

void AAdventureGamePlayerController::InitializePlayer()
{
	APawn* LocalPawn = GetPawn();
	CharacterReference = Cast<AAdventureGameCharacter>(LocalPawn);
	PlayerInventoryComponent->DroidCharacter = CharacterReference;

	InventoryManagementComponent->InitialzeInventoryManager(PlayerInventoryComponent);
	InventoryManagementComponent->Server_InitInventory();
	
	AInventoryHUD* Hud = Cast<AInventoryHUD>(GetHUD());
	HudReference = Hud->HudLayout;
	bShowMouseCursor = true;
	SetInputMode(FInputModeGameAndUI());

	if (HudReference->IsValidLowLevel())
	{
		InventoryManagementComponent->InitializeInventoryManagerUI(HudReference->Inventory);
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
	if (IsLocalController())
	{
		GetWorldTimerManager().SetTimer(TickTimerHandle, this, &AAdventureGamePlayerController::Client_GetUsableActorFocus, 0.05f);
		//PlayerInventoryComponent->DroidCharacter = CharacterReference;
	}
}

void AAdventureGamePlayerController::OnRep_IsThirdPerson()
{
	SetPlayerViewMode(bIsThirdPersonView);
}

void AAdventureGamePlayerController::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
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
}

void AAdventureGamePlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	// Set up action bindings
	if (UEnhancedInputComponent* EnhancedInputComponent = CastChecked<UEnhancedInputComponent>(InputComponent)) {

		//Jumping
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Triggered, this, &AAdventureGamePlayerController::Jump);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &AAdventureGamePlayerController::StopJumping);

		//Moving
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AAdventureGamePlayerController::Move);

		//Looking
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &AAdventureGamePlayerController::Look);
	}
}
