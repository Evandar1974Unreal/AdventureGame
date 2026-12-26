// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TileSet.generated.h"

UCLASS()
class LEVELGENERATOR_API ATileSet : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	ATileSet();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (AllowPrivateAccess = true), Category = "Tiles")
	TArray<TSubclassOf<class AWallTile>> WallTiles;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (AllowPrivateAccess = true), Category = "Tiles")
	TArray<TSubclassOf<class AFloorTile>> FloorTiles;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (AllowPrivateAccess = true), Category = "Tiles")
	TArray<class ADoorTile*> DoorTiles;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tiles")
	TArray<TSubclassOf<class ADoorTile>> DoorTileClasses;
public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

};
