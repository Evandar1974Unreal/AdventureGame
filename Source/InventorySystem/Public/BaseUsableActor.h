// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UsableInterface.h"
#include "GameFramework/Actor.h"
#include "GlobalValues.h"
#include "BaseUsableActor.generated.h"

UCLASS()
class INVENTORYSYSTEM_API ABaseUsableActor : public AActor, public IUsableInterface
{
	GENERATED_BODY()

public:	
	// Sets default values for this actor's properties
	ABaseUsableActor();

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
