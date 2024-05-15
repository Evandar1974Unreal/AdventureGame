// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UsableActorInterface.h"
#include "GameFramework/Actor.h"
#include "InventorySystem/Public/GlobalValues.h"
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

	UPROPERTY(Replicated, EditAnywhere, BlueprintReadWrite, Category = "UsableActor")
	bool bIsUsable = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UsableActor")
	FText Action;
	UPROPERTY(Replicated, EditAnywhere, BlueprintReadWrite, Category = "UsableActor")
	FName ActorName;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, ReplicatedUsing = OnRep_WasUsed, Category = "UsableActor")
	bool bWasUsed = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UsableActor")
	class USoundCue* UsedSound;

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	UFUNCTION()
	void OnRep_WasUsed();

	bool OnWasUsed();

public:
	void OnConstruction(const FTransform& Transform) override;


	bool BeginOutlineFocus_Implementation() override;


	bool EndOutlineFocus_Implementation() override;


	bool GetIsActorUsable_Implementation() override;


	FText GetUseActionText_Implementation() override;


	bool OnActorUsed_Implementation(APlayerController* PlayerController) override;


	void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

};
