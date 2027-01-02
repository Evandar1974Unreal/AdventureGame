#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/HUD.h"
#include "GameFramework/SaveGame.h"
#include "BaseCharacter.h"
#include "MainHUDInterface.h"
#include "BaseUsableActor.h"
#include "BaseWorldActor.h"
#include "LevelRecipe.h"
#include "Itemisation.h"
#include "DroidSquad.h"
#include "DroidGuestTransfer.h"
#include "GeneratedShop.h"
#include "CampaignAutosaveSettings.h"
#include "BaseEscapeCountdown.h"
#include "GeneratedCampaign.generated.h"

class UTextBlock;

UENUM()
enum class EDroidRemoteAction : uint8 { Use, Fire, StopFire, Reload, Equip, Consume, Drop, Hold, Rally };

USTRUCT()
struct FGeneratedEntitySave
{
	GENERATED_BODY()
	UPROPERTY() int32 Type = 0;
	UPROPERTY() int32 Id = 0;
	UPROPERTY() bool Used = false;
	UPROPERTY() float Health = 0;
	UPROPERTY() float Travel = 0;
	UPROPERTY() float Target = 0;
	UPROPERTY() FTransform Transform;
	UPROPERTY() F_InventoryItem Item;
};

USTRUCT()
struct FGeneratedChestSave
{
	GENERATED_BODY()
	UPROPERTY() int32 Id = 0;
	UPROPERTY() TArray<F_InventoryItem> Items;
};

UCLASS()
class INVENTORYSYSTEM_API UGeneratedCampaignSave : public USaveGame
{
	GENERATED_BODY()
public:
	UGeneratedCampaignSave();
	// Schema 1 was omitted as a default in original binary checkpoints.
	UPROPERTY() int32 Schema = 1;
	UPROPERTY() int32 Sequence = 0;
	UPROPERTY() FLevelRecipe Recipe;
	UPROPERTY() FString LayoutHash;
	UPROPERTY() int32 Flags = 0;
	UPROPERTY() TArray<FGeneratedEntitySave> Entities;
	UPROPERTY() TArray<F_InventoryItem> Inventory;
	UPROPERTY() FTransform PlayerTransform;
	UPROPERTY() FRotator ViewRotation;
	UPROPERTY() float Health = 100;
	UPROPERTY() FString Checksum;
	UPROPERTY() FString ItemCatalogHash;
	UPROPERTY() TArray<F_InventoryItem> Equipment;
	UPROPERTY() float Energy = 100;
	UPROPERTY() float AttackWait = 0;
	UPROPERTY() float ReloadWait = 0;
	UPROPERTY() TArray<F_InventoryItem> PowerEquipment;
	UPROPERTY() TArray<FGeneratedDroidSave> Squad;
	UPROPERTY() int32 ControlledSlot = 0;
	UPROPERTY() TArray<FDroidGuestTransfer> GuestTransfers;
	UPROPERTY() TArray<FDroidReturnReceipt> GuestReceipts;
	UPROPERTY() FGuid CampaignId;
	UPROPERTY() TArray<FDroidCancellationReceipt> GuestCancellations;
	UPROPERTY() int32 Gold = 0;
	UPROPERTY() TArray<FGeneratedShopEntry> ShopStock;
	UPROPERTY() TArray<FGeneratedChestSave> Chests;
	bool Seal(FString& Error);
	bool Validate(FString& Error);
	bool Migrate(FString& Error);
};

UCLASS()
class INVENTORYSYSTEM_API UGeneratedEvacuationIntent : public USaveGame
{
	GENERATED_BODY()
public:
	UPROPERTY() int32 Version = 1;
	UPROPERTY() FGuid CampaignId;
	UPROPERTY() int32 PreviousSequence = 0;
	UPROPERTY() FString PreviousChecksum;
	UPROPERTY() int32 DestinationSequence = 0;
	UPROPERTY() FString DestinationChecksum;
	UPROPERTY() FString Checksum;
	bool Seal(FString& Error);
	bool Validate(FString& Error) const;
};

struct FEvacuationRecoveryInspection
{
	FString IntentChecksum;
	bool PreviousMatches = false;
	bool DestinationPresent = false;
	bool DestinationMatches = false;
};

