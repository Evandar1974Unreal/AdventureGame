// Fill out your copyright notice in the Description page of Project Settings.
#include "AdventureGamePlayerController.h"
#include "UsableActor.h"
#include "AdventureGameCharacter.h"
#include "EquipmentInventoryComponent.h"
#include "InventoryHUD.h"
#include "HudLayout.h"
#include "Blueprint/UserWidget.h"
#include "Kismet/GameplayStatics.h"


void AAdventureGamePlayerController::UIClearHotbarItem_Implementation(int32 Slot)
{
	throw std::logic_error("The method or operation is not implemented.");
}

void AAdventureGamePlayerController::UICloseContainer_Implementation()
{
	throw std::logic_error("The method or operation is not implemented.");
}

void AAdventureGamePlayerController::UICloseEquipment_Implementation()
{
	throw std::logic_error("The method or operation is not implemented.");
}

void AAdventureGamePlayerController::UICloseInventory_Implementation()
{
	throw std::logic_error("The method or operation is not implemented.");
}

void AAdventureGamePlayerController::UIDepositContainerItem_Implementation(int32 FromSlot, int32 ToSlot)
{
	throw std::logic_error("The method or operation is not implemented.");
}

void AAdventureGamePlayerController::UIDropInventoryItem_Implementation(int32 Slot)
{
	throw std::logic_error("The method or operation is not implemented.");
}

void AAdventureGamePlayerController::UIEquipFromContainer_Implementation(int32 FromSlot, int32 ToSlot)
{
	throw std::logic_error("The method or operation is not implemented.");
}

void AAdventureGamePlayerController::UIEquipInventoryItem_Implementation(int32 FromSlot, int32 ToSlot)
{
	throw std::logic_error("The method or operation is not implemented.");
}

void AAdventureGamePlayerController::UIGetIsShiftKeyDown_Implementation(bool& IsShiftKeyDown)
{
	throw std::logic_error("The method or operation is not implemented.");
}

void AAdventureGamePlayerController::UIGetPlayerStats_Implementation(int32& Gold, int32& Damage, int32& Armour, int32& Strength, int32& Dexterity, int32& Inteligence, int32& InventorySize)
{
	throw std::logic_error("The method or operation is not implemented.");
}

void AAdventureGamePlayerController::UIGetToolTipInfo_Implementation(FName ItemID, F_InventoryItem& InventoryItem)
{
	throw std::logic_error("The method or operation is not implemented.");
}

void AAdventureGamePlayerController::UIMoveContainerItem_Implementation(int32 FromSlot, int32 ToSlot)
{
	throw std::logic_error("The method or operation is not implemented.");
}

void AAdventureGamePlayerController::UIMoveHotbarItem_Implementation(int32 FromSlot, int32 ToSlot, bool bIsDraggedFromInventory, bool bIsDraggedFromHotbar)
{
	throw std::logic_error("The method or operation is not implemented.");
}

void AAdventureGamePlayerController::UIMoveInventoryItem_Implementation(int32 FromSlot, int32 ToSlot)
{
	throw std::logic_error("The method or operation is not implemented.");
}

void AAdventureGamePlayerController::UISetIsMouseOverUI_Implementation(bool IsMouseOverUI)
{
	throw std::logic_error("The method or operation is not implemented.");
}

void AAdventureGamePlayerController::UISplitContainerItem_Implementation(int32 FromSlot, int32 ToSlot, int32 Amount)
{
	throw std::logic_error("The method or operation is not implemented.");
}

void AAdventureGamePlayerController::UISplitInventoryItem_Implementation(int32 FromSlot, int32 ToSlot, int32 Amount)
{
	throw std::logic_error("The method or operation is not implemented.");
}

void AAdventureGamePlayerController::UISplitItemFromContainer_Implementation(int32 FromSlot, int32 ToSlot, int32 Amount)
{
	throw std::logic_error("The method or operation is not implemented.");
}

void AAdventureGamePlayerController::UISplitItemFromInventory_Implementation(int32 FromSlot, int32 ToSlot, int32 Amount)
{
	throw std::logic_error("The method or operation is not implemented.");
}

void AAdventureGamePlayerController::UITakeContainerItem_Implementation(int32 FromSlot, int32 ToSlot)
{
	throw std::logic_error("The method or operation is not implemented.");
}

void AAdventureGamePlayerController::UIUnEquipToContainer_Implementation(int32 FromSlot, int32 ToSlot)
{
	throw std::logic_error("The method or operation is not implemented.");
}

