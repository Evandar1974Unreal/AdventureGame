// Fill out your copyright notice in the Description page of Project Settings.


#include "TestProjectCharacter.h"

// Sets default values
ATestProjectCharacter::ATestProjectCharacter()
{
 	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

}

// Called when the game starts or when spawned
void ATestProjectCharacter::BeginPlay()
{
	Super::BeginPlay();
	
}

// Called every frame
void ATestProjectCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

// Called to bind functionality to input
void ATestProjectCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

}

