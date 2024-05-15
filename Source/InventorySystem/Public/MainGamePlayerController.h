// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "MainHUDInterface.h"
#include "InputCoreClasses.h"
#include "GameFramework/PlayerController.h"
#include "MainGamePlayerController.generated.h"

/**
 *
 */
UCLASS()
class INVENTORYSYSTEM_API AMainGamePlayerController : public APlayerController, public IMainHUDInterface
{
	GENERATED_BODY()

public:
	AMainGamePlayerController(const FObjectInitializer& ObjectInitializer);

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

	/** Sprint Input Action */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	class UInputAction* SprintAction;

	/** OpenCloseInventoryEquipment Input Action */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	class UInputAction* OpenCloseInventoryEquipmentAction;

	/** OpenCloseInventory Input Action */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	class UInputAction* OpenCloseInventoryAction;

	/** OpenCloseEquipment Input Action */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	class UInputAction* OpenCloseEquipmentAction;

	/** Usable Input Action */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	class UInputAction* UsableAction;

	/** ViewChange Input Action */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	class UInputAction* ViewChangeAction;

	/** SplitItems Input Action */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	class UInputAction* SplitItemsAction;



	/** HotbarSlot1 Input Action */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	class UInputAction* HotbarSlot1Action;

	/** HotbarSlot2 Input Action */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	class UInputAction* HotbarSlot2Action;

	/** HotbarSlot3 Input Action */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	class UInputAction* HotbarSlot3Action;

	/** HotbarSlot4 Input Action */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	class UInputAction* HotbarSlot4Action;

	/** HotbarSlot5 Input Action */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	class UInputAction* HotbarSlot5Action;

	/** HotbarSlot6 Input Action */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	class UInputAction* HotbarSlot6Action;

	/** HotbarSlot7 Input Action */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	class UInputAction* HotbarSlot7Action;

	/** HotbarSlot8 Input Action */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	class UInputAction* HotbarSlot8Action;

	/** RMBSteer Input Action */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	class UInputAction* RMBSteerAction;


	/** TestActionIncreaseInventorySize Input Action */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	class UInputAction* TestActionIncreaseInventorySizeAction;

	/** TestActionDecreaseInventorySize Input Action */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	class UInputAction* TestActionDecreaseInventorySizeAction;



	UFUNCTION()
	void Move(const FInputActionValue& Value);

	UFUNCTION()
	void Look(const FInputActionValue& Value);

	UFUNCTION()
	void Jump();

	UFUNCTION()
	void StopJumping();

	void Sprint();
	void OpenCloseInventoryEquipment();
	void OpenCloseInventory();
	void OpenCloseEquipment();
	UFUNCTION()
	void Usable();
	UFUNCTION()
	void ViewChange();
	void SplitItems();
	void StopSplitItems();
	void HotbarSlot1();
	void HotbarSlot2();
	void HotbarSlot3();
	void HotbarSlot4();
	void HotbarSlot5();
	void HotbarSlot6();
	void HotbarSlot7();
	void HotbarSlot8();
	void RMBSteer();
	void StopRMBSteer();

	//testing
	void IncreaseInventorySize();
	void DecreaseInventorySize();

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

	UFUNCTION()
	void SetPlayerViewMode(bool bIsThirdPerson);
	UFUNCTION()
	void SetInteractText(FText Text);
	FText GetActorActionText(class ABaseUsableActor* UsableActor);
	void ShowInteractText();
	void HideInteractText();
	void ServerLoadPlayerItems();
	void OnActorUsed();
	AActor* GetUsableActor();
	void GetUsableActorFocus();
	void InitializePlayer();
	bool ServerSethealth(int32 Amount, float Duration);


	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "UI")
	class UDataTable* ItemList;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "UI")
	class UBaseInventoryManagementComponent* InventoryManagementComponent;
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "UI")
	class UCharacterInventoryComponent* CharacterInventoryComponent;
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "UI")
	float BaseTurnRate;
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "UI")
	float BaseLookUpRate;
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "UI")
	bool bIsMouseOverUI;
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "UI")
	bool bIsShiftKeyDown;
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "UI")
	bool bIsMovementLocked;
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "UI")
	bool bIsRightMouseButtonDown;

	bool bIsNewFocus;

	UPROPERTY(Replicated, BlueprintReadWrite, EditAnywhere, Category = "UI")
	AActor* LastUsableActor = nullptr;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "UI")
	float MaxUseDistance = 200;

	FName Name = "Mark";

	UPROPERTY(EditAnywhere, Replicated)
	float Health = 100;
	UPROPERTY(EditAnywhere, Replicated)
	int32 MaxHealth = 100;

	float HealthTick;
	int32 RegenTickCount;
	int32 RegenDuration;
	UPROPERTY(EditAnywhere, Replicated)
	bool bIsPoisoned;

	class UHudLayoutWidget* HudReference;
	class AMainGameCharacter* CharacterReference;
	UPROPERTY(BlueprintReadWrite, ReplicatedUsing = OnRep_IsThirdPerson)
	bool bIsThirdPersonView = false;




	void Tick(float DeltaSeconds) override;

	UFUNCTION()
	void OnRep_IsThirdPerson();

	class UStartingEquipment* ClassStartingEquipment;

	void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;


	void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

protected:

	FTimerHandle RegenHealthTimerHandle;

	FTimerHandle TickTimerHandle;
	FTimerDelegate TickTimerDelegate;

};
