// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "PlayerMovementInterface.generated.h"

// This class does not need to be modified.
UINTERFACE(MinimalAPI)
class UPlayerMovementInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * 
 */
class INVENTORYSYSTEM_API IPlayerMovementInterface
{
	GENERATED_BODY()

	// Add interface functions to this class. This is the class that will be inherited to implement this interface.
public:

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Action")
	void Jump();
	virtual void Jump_Implementation() {};
			
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Action")
	void StopJumping();
	virtual void StopJumping_Implementation() {};

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Action")
	void Move(const struct FInputActionValue& Value);
	virtual void Move_Implementation(const struct FInputActionValue& Value) {};

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Action")
	void Look(const FInputActionValue& Value);
	virtual void Look_Implementation(const struct FInputActionValue& Value) {};
};
