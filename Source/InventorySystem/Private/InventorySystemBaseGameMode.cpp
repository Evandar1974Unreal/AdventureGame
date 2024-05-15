// Copyright Epic Games, Inc. All Rights Reserved.

#include "InventorySystemBaseGameMode.h"
#include "BaseCharacter.h"
#include "UObject/ConstructorHelpers.h"

AInventorySystemBaseGameMode::AInventorySystemBaseGameMode()
{
	// set default pawn class to our Blueprinted character
	static ConstructorHelpers::FClassFinder<APawn> PlayerPawnBPClass(TEXT("/Game/Characters/Droid/BP_Droid"));
	if (PlayerPawnBPClass.Class != NULL)
	{
		DefaultPawnClass = PlayerPawnBPClass.Class;
	}
}
