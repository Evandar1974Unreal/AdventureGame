// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BaseCharacter.h"
#include "InputActionValue.h"
#include "PlayerMovementInterface.h"
#include "Itemisation.h"
#include "MainGameCharacter.generated.h"

class UInputMappingContext;
class UInputAction;
struct FInputActionValue;
/**
 * 
 */
UCLASS()
class INVENTORYSYSTEM_API AMainGameCharacter : public ABaseCharacter, public IPlayerMovementInterface
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	UInputMappingContext* DefaultMappingContext;

	/** Move Input Action */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	UInputAction* MoveAction;

	/** Look Input Action */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	UInputAction* LookAction;

	/** Jump Input Action */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	class UInputAction* JumpAction;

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

	APlayerController* PlayerController;
	bool ItemFiring = false;

public:
	AMainGameCharacter(const FObjectInitializer& ObjectInitializer);
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Itemisation") TObjectPtr<UItemEquipmentComponent> Items;
	UFUNCTION(BlueprintCallable, Category="Itemisation") void AttackItem();
	UFUNCTION(BlueprintCallable, Category="Itemisation") void ReloadItem();
	virtual float TakeDamage(float Damage, const FDamageEvent& Event, AController* EventInstigator, AActor* Causer) override;
	virtual void Tick(float DeltaSeconds) override;
	void StopItemAttack() { ItemFiring = false; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DroidComponent")
	class UCameraComponent* FollowCamera = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DroidComponent")
	class USpringArmComponent* CameraBoom = nullptr;

	//replicated values for animation
	UPROPERTY(Replicated, EditAnywhere, BlueprintReadWrite, Category = "Movement")
	float forwardValue = 0;
	UPROPERTY(Replicated, EditAnywhere, BlueprintReadWrite, Category = "Movement")
	float rightValue = 0;

	class UDroidAnimInstance* animInstance = nullptr;



	void BeginPlay() override;

	virtual void OnMovementModeChanged(EMovementMode PrevMovementMode, uint8 PreviousCustomMode = 0) override;


	void Jump_Implementation() override;


	void Look_Implementation(const FInputActionValue& Value) override;


	void Move_Implementation(const struct FInputActionValue& Value) override;


	void StopJumping_Implementation() override;

	void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
protected:
	void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	/** Called for movement input */
	void Move(const FInputActionValue& Value);

	/** Called for looking input */
	void Look(const FInputActionValue& Value);

	//input movement interface and value replication for animation
	void InputAxisForward(float Value);
	void InputAxisRight(float Value);

	//input look interface and value replication for animation
	void TurnAtRate(float Rate);
	void LookUpAtRate(float Rate);

	UFUNCTION(Server, Unreliable)
	void ServerMoveForward(float Value);
	UFUNCTION(Server, Unreliable)
	void ServerMoveRight(float Value);
};
