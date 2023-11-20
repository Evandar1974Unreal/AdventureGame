// Fill out your copyright notice in the Description page of Project Settings.


#include "InventoryHUD.h"
#include "HudLayout.h"


void AInventoryHUD::ReceiveDrawHUD(int32 SizeX, int32 SizeY)
{
	Super::ReceiveDrawHUD(SizeX, SizeY);
	if (bIsCrosshairHidden) { return; }
	DrawTexture(Crosshair, SizeX / 2 - Crosshair->GetSizeX() / 2, SizeY / 2 - Crosshair->GetSizeY() / 2, Crosshair->GetSizeX(), Crosshair->GetSizeY(), 0, 0, 1, 1, FLinearColor(1, 1, 1, 1));
}

void AInventoryHUD::BeginPlay()
{
	Super::BeginPlay();
	HudLayout = CreateWidget<UHudLayout>(GetWorld(), UHudLayout::StaticClass());
	HudLayout->AddToViewport();
}