UCLASS()
class INVENTORYSYSTEM_API AGeneratedCampaignPlayer : public ABaseCharacter
{
	GENERATED_BODY()
public:
	AGeneratedCampaignPlayer(const FObjectInitializer& ObjectInitializer);
	UPROPERTY() TObjectPtr<class UDataTable> ArmourPresentationTable;
	void RefreshArmourVisuals();
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Presentation") TObjectPtr<class USkeletalMeshComponent> RolledWeaponVisual;
	UPROPERTY(VisibleAnywhere) TObjectPtr<class UCameraComponent> Camera;
	UPROPERTY(VisibleAnywhere) TObjectPtr<class USpringArmComponent> CameraBoom;
	UPROPERTY(Replicated, VisibleAnywhere, BlueprintReadOnly) float Health = 100;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<UItemEquipmentComponent> Items;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<class UBaseInventoryComponent> Bag;
	UPROPERTY(Replicated, VisibleAnywhere, BlueprintReadOnly) FGuid DroidId;
	UPROPERTY(Replicated, VisibleAnywhere, BlueprintReadOnly) int32 SquadSlot = INDEX_NONE;
	UPROPERTY(Replicated, VisibleAnywhere, BlueprintReadOnly) bool HoldPosition = false;
	UPROPERTY(Replicated, VisibleAnywhere, BlueprintReadOnly) bool Rallying = false;
	UPROPERTY(Replicated, VisibleAnywhere, BlueprintReadOnly) FString InstructionStatus;
	UPROPERTY(BlueprintReadOnly) bool ShowInventory = false;
	UPROPERTY(BlueprintReadOnly) int32 SelectedItem = 0;
	TWeakObjectPtr<class AGeneratedChargingPoint> ChargingPoint;
	UFUNCTION(BlueprintPure, Category="Droid|Chip") F_InventoryItem GetProcessorChip() const;
	UFUNCTION(BlueprintCallable, Category="Droid|Chip") bool CommitProcessorProgram(const FDroidProgram& Program, FString& Error);
	UFUNCTION(BlueprintImplementableEvent, Category="Animation") void OnDroidDamaged(float AppliedDamage, bool Disabled);
	virtual void BeginPlay() override;
	virtual void SetupPlayerInputComponent(UInputComponent* Component) override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual float TakeDamage(float Damage, const FDamageEvent& Event, AController* EventInstigator, AActor* Causer) override;
	void ResetMovement();
	bool RechargeSquadmate(AGeneratedCampaignPlayer* Target, FString& Error);
private:
	UPROPERTY(ReplicatedUsing=OnRep_OwnerInventory) TArray<F_InventoryItem> OwnerInventory;
	UFUNCTION() void OnRep_OwnerInventory();
	UFUNCTION() void HandleWeaponAttack(EItemWeaponFamily Family);
	UFUNCTION() void HandleWeaponReload();
	void PlayWeaponActionAnimation(bool Reload);
	friend class AGeneratedCampaignController;
#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
	friend class AGeneratedCampaignGameMode;
#endif
#if WITH_DEV_AUTOMATION_TESTS
	friend class FCampaignChestUITest;
	friend class FDroidAIExecutionTest;
#endif
	float InventoryReplicationWait = 0;
	float ArmourVisualRefreshWait = 0;
	TArray<FName> VisualizedArmourIds;
	FName VisualizedWeaponId;
	FName MissingWeaponSocketWarning;
	float Forward = 0, Right = 0;
	bool Firing = false;
	float AIDecision = 0;
	double NextAIMove = 0;
	double FailedGoalUntil = 0;
	TWeakObjectPtr<AActor> AIPathGoal;
	TWeakObjectPtr<AActor> FailedGoal;
	TWeakObjectPtr<class ALevelLiftLink> EscapeApproachWaiting;
	TWeakObjectPtr<AActor> EscapeApproachGoal;
	FVector EscapeApproachPoint = FVector::ZeroVector;
	FVector EscapeApproachLeaderPoint = FVector::ZeroVector;
	void EvaluateInstructions();
	void StopFire();
	void ForwardDown(); void ForwardUp(); void BackDown(); void BackUp();
	void RightDown(); void RightUp(); void LeftDown(); void LeftUp();
	void Yaw(float Value); void Pitch(float Value);
	void Use(); void Fire(); void Save(); void Load();
	void RechargeSquadmateInput();
	void NextManualSlot(); void SaveManualSlot(); void LoadManualSlot();
	void NextAutosaveSlot(); void LoadAutosaveSlot(); void ChangeAutosaveInterval();
	void ReloadWeapon(); void ToggleInventory(); void NextItem(); void PreviousItem();
	void EquipSelected(); void ConsumeSelected(); void DropSelected(); void Scan();
	void RequestSelectedAction(EDroidRemoteAction Action);
	void SwitchOne(); void SwitchTwo(); void SwitchThree(); void SwitchFour();
	void ToggleSquadHold(); void RallySquad(); void ProgramChip();
};

