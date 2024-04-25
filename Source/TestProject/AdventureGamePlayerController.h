// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "HUDInterface.h"
#include "InputCoreClasses.h"
#include "GameFramework/PlayerController.h"
#include "AdventureGamePlayerController.generated.h"

/**
 * 
 */
UCLASS()
class TESTPROJECT_API AAdventureGamePlayerController : public APlayerController, public IHUDInterface
{
	GENERATED_BODY()
	
public:
	AAdventureGamePlayerController();

	void UIClearHotbarItem_Implementation(int32 Slot) override;


	void UICloseContainer_Implementation() override;


	void UICloseEquipment_Implementation() override;


	void UICloseInventory_Implementation() override;


	void UIDepositContainerItem_Implementation(int32 FromSlot, int32 ToSlot) override;


	void UIDropInventoryItem_Implementation(int32 Slot) override;


	void UIEquipFromContainer_Implementation(int32 FromSlot, int32 ToSlot) override;


	void UIEquipInventoryItem_Implementation(int32 FromSlot, int32 ToSlot) override;


	void UIGetIsShiftKeyDown_Implementation(bool& IsShiftKeyDown) override;


	void UIGetPlayerStats_Implementation(int32& Gold, int32& Damage, int32& Armour, int32& Strength, int32& Dexterity, int32& Inteligence, int32& InventorySize) override;


	void UIGetToolTipInfo_Implementation(FName ItemID, F_InventoryItem& InventoryItem) override;


	void UIMoveContainerItem_Implementation(int32 FromSlot, int32 ToSlot) override;


	void UIMoveHotbarItem_Implementation(int32 FromSlot, int32 ToSlot, bool bIsDraggedFromInventory, bool bIsDraggedFromHotbar) override;


	void UIMoveInventoryItem_Implementation(int32 FromSlot, int32 ToSlot) override;


	void UISetIsMouseOverUI_Implementation(bool IsMouseOverUI) override;


	void UISplitContainerItem_Implementation(int32 FromSlot, int32 ToSlot, int32 Amount) override;


	void UISplitInventoryItem_Implementation(int32 FromSlot, int32 ToSlot, int32 Amount) override;


	void UISplitItemFromContainer_Implementation(int32 FromSlot, int32 ToSlot, int32 Amount) override;


	void UISplitItemFromInventory_Implementation(int32 FromSlot, int32 ToSlot, int32 Amount) override;


	void UITakeContainerItem_Implementation(int32 FromSlot, int32 ToSlot) override;


	void UIUnEquipToContainer_Implementation(int32 FromSlot, int32 ToSlot) override;


	void UIUnequipInventoryItem_Implementation(int32 FromSlot, int32 ToSlot) override;


	void UIUseContainerItem_Implementation(int32 Slot) override;


	void UIUseInventoryItem_Implementation(int32 Slot) override;



	virtual void BeginPlay() override;

	virtual void SetupInputComponent() override;

		/** MappingContext */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
		class UInputMappingContext* DefaultMappingContext;

	/** Jump Input Action */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
		class UInputAction* JumpAction;

	/** Move Input Action */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
		class UInputAction* MoveAction;

	/** Look Input Action */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
		class UInputAction* LookAction;

	UFUNCTION()
	void Move(const FInputActionValue& Value);

	UFUNCTION()
	void Look(const FInputActionValue& Value);

	UFUNCTION()
	void Jump();

	UFUNCTION()
	void StopJumping();

	void InputAxisForward(float AxisValue);
	void InputAxisRight(float AxisValue);
	void InputAxisTurn(float AxisValue);
	void InputAxisLookUp(float AxisValue);
	void InputActionJump();
	void InputActionStopJump();
	void InputActionSprint();
	void InputActionOpenCloseInventoryEquipment();
	void InputActionOpenCloseInventory();
	void InputActionOpenCloseEquipment();
    void InputActionUsable();
	void InputActionViewChange();
	void InputActionSplitItems();
	void InputActionStopSplitItems();
	void InputActionHotbarSlot1();
	void InputActionHotbarSlot2();
	void InputActionHotbarSlot3();
	void InputActionHotbarSlot4();
	void InputActionHotbarSlot5();
	void InputActionHotbarSlot6();
	void InputActionHotbarSlot7();
	void InputActionHotbarSlot8();
	void IputActionRMBSteer();
	void InputActionStopRMBSteer();

	//testing
	void TestActionIncreaseInventorySize();
	void TestActionDecreaseInventorySize();

	//void SetupInputComponent() override;

	UFUNCTION(Client, Reliable)
	void Client_GetUsableActorFocus();

	UFUNCTION(Server, Reliable)
	void Server_OnActorUsed();
	UFUNCTION(Server, Reliable)
	void Server_SetThirdPerson(bool bIsThirdPerson);
	UFUNCTION(Server, Reliable)
	void Server_StopRegenHealth();
	UFUNCTION(Server, Reliable)
	void Server_StartRegenHealth();
	UFUNCTION(Server, Reliable)
	void Server_RegenHealth();

	void SetPlayerViewMode(bool bIsThirdPerson);
	void SetInteractText(FString Text);
	FString GetActorActionText(class AUsableActor* UsableActor);
	void ShowInteractText();
	void HideInteractText();
	void ServerLoadPlayerItems();
	void OnActorUsed();
	AActor* GetUsableActor();
	void GetUsableActorFocus();
	void InitializePlayer();
	bool ServerSethealth(int32 Amount, float Duration);


	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "UI")
	class UItemList* ItemList;

	class UInventoryManagementComponent* InventoryManagementComponent;
	class UEquipmentInventoryComponent* PlayerInventoryComponent;
	float BaseTurnRate;
	float BaseLookUpRate;
	bool bIsMouseOverUI;
	bool bIsShiftKeyDown;
	bool bIsMovementLocked;
	bool bIsRightMouseButtonDown;

	bool bIsNewFocus;
	AActor* LastUsableActor;
	float MaxUseDistance;

	FName Name;

	UPROPERTY(EditAnywhere, Replicated)
	float Health;
	UPROPERTY(EditAnywhere, Replicated)
	int32 MaxHealth;

	float HealthTick;
	int32 RegenTickCount;
	int32 RegenDuration;
	UPROPERTY(EditAnywhere, Replicated)
	bool bIsPoisoned;

	class UHudLayout* HudReference;
	class AAdventureGameCharacter* CharacterReference;
	UPROPERTY(EditAnywhere, Replicated, ReplicatedUsing = OnRep_IsThirdPerson)
	bool bIsThirdPersonView;
	



	void Tick(float DeltaSeconds) override;

	UFUNCTION()
	void OnRep_IsThirdPerson();

	class UClassStartingEquipment* ClassStartingEquipment;

	void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:

	FTimerHandle RegenHealthTimerHandle;
	FTimerHandle TickTimerHandle;

};
