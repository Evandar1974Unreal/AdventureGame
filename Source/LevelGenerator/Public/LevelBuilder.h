// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TileSet.h"
#include "LevelBuilder.generated.h"

UCLASS()
class LEVELGENERATOR_API ALevelBuilder : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	ALevelBuilder();
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level Generation")
	TArray<TSubclassOf<ATileSet>> TileSets;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level Generation")
	int32 LevelWidth;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level Generation")
	int32 LevelHeight;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level Generation")
	int32 TileSize;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level Generation")
	int32 Seed;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level Generation")
	float LevelDificulty;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level Generation")
	int32 MaxRooms;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level Generation")
	int32 PuzzleDificulty;
	AActor* GenerateLevel();

	AActor* GenerateLevel(int32 Seed);


protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

};
