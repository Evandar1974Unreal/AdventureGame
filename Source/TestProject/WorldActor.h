// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Globals.h"
#include "UsableActor.h"
#include "GameFramework/Actor.h"
#include "WorldActor.generated.h"

UCLASS()
class TESTPROJECT_API AWorldActor : public AUsableActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AWorldActor();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	FString ID;
	int32 Amount;
	bool bStartWithPhysicsEnabled;
	F_InventoryItem InventoryItem;
	UPROPERTY(Replicated, ReplicatedUsing = OnRep_WorldMesh)
	class UStaticMeshComponent* WorldMesh;
	bool bIsSinglePlayer;


public:
	bool BeginOutlineFocus_Implementation() override;


	bool EndOutlineFocus_Implementation() override;


	bool GetIsActorUsable_Implementation() override;


	FString GetUseActionText_Implementation() override;


	bool OnActorUsed_Implementation(APlayerController* PlayerController) override;


	void OnConstruction(const FTransform& Transform) override;

	bool LoadItemFromList();

	void UpdateItemAmount();

	void Server_InitiallizeItemDate();
	UFUNCTION()
	void OnRep_WorldMesh();


	void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

};
