#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpectatorPawn.h"
#include "Blueprint/UserWidget.h"
#include "Itemisation.h"
#include "EquipmentMuseum.generated.h"

class UTextBlock;

UCLASS()
class INVENTORYSYSTEM_API AEquipmentPedestal : public AActor
{
	GENERATED_BODY()
public:
	AEquipmentPedestal();
	UPROPERTY(VisibleAnywhere) TObjectPtr<class UStaticMeshComponent> Plinth;
	UPROPERTY(VisibleAnywhere) TObjectPtr<class UStaticMeshComponent> DisplayMesh;
	UPROPERTY(VisibleAnywhere) TObjectPtr<class UTextRenderComponent> Label;
	UPROPERTY(VisibleAnywhere) FName DefinitionId;
	void Configure(const FItemDefinition& Definition);
};

UCLASS()
class INVENTORYSYSTEM_API AEquipmentMuseumPawn : public ASpectatorPawn
{
	GENERATED_BODY()
public:
	AEquipmentMuseumPawn();
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
};

UCLASS()
class INVENTORYSYSTEM_API UEquipmentInspectionWidget : public UUserWidget
{
	GENERATED_BODY()
public:
	bool ShowDefinition(const FItemDefinition& Definition, const F_InventoryItem& Example);
protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
private:
	UPROPERTY() TObjectPtr<UTextBlock> Details;
	UFUNCTION() void CloseInspection();
};

UCLASS()
class INVENTORYSYSTEM_API AEquipmentMuseumController : public APlayerController
{
	GENERATED_BODY()
public:
	virtual void SetupInputComponent() override;
	virtual void BeginPlay() override;
	bool Inspect(FName DefinitionId);
	void CloseInspection();
	UFUNCTION(Exec) void EquipmentMuseumSmoke();
private:
	UPROPERTY() TObjectPtr<UEquipmentInspectionWidget> Inspection;
	void InspectAimed();
};

UCLASS()
class INVENTORYSYSTEM_API AEquipmentMuseumGameMode : public AGameModeBase
{
	GENERATED_BODY()
public:
	AEquipmentMuseumGameMode();
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Museum") TObjectPtr<UItemCatalog> Catalog;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Museum") TArray<TObjectPtr<AEquipmentPedestal>> Pedestals;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Museum") FString LastError;
	virtual void StartPlay() override;
	virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
	bool BuildExhibits();
private:
	UPROPERTY() TArray<TObjectPtr<AActor>> MuseumActors;
};
