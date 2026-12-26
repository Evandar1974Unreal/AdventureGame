#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/HUD.h"
#include "GameFramework/SaveGame.h"
#include "BaseUsableActor.h"
#include "BaseWorldActor.h"
#include "LevelRecipe.h"
#include "GeneratedCampaign.generated.h"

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
};

UCLASS()
class INVENTORYSYSTEM_API UGeneratedCampaignSave : public USaveGame
{
	GENERATED_BODY()
public:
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
	bool Seal(FString& Error);
	bool Validate(FString& Error);
};

UCLASS()
class INVENTORYSYSTEM_API AGeneratedCampaignPlayer : public ACharacter
{
	GENERATED_BODY()
public:
	AGeneratedCampaignPlayer();
	UPROPERTY(VisibleAnywhere) TObjectPtr<class UCameraComponent> Camera;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) float Health = 100;
	virtual void SetupPlayerInputComponent(UInputComponent* Component) override;
	virtual void Tick(float DeltaSeconds) override;
	virtual float TakeDamage(float Damage, const FDamageEvent& Event, AController* EventInstigator, AActor* Causer) override;
	void ResetMovement();
private:
	float Forward = 0, Right = 0;
	void ForwardDown(); void ForwardUp(); void BackDown(); void BackUp();
	void RightDown(); void RightUp(); void LeftDown(); void LeftUp();
	void Yaw(float Value); void Pitch(float Value);
	void Use(); void Fire(); void Save(); void Load();
};

UCLASS()
class INVENTORYSYSTEM_API AGeneratedCampaignController : public APlayerController
{
	GENERATED_BODY()
public:
	AGeneratedCampaignController();
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<class UBaseInventoryComponent> Inventory;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) FString Status;
	void Message(const FString& Text, bool bError = false);
	bool AddLoot(const F_InventoryItem& Item);
	virtual void BeginPlay() override;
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
	virtual bool OnActorUsed_Implementation(APlayerController* Controller) override;
};

UCLASS()
class INVENTORYSYSTEM_API AGeneratedLevelLoot : public ABaseWorldActor
{
	GENERATED_BODY()
public:
	AGeneratedLevelLoot();
	UPROPERTY() int32 StableId = 0;
	void Configure(int32 Variant);
	virtual bool OnActorUsed_Implementation(APlayerController* Controller) override;
};

UCLASS()
class INVENTORYSYSTEM_API AGeneratedLevelEnemy : public ACharacter
{
	GENERATED_BODY()
public:
	AGeneratedLevelEnemy();
	UPROPERTY() int32 StableId = 0;
	UPROPERTY() float Health = 30;
	UPROPERTY() FVector Home = FVector::ZeroVector;
	void RestoreHealth(float Value);
	virtual float TakeDamage(float Damage, const FDamageEvent& Event, AController* EventInstigator, AActor* Causer) override;
	virtual void Tick(float DeltaSeconds) override;
private:
	float Decision = 0, Attack = 0;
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
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<class ALevelBuilder> Builder;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) FString LastError;
	UPROPERTY() TArray<FLevelLayout> Approved;
	virtual void StartPlay() override;
	virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
	virtual void RestartPlayer(AController* Controller) override;
	virtual void Tick(float DeltaSeconds) override;
	UFUNCTION(BlueprintCallable) bool AdvanceBase();
	UFUNCTION(BlueprintCallable) bool SaveCampaign();
	UFUNCTION(BlueprintCallable) bool LoadCampaign();
	UFUNCTION(BlueprintPure) bool IsLoading() const { return AwaitingNavigation; }
	bool Populate(class AGeneratedLevel* Level);
private:
	int32 SaveSequence = 0;
	bool AwaitingNavigation = false;
	float NavigationWait = 0;
	UPROPERTY() TObjectPtr<UGeneratedCampaignSave> PendingRestore;
	AGeneratedCampaignController* PlayerController() const;
	void Report(const FString& Error);
	bool WriteSave(UGeneratedCampaignSave* Save);
	UGeneratedCampaignSave* Snapshot(class AGeneratedLevel* Level, bool AtEntrance);
	bool RestoreEntities(class AGeneratedLevel* Level, const UGeneratedCampaignSave& Save);
	FTransform Entrance(const class AGeneratedLevel& Level) const;
};
