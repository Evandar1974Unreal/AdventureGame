// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "Templates/SharedPointer.h"
#include "MainInventoryHUD.generated.h"

/**
 * 
 */
UCLASS()
class INVENTORYSYSTEM_API AMainInventoryHUD : public AHUD
{
	GENERATED_BODY()
	
	
public:
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "HUD")
	TSubclassOf<UUserWidget> HudLayout;


	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crosshair")
	class UTexture2D* Crosshair;
	bool bIsCrosshairHidden = false;

	class UHudLayoutWidget* HudLayoutInstance;

	void DrawHUD() override;


	void PreInitializeComponents() override;

protected:



	void BeginPlay() override;

};
