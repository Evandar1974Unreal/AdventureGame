// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GlobalValues.h"
#include "BaseUsableActor.h"
#include "ItemisationList.h"
#include "GameFramework/Actor.h"
#include "BaseWorldActor.generated.h"

UCLASS()
class INVENTORYSYSTEM_API ABaseWorldActor : public ABaseUsableActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	ABaseWorldActor();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WorldActor")
	FName ID = "None";
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WorldActor")
	int32 Amount =1;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WorldActor")
	bool bStartWithPhysicsEnabled = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WorldActor")
	F_InventoryItem InventoryItem;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Replicated, ReplicatedUsing = OnRep_WorldMesh, Category = "WorldActor")
	class UStaticMesh* WorldMesh = nullptr;
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "WorldActor")
	bool bIsSinglePlayer = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WorldActor")
	class UStaticMesh* nullMesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Replicated, ReplicatedUsing = OnRep_ActorMaterial, Category = "WorldActor")
	class UMaterial* ActorMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WorldActor")
	UDataTable* ItemList;

public:
	bool OnActorUsed_Implementation(APlayerController* PlayerController) override;


	void OnConstruction(const FTransform& Transform) override;

	bool LoadItemFromList();

	void UpdateItemAmount();

	UFUNCTION(Server,Reliable)
	void Server_InitiallizeItemData();
	UFUNCTION()
	void OnRep_WorldMesh();

	UFUNCTION()
	void OnRep_ActorMaterial();

	void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

};