UENUM()
enum class ECampaignInventoryAction : uint8 { Move, Equip, Unequip, Use, Drop, Split };

UCLASS()
class INVENTORYSYSTEM_API AGeneratedCampaignController : public APlayerController, public IMainHUDInterface
{
	GENERATED_BODY()
public:
	AGeneratedCampaignController();
	void ToggleCampaignInventory();
	void UseHotbarSlot(int32 Slot);
	bool ValidateDrag(const class UDragItemOp* Operation) const;
	bool OpenChest(class AGeneratedChest* Chest);
	void CloseChest();
	bool HasValidChestContext() const;
	void BindChestDrag(class UDragItemOp* Operation) const;
	bool IsChestDragCurrent(const class UDragItemOp* Operation) const;
	bool HandleChestTransfer(int32 FromSlot, int32 ToSlot, int32 Amount, bool FromChest, bool ToChest, bool Split = false);
	void RefreshCampaignInventoryUI();
	bool HandlePowerDrop(const class UDragItemOp* Operation, int32 Destination);
	void RefreshPowerUI();
	UPROPERTY() TArray<TObjectPtr<class UInventorySlotWidget>> PowerSlots;
	UPROPERTY() TObjectPtr<UTextBlock> PowerStatus;
	void UIGetPlayerStats_Implementation(int32& Gold, int32& Damage, int32& Armour, int32& Strength, int32& Dexterity, int32& Inteligence, int32& InventorySize) override;
	void UIGetIsShiftKeyDown_Implementation(bool& IsShiftKeyDown) override;
	void UIGetToolTipInfo_Implementation(FName ItemID, F_InventoryItem& InventoryItem) override;
	void UISetIsMouseOverUI_Implementation(bool IsMouseOverUI) override;
	void UICloseInventory_Implementation() override;
	void UICloseEquipment_Implementation() override;
	void UICloseContainer_Implementation() override;
	void UIEquipInventoryItem_Implementation(int32 FromSlot, int32 ToSlot) override;
	void UIUnequipInventoryItem_Implementation(int32 FromSlot, int32 ToSlot) override;
	void UIMoveInventoryItem_Implementation(int32 FromSlot, int32 ToSlot) override;
	void UISplitInventoryItem_Implementation(int32 FromSlot, int32 ToSlot, int32 Amount) override;
	void UISplitItemFromInventory_Implementation(int32 FromSlot, int32 ToSlot, int32 Amount) override;
	void UIUseInventoryItem_Implementation(int32 Slot) override;
	void UIDropInventoryItem_Implementation(int32 Slot) override;
	void UIMoveHotbarItem_Implementation(int32 FromSlot, int32 ToSlot, bool bIsDraggedFromInventory, bool bIsDraggedFromHotbar) override;
	void UIClearHotbarItem_Implementation(int32 Slot) override;
	void UIUseContainerItem_Implementation(int32 Slot) override;
	void UIMoveContainerItem_Implementation(int32 FromSlot, int32 ToSlot) override;
	void UITakeContainerItem_Implementation(int32 FromSlot, int32 ToSlot) override;
	void UIDepositContainerItem_Implementation(int32 FromSlot, int32 ToSlot) override;
	void UIEquipFromContainer_Implementation(int32 FromSlot, int32 ToSlot) override;
	void UIUnEquipToContainer_Implementation(int32 FromSlot, int32 ToSlot) override;
	void UISplitContainerItem_Implementation(int32 FromSlot, int32 ToSlot, int32 Amount) override;
	void UISplitItemFromContainer_Implementation(int32 FromSlot, int32 ToSlot, int32 Amount) override;
	UFUNCTION(Server, Reliable) void ServerInventoryUIAction(uint8 Action, FGuid DroidId, int32 FromSlot, int32 ToSlot, int32 Amount, FName ItemId, FGuid InstanceId);
	UFUNCTION(Client, Reliable) void ClientRefreshInventoryUI();
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<class UBaseInventoryComponent> Inventory;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) FString Status;
	void Message(const FString& Text, bool bError = false);
	bool AddLoot(const F_InventoryItem& Item);
	void ToggleProgramEditor();
	UFUNCTION() void CloseProgramEditor();
	void ToggleSessionPanel();
	UFUNCTION() void CloseSessionPanel();
	void ToggleSaveBrowser();
	UFUNCTION() void CloseSaveBrowser();
	bool OpenShop(class AGeneratedShopTerminal* Terminal);
	UFUNCTION() void CloseShop();
#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
	void EconomySmoke(const FString& Phase);
