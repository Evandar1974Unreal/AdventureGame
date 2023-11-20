// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "InventoryHUD.generated.h"

/**
 * 
 */
UCLASS()
class TESTPROJECT_API AInventoryHUD : public AHUD
{
	GENERATED_BODY()
	
	
public:
	void ReceiveDrawHUD(int32 SizeX, int32 SizeY);

	class UHudLayout* HudLayout = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crosshair")
	class UTexture2D* Crosshair = nullptr;
	bool bIsCrosshairHidden = false;

protected:
	void BeginPlay() override;

};
