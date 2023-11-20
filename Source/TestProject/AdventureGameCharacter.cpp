// Fill out your copyright notice in the Description page of Project Settings.


#include "AdventureGameCharacter.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"

AAdventureGameCharacter::AAdventureGameCharacter()
{
	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	FollowCamera->SetupAttachment(CameraBoom);
	CameraBoom->SetupAttachment(RootComponent);
}