#endif
	bool IsProgramming() const { return ProgramEditor != nullptr || SessionPanel != nullptr || ShopWidget != nullptr || SaveBrowser != nullptr; }
	UFUNCTION() void HandleProgramSubmitted(const FDroidProgram& Program);
	UFUNCTION(Exec) void SquadSmoke();
	UFUNCTION(Exec) void GuestOffer(const FString& ProfileGuid);
	UFUNCTION(Exec) void GuestCancelUnsent(const FString& ProfileGuid);
	UFUNCTION(Exec) void GuestApprove(int32 PlayerId, int32 Slot);
	UFUNCTION(Exec) void GuestReturn(int32 PlayerId);
	UFUNCTION(Exec) void GuestCancel(int32 PlayerId);
	UFUNCTION(Server, Reliable) void ServerOfferGuest(int32 Epoch, FGuid ControlledDroidId, FGuid ProfileId, FGuid TransferId, bool ResumeOnly, FGuid BoundCampaignId, const FString& CatalogHash, const FGeneratedDroidSave& Droid);
	UFUNCTION(Client, Reliable) void ClientGuestReceipt(const FDroidReturnReceipt& Receipt);
	UFUNCTION(Client, Reliable) void ClientGuestCancellation(const FDroidCancellationReceipt& Receipt);
	UFUNCTION(Server, Reliable) void ServerAcknowledgeReturn(FGuid CampaignId, FGuid ProfileId, FGuid TransferId);
	UFUNCTION(Server, Reliable) void ServerAcknowledgeCancellation(FGuid CampaignId, FGuid ProfileId, FGuid TransferId);
	UFUNCTION(Server, Reliable) void ServerRequestSessionLeave(FGuid RequestId, int32 Epoch, FGuid CampaignId, FGuid ProfileId, FGuid TransferId, bool RetainLock);
	UFUNCTION(Client, Reliable) void ClientSessionLeaveResult(FGuid RequestId, bool Success, const FString& Result);
	UFUNCTION(Server, Reliable) void ServerAcknowledgeWorld(int32 Epoch, const FString& LayoutHash);
	UFUNCTION(Server, Reliable) void ServerClaimDroid(int32 Epoch, FGuid ControlledDroidId, int32 Slot);
	UFUNCTION(Server, Reliable) void ServerCommitProgram(int32 Epoch, FGuid ControlledDroidId, FGuid ChipId, const FDroidProgram& Program);
	UFUNCTION(Server, Reliable) void ServerDroidAction(int32 Epoch, FGuid ControlledDroidId, EDroidRemoteAction Action, int32 Index, FName ItemId, FGuid InstanceId);
	UFUNCTION(Client, Reliable) void ClientProgramResult(bool Success, const FString& Result);
	UFUNCTION(Client, Reliable) void ClientCampaignStatus(const FString& Result);
	bool IsWorldReady() const;
	bool IsWorldReadyFor(int32 Epoch) const;
	bool ControlsDroid(const FGuid& DroidId) const;
	int32 LocalWorldEpoch() const;
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void OnRep_Pawn() override;
	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;
	virtual void PawnLeavingGame() override;
private:
	void CreateCampaignSquadStatus();
	void RefreshCampaignSquadStatus();
	void SelectSquadStatus(int32 Slot);
	UFUNCTION() void SelectSquadStatusOne();
	UFUNCTION() void SelectSquadStatusTwo();
	UFUNCTION() void SelectSquadStatusThree();
	UFUNCTION() void SelectSquadStatusFour();
	void UseHotbarOne(); void UseHotbarTwo(); void UseHotbarThree(); void UseHotbarFour();
	void UseHotbarFive(); void UseHotbarSix(); void UseHotbarSeven(); void UseHotbarEight();
	friend class AGeneratedCampaignGameMode;
	friend class UDroidSessionWidget;
#if WITH_DEV_AUTOMATION_TESTS
	friend class FDroidAIExecutionTest;
	friend class FCampaignChestUITest;
