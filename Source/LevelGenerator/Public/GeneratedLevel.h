#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LevelRecipe.h"
#include "GeneratedLevel.generated.h"

UCLASS()
class LEVELGENERATOR_API AGeneratedLevel : public AActor
{
	GENERATED_BODY()
public:
	AGeneratedLevel();
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) FLevelLayout Layout;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TArray<TObjectPtr<class ALevelMechanism>> Mechanisms;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TArray<TObjectPtr<AActor>> GameplayActors;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) int32 ProgressFlags = 0;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) bool bReady = false;
	bool Build(const FLevelLayout& InLayout, const ULevelModuleCatalog& Catalog, FString& Error, bool GeometryOnly = false);
	FVector PlacementLocation(const FLevelPlacement& Placement) const;
	bool ContainsUprightCapsule(int32 RoomIndex, const FVector& WorldCenter, double Radius, double HalfHeight) const;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tiles")
	TArray<TSubclassOf<class ATileSet>> Tilesets;
private:
	bool bGeometryOnly = false;
	UPROPERTY() TObjectPtr<class UInstancedStaticMeshComponent> Structure;
	UPROPERTY() TArray<TObjectPtr<class UInstancedStaticMeshComponent>> Details;
	UPROPERTY() TObjectPtr<class ALevelNavigationBounds> NavigationBounds;
	UPROPERTY() TObjectPtr<class ALevelNavigationData> NavigationData;
	void Box(const FVector& Center, const FVector& Size, const FRotator& Rotation = FRotator::ZeroRotator);
	void Passage(const FLevelLink& Link);
};
