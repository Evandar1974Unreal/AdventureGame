// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UsableActorInterface.h"
#include "GameFramework/Actor.h"
#include "UsableActor.generated.h"

UCLASS()
class TESTPROJECT_API AUsableActor : public AActor, public IUsableActorInterface
{
	GENERATED_BODY()

public:	
	// Sets default values for this actor's properties
	AUsableActor();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UsableActor")
	class USceneComponent* Root;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UsableActor")
	class UStaticMeshComponent* StaticMesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UsableActor")
	bool bIsUsable;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UsableActor")
	FString Action;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UsableActor")
	FString Name;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UsableActor")
	bool bWasUsed;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UsableActor")
	class USoundCue* UseSound;

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

public:
	void OnConstruction(const FTransform& Transform) override;


	bool BeginOutlineFocus_Implementation() override;


	bool EndOutlineFocus_Implementation() override;


	bool GetIsActorUsable_Implementation() override;


	FString GetUseActionText_Implementation() override;


	bool OnActorUsed_Implementation(APlayerController* PlayerController) override;

};