#endif
	UPROPERTY() TObjectPtr<class UDroidChipWidget> ProgramEditor;
	UPROPERTY() TObjectPtr<class UDroidSessionWidget> SessionPanel;
	UPROPERTY() TObjectPtr<class UGeneratedShopWidget> ShopWidget;
	UPROPERTY() TObjectPtr<class UCampaignSaveBrowser> SaveBrowser;
	UPROPERTY() TObjectPtr<class UGeneratedDroidProfile> GuestOfferProfile;
	FGuid GuestOfferControlledDroid;
	UPROPERTY() TObjectPtr<class UInventoryLayoutWidget> CampaignInventoryUI;
	TWeakObjectPtr<class AGeneratedChest> OpenCampaignChest;
	TWeakObjectPtr<class AGeneratedCampaignPlayer> ChestDroid;
	uint32 ChestSession = 0;
	UPROPERTY() TObjectPtr<class UBorder> CampaignSquadStatusBackground;
	UPROPERTY() TArray<TObjectPtr<class UButton>> CampaignSquadStatusButtons;
	UPROPERTY() TArray<TObjectPtr<UTextBlock>> CampaignSquadStatusSlots;
	TMap<FGuid, TArray<F_ItemInformation>> DroidHotbars;
	TMap<FGuid, TArray<int32>> DroidHotbarSourceSlots;
	bool bIsShiftKeyDown = false;
	bool bIsMouseOverInventoryUI = false;
	float InventoryUIRefreshWait = 0;
	FGuid AcceptedGuestProfile;
	FGuid AcceptedGuestTransfer;
	FGuid LocalOfferedProfile;
	FGuid LocalOfferedTransfer;
	FGuid LeaveRequestId;
	bool LeaveApproved = false;
	bool LeaveRequestPending = false;
	double LeaveRequestedAt = 0;
	int32 GuestOfferEpoch = 0;
	bool GuestOfferResumeOnly = false;
	FGuid EditingChipId;
	int32 ReadyWorldEpoch = 0;
	double NextRemoteAction = 0;
	int32 SmokePhase = 0;
	int32 SmokeFrames = 0;
	double SmokeStartedAt = 0;
	double SmokeBodyAt = 0;
	FString SmokeScreenshotDir;
#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
	bool RunInventoryCallbackSmoke(FString& Error);
	void TickListenSmoke();
	void OnListenSmokeSignal(const FString& Signal);
	int32 ListenSmokePhase = 0;
	int32 ListenSmokeNetMode = INDEX_NONE;
	double ListenSmokeNext = 0;
	int32 ListenMovementPhase = 0;
	double ListenMovementStarted = 0;
	FVector ListenMovementOrigin = FVector::ZeroVector;
#endif
};

UCLASS()
class INVENTORYSYSTEM_API AGeneratedCampaignWorldState : public AGameStateBase
{
	GENERATED_BODY()
public:
	AGeneratedCampaignWorldState();
	UPROPERTY(ReplicatedUsing=OnRep_WorldDescriptor) FGeneratedWorldDescriptor WorldDescriptor;
	UPROPERTY(Replicated) TArray<TObjectPtr<AGeneratedCampaignPlayer>> Roster;
	bool PublishWorld(class AGeneratedLevel* Level, const FString& ItemCatalogHash, FString& Error);
	int32 GetLocalReadyEpoch() const;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
private:
	UFUNCTION() void OnRep_WorldDescriptor();
	int32 LastAttemptedEpoch = 0;
	int32 LocalReadyEpoch = 0;
	int32 AcknowledgedEpoch = 0;
};

UCLASS()
class INVENTORYSYSTEM_API AGeneratedCampaignHUD : public AHUD
{
	GENERATED_BODY()
public:
	virtual void DrawHUD() override;
};

UCLASS()
class INVENTORYSYSTEM_API AGeneratedLevelControl : public ABaseUsableActor
{
	GENERATED_BODY()
public:
	AGeneratedLevelControl();
	UPROPERTY() TObjectPtr<class AGeneratedLevel> Level;
	UPROPERTY() TObjectPtr<class ALevelMechanism> Mechanism;
	UPROPERTY() FLevelPlacement Placement;
	UPROPERTY() bool UpperCall = false;
	UPROPERTY() bool TravelControl = false;
	UPROPERTY(ReplicatedUsing=OnRep_Consumed) bool Consumed = false;
	UFUNCTION() void OnRep_Consumed();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual bool OnActorUsed_Implementation(APlayerController* Controller) override;
private:
	TWeakObjectPtr<APlayerController> ExitConfirmationController;
	double ExitConfirmationUntil = 0;
};

UCLASS()
class INVENTORYSYSTEM_API AGeneratedLevelLoot : public ABaseWorldActor
{
	GENERATED_BODY()
public:
	AGeneratedLevelLoot();
	UPROPERTY(Replicated) int32 StableId = 0;
	UPROPERTY(ReplicatedUsing=OnRep_Consumed) bool Consumed = false;
	UFUNCTION() void OnRep_Consumed();
	void Configure(int32 Variant);
	bool ConfigureItem(UItemCatalog* Catalog, const FLevelRecipe& Recipe, int32 PlacementId, FString& Error);
	void RefreshPresentation();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual bool OnActorUsed_Implementation(APlayerController* Controller) override;
};

