// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WallTile.generated.h"

UCLASS()
class LEVELGENERATOR_API AWallTile : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AWallTile();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (AllowPrivateAccess = true), Category = "Mesh")
	class UStaticMeshComponent* WallMesh;
public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

};