void AAdventureGamePlayerController::UIUnequipInventoryItem_Implementation(int32 FromSlot, int32 ToSlot)
{
	throw std::logic_error("The method or operation is not implemented.");
}

void AAdventureGamePlayerController::UIUseContainerItem_Implementation(int32 Slot)
{
	throw std::logic_error("The method or operation is not implemented.");
}

void AAdventureGamePlayerController::UIUseInventoryItem_Implementation(int32 Slot)
{
	throw std::logic_error("The method or operation is not implemented.");
}

void AAdventureGamePlayerController::InputAxisForward(float AxisValue)
{

}

void AAdventureGamePlayerController::InputAxisRight(float AxisValue)
{

}

void AAdventureGamePlayerController::InputAxisTurn(float AxisValue)
{

}

void AAdventureGamePlayerController::InputAxisLookUp(float AxisValue)
{

}

void AAdventureGamePlayerController::InputActionJump()
{

}

void AAdventureGamePlayerController::InputActionSprint()
{

}

void AAdventureGamePlayerController::InputActionOpenCloseInventoryEquipment()
{

}

void AAdventureGamePlayerController::InputActionOpenCloseInventory()
{

}

void AAdventureGamePlayerController::InputActionOpenCloseEquipment()
{

}

void AAdventureGamePlayerController::InputActionUsable()
{

}

void AAdventureGamePlayerController::InputActionViewChange()
{

}

void AAdventureGamePlayerController::InputActionSplitItems()
{

}

void AAdventureGamePlayerController::InputActionHotbarSlot1()
{

}

void AAdventureGamePlayerController::InputActionHotbarSlot2()
{

}

void AAdventureGamePlayerController::InputActionHotbarSlot3()
{

}

void AAdventureGamePlayerController::InputActionHotbarSlot4()
{

}

void AAdventureGamePlayerController::InputActionHotbarSlot5()
{

}

void AAdventureGamePlayerController::InputActionHotbarSlot6()
{

}

void AAdventureGamePlayerController::InputActionHotbarSlot7()
{

}

void AAdventureGamePlayerController::InputActionHotbarSlot8()
{

}

void AAdventureGamePlayerController::IputActionRMBSteer()
{

}

void AAdventureGamePlayerController::TestActionIncreaseInventorySize()
{

}

void AAdventureGamePlayerController::TestActionDecreaseInventorySize()
{

}

void AAdventureGamePlayerController::Client_GetUsableActorFocus_Implementation()
{

}

void AAdventureGamePlayerController::Server_OnActorUsed_Implementation()
{

}

void AAdventureGamePlayerController::Server_SetThirdPerson_Implementation(bool bIsThirdPerson)
{

}

void AAdventureGamePlayerController::Server_StopRegenHealth_Implementation()
{

}

void AAdventureGamePlayerController::Server_StartRegenHealth_Implementation()
{

}

void AAdventureGamePlayerController::Server_RegenHealth_Implementation()
{

}

void AAdventureGamePlayerController::SetPlayerViewMode(bool bIsThirdPerson)
{

}

void AAdventureGamePlayerController::SetInteractText(FString Text)
{

}

FString AAdventureGamePlayerController::GetActorActionText(AUsableActor* UsableActor)
{
	return FString();

}

FString AAdventureGamePlayerController::GetActorActionText(class AUsableActor* UsableActor)
{

}

void AAdventureGamePlayerController::ShowInteractText()
{

}

void AAdventureGamePlayerController::HideInteractText()
{

}

void AAdventureGamePlayerController::ServerLoadPlayerItems()
{

}

void AAdventureGamePlayerController::OnActorUsed()
{

}

AActor* AAdventureGamePlayerController::GetUsableActor()
{
	return nullptr;
}

void AAdventureGamePlayerController::GetUsableActorFocus()
{

}

void AAdventureGamePlayerController::InitializePlayer()
{
	
	CharacterReference = Cast<AAdventureGameCharacter>(GetPawn());
}

bool AAdventureGamePlayerController::ServerSethealth(int32 Amount, float Duration)
{
	return false;
}

void AAdventureGamePlayerController::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (bIsMovementLocked) { return; }
	if (IsLocalController())
	{
		GetWorldTimerManager().SetTimer(TickTimerHandle, this, &AAdventureGamePlayerController::Client_GetUsableActorFocus,0.05f);
		PlayerInventoryComponent->DroidCharacter = CharacterReference;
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
	DisableInput(this);
	InitializePlayer();
	EnableInput(this);
}