UENUM(BlueprintType)
enum class EGeneratedEnemyState : uint8 { Patrol, Engage, Search, Return, Windup, Recovery };

UCLASS()
class INVENTORYSYSTEM_API AGeneratedLevelEnemy : public ACharacter
{
	GENERATED_BODY()
public:
	AGeneratedLevelEnemy();
	UPROPERTY(Replicated) int32 StableId = 0;
	UPROPERTY(ReplicatedUsing=OnRep_Health, VisibleAnywhere, BlueprintReadOnly, Category = "Animation") float Health = 30;
	UPROPERTY() FVector Home = FVector::ZeroVector;
	UPROPERTY() TObjectPtr<AGeneratedCampaignPlayer> TargetDroid;
	UPROPERTY() TObjectPtr<class AGeneratedLevel> OwningLevel;
	UPROPERTY() F_InventoryItem DeathItem;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Presentation") TObjectPtr<class USkeletalMesh> PresentationMesh;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Presentation") TSubclassOf<class UAnimInstance> PresentationAnimation;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Presentation") FRotator PresentationRotation = FRotator(0, -90, 0);
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Presentation") TObjectPtr<class UStaticMeshComponent> PrototypeBody;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Presentation") TObjectPtr<class UTextRenderComponent> AttackWarning;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Animation") EGeneratedEnemyState Behaviour = EGeneratedEnemyState::Patrol;
	int32 GoldReward = 0;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Animation") int32 Archetype = 1;
	UFUNCTION() void OnRep_Health();
	UFUNCTION(BlueprintImplementableEvent, Category = "Animation") void OnEnemyDamaged(float AppliedDamage, bool Defeated);
	UFUNCTION(BlueprintImplementableEvent, Category = "Animation") void OnEnemyAttack(bool Windup);
	void RestoreHealth(float Value);
	bool ConfigurePresentation(FString& Error);
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual float TakeDamage(float Damage, const FDamageEvent& Event, AController* EventInstigator, AActor* Causer) override;
	virtual void Tick(float DeltaSeconds) override;
private:
	float Decision = 0, Attack = 0, SearchTime = 0, RetryDelay = 0;
	FVector LastSeen = FVector::ZeroVector;
	TWeakObjectPtr<AGeneratedCampaignPlayer> WindupTarget;
	bool PatrolSide = false;
};

