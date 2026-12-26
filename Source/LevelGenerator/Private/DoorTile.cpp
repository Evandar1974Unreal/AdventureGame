// Fill out your copyright notice in the Description page of Project Settings.


#include "DoorTile.h"
#include "Components/StaticMeshComponent.h"

// Sets default values
ADoorTile::ADoorTile()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;
	DoorMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DoorMesh"));
	SetRootComponent(DoorMesh);
	DoorMesh->SetCollisionProfileName(TEXT("BlockAll"));

}

// Called when the game starts or when spawned
void ADoorTile::BeginPlay()
{
	Super::BeginPlay();
	
}

// Called every frame
void ADoorTile::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}
