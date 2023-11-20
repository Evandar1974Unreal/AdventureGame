// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "DroidCharacter.h"
#include "AdventureGameCharacter.generated.h"

/**
 * 
 */
UCLASS()
class TESTPROJECT_API AAdventureGameCharacter : public ADroidCharacter
{
	GENERATED_BODY()
public:
	AAdventureGameCharacter();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DroidComponent")
	class UCameraComponent* FollowCamera = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DroidComponent")
	class USpringArmComponent* CameraBoom = nullptr;
};
