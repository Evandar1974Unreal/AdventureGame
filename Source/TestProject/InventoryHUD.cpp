// Fill out your copyright notice in the Description page of Project Settings.


#include "InventoryHUD.h"
#include "HudLayout.h"



void AInventoryHUD::DrawHUD()
{
	Super::DrawHUD();
	FVector2D ScreenSize;
	if (GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->GetViewportSize(ScreenSize);
		DrawTexture(Crosshair, ScreenSize.X / 2 - Crosshair->GetSizeX() / 2, ScreenSize.Y / 2 - Crosshair->GetSizeY() / 2, Crosshair->GetSizeX(), Crosshair->GetSizeY(), 0, 0, 1, 1, FLinearColor(1, 1, 1, 1));
	}
}

void AInventoryHUD::PreInitializeComponents()
{
	Super::PreInitializeComponents();
	HudLayoutInstance = CreateWidget<UHudLayout>(GetWorld(), HudLayout);
}

void AInventoryHUD::BeginPlay()
{
	Super::BeginPlay();
	
	HudLayoutInstance->AddToViewport();
	
}

