// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "Templates/SharedPointer.h"
#include "InventoryHUD.generated.h"

/**
 * 
 */
UCLASS()
class TESTPROJECT_API AInventoryHUD : public AHUD
{
	GENERATED_BODY()
	
	
public:
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "HUD")
	TSubclassOf<UUserWidget> HudLayout;


	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crosshair")
	class UTexture2D* Crosshair;
	bool bIsCrosshairHidden = false;

	class UHudLayout* HudLayoutInstance;

	void DrawHUD() override;


	void PreInitializeComponents() override;

protected:



	void BeginPlay() override;

};
