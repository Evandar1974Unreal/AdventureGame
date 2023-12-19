// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "HudLayout.generated.h"

/**
 * 
 */
UCLASS()
class TESTPROJECT_API UHudLayout : public UUserWidget
{
	GENERATED_BODY()
public:
	UHudLayout(const FObjectInitializer& ObjectInitializer);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HudLayout")
	class UCanvasPanel* CanvasPanel = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HudLayout")
	class UInventoryLayout* Inventory = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HudLayout")
	class UInteractiveText* InteractiveText = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HudLayout")
	class UPlayerFrame* PlayerFrame = nullptr;

};