UCLASS()
class INVENTORYSYSTEM_API AGeneratedCampaignGameMode : public AGameModeBase
{
	GENERATED_BODY()
public:
	AGeneratedCampaignGameMode();
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Generation") TObjectPtr<ULevelModuleCatalog> Catalog;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Generation") FLevelSettings Settings;
	UPROPERTY(VisibleAnywhere, Category = "Generation") TObjectPtr<UStaticMesh> DefaultFloor;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campaign") FString SaveSlot = TEXT("GeneratedCampaign");
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Campaign|Actor Classes") TSubclassOf<AGeneratedLevelEnemy> EnemyClass;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Campaign|Actor Classes") TSubclassOf<AGeneratedLevelLoot> LootClass;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Campaign|Actor Classes") TSubclassOf<AGeneratedLevelControl> ControlClass;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Campaign|Actor Classes") TSubclassOf<class AGeneratedChargingPoint> ChargingPointClass;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Campaign|Actor Classes") TSubclassOf<AGeneratedShopTerminal> ShopClass;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Campaign|Actor Classes") TSubclassOf<class AGeneratedChest> ChestClass;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Campaign|Presentation") TObjectPtr<class UCampaignItemPresentation> ItemPresentation;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Itemisation") TObjectPtr<UItemCatalog> ItemCatalog;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<class ALevelBuilder> Builder;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) FString LastError;
	UPROPERTY() TArray<FLevelLayout> Approved;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TArray<TObjectPtr<AGeneratedCampaignPlayer>> Squad;
	UPROPERTY() TArray<FDroidGuestTransfer> GuestTransfers;
	UPROPERTY() TArray<FDroidReturnReceipt> GuestReceipts;
	UPROPERTY() FGuid CampaignId;
	UPROPERTY() TArray<FDroidCancellationReceipt> GuestCancellations;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) int32 Gold = 0;
	bool CreditGold(int32 Amount, FString& Error);
	bool EnsureCampaignIdentity(FString& Error);
	static bool ValidateFreshCampaignSlot(const FString& Slot, FString& Error);
	static bool InspectPendingEvacuation(const FString& Slot, FEvacuationRecoveryInspection& Out, FString& Error);
	bool CancelGuestTransfer(AGeneratedCampaignController* Host, UGeneratedDroidProfile& Profile, FDroidCancellationReceipt& Receipt, FString& Error);
	bool CancelGuestOffer(AGeneratedCampaignController* Host, AGeneratedCampaignController* Guest, FString& Error);
	virtual void StartPlay() override;
	virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
	virtual void PreLogin(const FString& Options, const FString& Address, const FUniqueNetIdRepl& UniqueId, FString& ErrorMessage) override;
	virtual void Logout(AController* Exiting) override;
	virtual void RestartPlayer(AController* Controller) override;
	virtual void Tick(float DeltaSeconds) override;
	UFUNCTION(BlueprintCallable) bool AdvanceBase();
	UFUNCTION(BlueprintCallable) bool SaveCampaign();
	UFUNCTION(BlueprintCallable) bool LoadCampaign();
	bool SaveManualCampaign(int32 Slot);
	bool LoadManualCampaign(int32 Slot);
	bool SaveAutosave();
	bool LoadAutosave(int32 Slot);
	bool DescribeSaveSlot(bool Automatic, int32 Slot, FString& Description);
	bool ChangeAutosaveInterval(FString& Error);
	int32 ManualSlot = 1;
	int32 AutosaveSlot = 1;
	int32 AutosaveMinutes = 10;
	UFUNCTION(BlueprintPure) bool IsLoading() const { return AwaitingNavigation; }
	bool IsEscapeArmed() const { return EscapeCountdown.GetState() == EBaseEscapeCountdownState::Armed; }
	FString DemolitionCountdownText() const;
	bool SwitchDroid(AGeneratedCampaignController* Controller, int32 Slot);
	bool ImportGuest(AGeneratedCampaignController* Host, class UGeneratedDroidProfile& Profile, int32 Slot, FString& Error);
	bool ReturnGuest(AGeneratedCampaignController* Host, const FGuid& TransferId, FDroidReturnReceipt& Receipt, FString& Error);
	bool ExportSquadMember(AGeneratedCampaignController* Host, int32 Slot, FGuid& ProfileId, FString& Error);
	bool RecoverSquadExport(AGeneratedCampaignController* Host, const FGuid& ProfileId, FString& Error);
	bool PrepareSessionLeave(AGeneratedCampaignController* Guest, int32 Epoch, const FGuid& ExpectedCampaign, const FGuid& ProfileId, const FGuid& TransferId, bool RetainLock, FString& Error);
	bool PrepareSessionEnd(AGeneratedCampaignController* Host, FString& Error);
	bool IsSessionEnding() const { return SessionEnding; }
	void AbortSessionEnd();
#if WITH_DEV_AUTOMATION_TESTS
	TFunction<void()> ExportAfterStagingForTest;
	TFunction<bool()> ExportAfterRetirementCommitForTest;
	bool FailEvacuationReadBackForTest = false;
	TFunction<void()> EvacuationAfterWriteForTest;
	TFunction<void()> EvacuationAfterInspectionForTest;
	TFunction<void()> EvacuationAfterStagingForTest;
#endif
	bool ApproveGuestOffer(AGeneratedCampaignController* Host, AGeneratedCampaignController* Guest, int32 Slot, FString& Error);
	bool DeliverGuestReturn(AGeneratedCampaignController* Host, AGeneratedCampaignController* Guest, FString& Error);
	void CancelDroidLift(AGeneratedCampaignPlayer* Droid);
	bool EnsureSquad(AGeneratedCampaignPlayer* Leader, const class AGeneratedLevel& Level);
	bool Populate(class AGeneratedLevel* Level);
private:
	friend class AGeneratedCampaignController;
	friend class AGeneratedCampaignPlayer;
#if WITH_DEV_AUTOMATION_TESTS
	friend class FDroidAIExecutionTest;
	friend class FCampaignChestUITest;
	friend class FCampaignLoopTest;
