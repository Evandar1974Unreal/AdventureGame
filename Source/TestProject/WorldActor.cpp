// Fill out your copyright notice in the Description page of Project Settings.
#include "WorldActor.h"
#include "UsableActor.h"


// Sets default values
AWorldActor::AWorldActor()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

}

// Called when the game starts or when spawned
void AWorldActor::BeginPlay()
{
	Super::BeginPlay();
	
}

// Called every frame
void AWorldActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

void AWorldActor::OnConstruction(const FTransform& Transform)
{

}

bool AWorldActor::LoadItemFromList()
{
	return false;
}

void AWorldActor::UpdateItemAmount()
{

}

void AWorldActor::Server_InitiallizeItemDate()
{

}

void AWorldActor::OnRep_WorldMesh()
{
	StaticMesh->SetStaticMesh(WorldMesh);
}

void AWorldActor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	throw std::logic_error("The method or operation is not implemented.");
}

bool AWorldActor::OnActorUsed_Implementation(APlayerController* PlayerController)
{
	return false;
}

FString AWorldActor::GetUseActionText_Implementation()
{
	return FString();
}

bool AWorldActor::GetIsActorUsable_Implementation()
{
	return false;
}

bool AWorldActor::EndOutlineFocus_Implementation()
{
	return false;
}

bool AWorldActor::BeginOutlineFocus_Implementation()
{
	return false;
}

