#pragma once

#include "CoreMinimal.h"
#include "BaseUsableActor.h"
#include "Blueprint/UserWidget.h"
#include "LevelRecipe.h"
#include "GlobalValues.h"
#include "GeneratedShop.generated.h"

USTRUCT()
struct FGeneratedShopEntry
{
	GENERATED_BODY()
	UPROPERTY() F_InventoryItem Item;
	UPROPERTY() int32 Price = 0;
	UPROPERTY() bool Buyback = false;
};

UCLASS()
class INVENTORYSYSTEM_API AGeneratedShopTerminal : public ABaseUsableActor
{
	GENERATED_BODY()
public:
	AGeneratedShopTerminal();
	UPROPERTY() TObjectPtr<class AGeneratedLevel> Level;
	UPROPERTY() TArray<FGeneratedShopEntry> Stock;
	bool InitializeStock(class UItemCatalog* Catalog, const FLevelRecipe& Recipe, FString& Error);
	bool Buy(class AGeneratedCampaignController* PC, int32 Index, const FGuid& Identity, FString& Error);
	bool Sell(class AGeneratedCampaignController* PC, int32 Index, const FGuid& Identity, FString& Error);
	bool CanTrade(const class AGeneratedCampaignController* PC, FString& Error) const;
	static bool Placement(const FLevelLayout& Layout, FTransform& Transform);
	virtual bool OnActorUsed_Implementation(APlayerController* Controller) override;
};

UCLASS()
class INVENTORYSYSTEM_API UGeneratedShopWidget : public UUserWidget
{
	GENERATED_BODY()
public:
	void InitializeShop(AGeneratedShopTerminal* Terminal);
protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual FReply NativeOnPreviewKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;
	virtual void NativeTick(const FGeometry& Geometry, float DeltaSeconds) override;
private:
	UPROPERTY() TObjectPtr<AGeneratedShopTerminal> Shop;
	UPROPERTY() TObjectPtr<class UTextBlock> Summary;
	UPROPERTY() TObjectPtr<class UTextBlock> StockText;
	UPROPERTY() TObjectPtr<class UTextBlock> BagText;
	UPROPERTY() TObjectPtr<class UTextBlock> Result;
	int32 StockIndex = 0;
	int32 BagIndex = 0;
	FGuid StockIdentity;
	FGuid BagIdentity;
	TWeakObjectPtr<class AGeneratedCampaignPlayer> BoundDroid;
	void Refresh();
	UFUNCTION() void PreviousStock();
	UFUNCTION() void NextStock();
	UFUNCTION() void PreviousBag();
	UFUNCTION() void NextBag();
	UFUNCTION() void Buy();
	UFUNCTION() void Sell();
	UFUNCTION() void Close();
};

class INVENTORYSYSTEM_API FGeneratedEconomy
{
public:
	static bool Roll(const FLevelRecipe& Recipe, class UItemCatalog* Catalog, const FString& Domain, int32 Index, F_InventoryItem& Item, FString& Error, FName RequiredDefinition = NAME_None);
	static bool DemolitionCharge(const FLevelRecipe& Recipe, const FString& Domain, int32 Index, F_InventoryItem& Item, FString& Error);
	static int32 BuyPrice(const F_InventoryItem& Item);
};