#endif
	bool PrepareDemolitionPlacement(AGeneratedCampaignController* Controller, const FGuid& DroidId, int32 BagSlot,
		const FGuid& ItemId, int32 Seconds, FVector& FloorLocation, FString& Error) const;
	bool PlantDemolitionCharge(AGeneratedCampaignController* Controller, const FGuid& DroidId, int32 BagSlot,
		const FGuid& ItemId, int32 Seconds, FString& Error);
	bool AssessEntrancePresence(TArray<FGuid>& PresentDroids, FString& Error) const;
	bool CheckSquadLiftClear(FString& Error) const;
	bool CheckDemolitionEvacuationReady(FString& Error) const;
	void ReleaseNetworkGuest(AGeneratedCampaignController* Controller);
	FCampaignAutosaveSettingsStore AutosaveSettings;
	int32 SaveSequence = 0;
	FString SaveChecksum;
	FString StartupError;
	TMap<int32, TPair<int32, FString>> ManualGenerations;
	TMap<int32, TPair<int32, FString>> AutosaveGenerations;
	float AutosaveElapsed = 0;
	FBaseEscapeCountdown EscapeCountdown;
	UPROPERTY() F_InventoryItem PlantedDemolitionCharge;
	TWeakObjectPtr<AActor> PlantedDemolitionActor;
	TArray<FGuid> SquadAtDetonation;
	TArray<FGuid> EntrancePresenceAtDetonation;
	FGuid ControlledDroidAtDetonation;
	float ControlledHealthAtDetonation = 0;
	FBaseDetonationAssessment DetonationAssessment;
	bool HasDetonationPresence = false;
	TMap<TWeakObjectPtr<class ALevelLiftLink>, TWeakObjectPtr<AGeneratedCampaignPlayer>> EscapeLiftApproaches;
	bool AwaitingNavigation = false;
	bool StartSquadSmoke = false;
	bool AllowListenTest = false;
	bool FreshCampaignRequested = false;
	bool GeneratorRoomPrototype = false;
	bool SessionEnding = false;
	float NavigationWait = 0;
#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
	void TickListenSmoke();
	void TickEscapeMovementSmoke();
	void TickDemolitionPlantSmoke();
	int32 DemolitionPlantSmokePhase = 0;
	double DemolitionPlantSmokeStarted = 0;
	bool ManualSmokeStarted = false;
	bool EscapeSaveSmokeStarted = false;
	int32 EscapeMovementSmokePhase = 0;
	int32 EscapeMovementDestinationRoom = INDEX_NONE;
	bool EscapeMovementSawLiftRide = false;
	bool EscapeMovementSawLiftQueue = false;
	bool EscapeMovementTestedOrders = false;
	int32 EscapeMovementQueueRideMask = 0;
	double EscapeMovementSmokeStarted = 0;
	double EscapeMovementInitialDistance = 0;
	double ListenSmokeNext = 0;
	int32 ListenSmokePhase = 0;
	TWeakObjectPtr<AGeneratedCampaignController> ListenSmokeGuest;
	TWeakObjectPtr<AGeneratedLevelLoot> ListenSmokeLoot;
	TWeakObjectPtr<AGeneratedLevelEnemy> ListenSmokeEnemy;
	TWeakObjectPtr<class ALevelMechanism> ListenSmokeLift;
	TMap<TWeakObjectPtr<AGeneratedCampaignController>, FVector> ListenMovementOrigins;
#endif
	UPROPERTY() TObjectPtr<UGeneratedCampaignSave> PendingRestore;
	AGeneratedCampaignController* PlayerController() const;
	void Report(const FString& Error);
	bool CanPublishCandidate(const FLevelLayout& Layout);
	bool PublishCandidate(class AGeneratedLevel* Level);
	void UpdateNetworkClaims();
	bool GuestSlotReady(AGeneratedCampaignController* Host, int32 Slot, FString& Error) const;
	void ApplyGuestSlot(int32 Slot, const FGeneratedDroidSave& State);
	bool WriteSave(UGeneratedCampaignSave* Save, int32 NextSequence = 0, bool EvacuationWrite = false);
	bool PrepareRestoreCandidate(UGeneratedCampaignSave* Save, class AGeneratedLevel*& Candidate, TArray<FLevelLayout>& Mission);
	bool CheckPendingEvacuationCandidate(bool Destination, FString& Error);
	bool RestoreCampaign(UGeneratedCampaignSave* Save, bool Manual);
	UGeneratedCampaignSave* Snapshot(class AGeneratedLevel* Level, bool AtEntrance);
	UGeneratedCampaignSave* CaptureSnapshot(class AGeneratedLevel* Level, bool AtEntrance, bool ForPreparedEvacuation);
	// The caller owns an uncommitted candidate and must revalidate before any later commit.
	bool PrepareLossFreeEvacuation(class AGeneratedLevel*& Candidate, UGeneratedCampaignSave*& Checkpoint, FString& Error);
	bool CompleteLossFreeEvacuation(FString& Error);
	bool RestoreEntities(class AGeneratedLevel* Level, const UGeneratedCampaignSave& Save);
	FTransform Entrance(const class AGeneratedLevel& Level) const;
};
