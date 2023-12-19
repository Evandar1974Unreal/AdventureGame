// Fill out your copyright notice in the Description page of Project Settings.


#include "UsableActor.h"

// Sets default values
AUsableActor::AUsableActor()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	//PrimaryActorTick.bCanEverTick = true;

}

// Called when the game starts or when spawned
void AUsableActor::BeginPlay()
{
	//Super::BeginPlay();
	
}

// Called every frame
void AUsableActor::Tick(float DeltaTime)
{
	//Super::Tick(DeltaTime);

}

void AUsableActor::OnConstruction(const FTransform& Transform)
{
	//Super::OnConstruction(Transform);
	
}

bool AUsableActor::OnActorUsed_Implementation(APlayerController* PlayerController)
{
	return false;
}

FString AUsableActor::GetUseActionText_Implementation()
{
	return FString();
}

bool AUsableActor::GetIsActorUsable_Implementation()
{
	return false;
}

bool AUsableActor::EndOutlineFocus_Implementation()
{
	return false;
}

bool AUsableActor::BeginOutlineFocus_Implementation()
{
	return false;
}

