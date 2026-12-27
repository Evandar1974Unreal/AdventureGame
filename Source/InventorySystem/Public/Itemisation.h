#pragma once

#include "CoreMinimal.h"
#include "GlobalValues.h"
#include "Engine/DataAsset.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Components/ActorComponent.h"
#include "LevelRecipe.h"
#include "Itemisation.generated.h"

USTRUCT(BlueprintType)
struct FItemDefinition
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Id;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FText Name;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) E_EquipmentSlot Slot = E_EquipmentSlot::ES_Weapon;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) EItemWeaponFamily Family = EItemWeaponFamily::None;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 UnlockTier = 1;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Damage = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Armour = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Range = 160;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Interval = 0.6f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float EnergyCost = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Pellets = 1;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Magazine = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<EItemPerk> Pool;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UTexture2D> Icon;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UStaticMesh> Mesh;
};

UCLASS(BlueprintType)
class INVENTORYSYSTEM_API UItemCatalog : public UDataAsset
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Version = 1;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FItemDefinition> Definitions;
	bool Validate(FString& Error) const;
	FString Fingerprint() const;
	UFUNCTION(BlueprintCallable, Category="Itemisation") static UItemCatalog* CreateDefault(UObject* Outer);
};

USTRUCT(BlueprintType)
struct FItemEquipmentStats
{
	GENERATED_BODY()
	UPROPERTY(BlueprintReadOnly) float Armour = 0;
	UPROPERTY(BlueprintReadOnly) int32 Strength = 10;
	UPROPERTY(BlueprintReadOnly) int32 Dexterity = 10;
	UPROPERTY(BlueprintReadOnly) float Capacity = 100;
	UPROPERTY(BlueprintReadOnly) float Recharge = 5;
	UPROPERTY(BlueprintReadOnly) float SensorRange = 1200;
};

UCLASS()
class INVENTORYSYSTEM_API UItemisationLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
public:
	UFUNCTION(BlueprintCallable, Category="Itemisation") static bool RollItem(UItemCatalog* Catalog, FName Definition, int64 Seed, int32 Tier, E_Quality Quality, F_InventoryItem& Item, FString& Error);
	UFUNCTION(BlueprintCallable, Category="Itemisation") static bool RollLoot(UItemCatalog* Catalog, const FLevelRecipe& Recipe, int32 PlacementId, F_InventoryItem& Item, FString& Error);
	UFUNCTION(BlueprintPure, Category="Itemisation") static FText DescribeItem(const F_InventoryItem& Item);
	UFUNCTION(BlueprintPure, Category="Itemisation") static FLinearColor QualityColour(E_Quality Quality);
	UFUNCTION(BlueprintPure, Category="Itemisation") static FItemEquipmentStats EvaluateEquipment(const TArray<F_InventoryItem>& Equipment, int32 ExcludeSlot = -1);
	static bool ValidateItem(const F_InventoryItem& Item, const UItemCatalog& Catalog, FString& Error);
	static bool CanEquip(const F_InventoryItem& Item, int32 Slot, const TArray<F_InventoryItem>& Equipment, FString& Error);
	static F_ToolTipInfo MakeToolTip(const F_InventoryItem& Item);
	static F_ToolTipInfo ResolveToolTip(const F_ItemInformation& Info, const class UBaseInventoryComponent* Inventory);
	static bool SameItem(const F_InventoryItem& A, const F_InventoryItem& B);
	static bool CanStack(const F_InventoryItem& A, const F_InventoryItem& B);
};

UCLASS(ClassGroup=(Inventory), meta=(BlueprintSpawnableComponent))
class INVENTORYSYSTEM_API UItemEquipmentComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	UItemEquipmentComponent();
	UPROPERTY(Replicated, VisibleAnywhere, BlueprintReadOnly) TArray<F_InventoryItem> Equipment;
	UPROPERTY(Replicated, VisibleAnywhere, BlueprintReadOnly) float Energy = 100;
	UPROPERTY(Replicated, VisibleAnywhere, BlueprintReadOnly) float AttackWait = 0;
	UPROPERTY(Replicated, VisibleAnywhere, BlueprintReadOnly) float ReloadWait = 0;
	UFUNCTION(BlueprintCallable) bool BindEquipmentInventory(class UBaseInventoryComponent* Inventory);
	UFUNCTION(BlueprintCallable) bool EquipFromBag(class UBaseInventoryComponent* Bag, int32 Index);
	UFUNCTION(BlueprintCallable) bool UnequipToBag(class UBaseInventoryComponent* Bag, int32 Slot);
	UFUNCTION(BlueprintCallable) bool Attack(FVector Origin, FVector Direction, AController* Instigator);
	UFUNCTION(BlueprintCallable) bool Reload();
	UFUNCTION(BlueprintCallable) void Supply();
	UFUNCTION(BlueprintPure) FItemEquipmentStats Stats() const;
	float Mitigate(float Damage) const;
	virtual void TickComponent(float Delta, ELevelTick Type, FActorComponentTickFunction* Function) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	UPROPERTY(BlueprintReadOnly) FString LastError;
private:
	UPROPERTY() TObjectPtr<class UBaseInventoryComponent> EquipmentInventory;
	void RefreshEquipment();
	void CommitWeapon();
	bool Fail(const FString& Error);
};
