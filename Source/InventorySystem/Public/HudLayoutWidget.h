// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "HudLayoutWidget.generated.h"

/**
 * 
 */
UCLASS()
class INVENTORYSYSTEM_API UHudLayoutWidget : public UUserWidget
{
	GENERATED_BODY()
public:
	UHudLayoutWidget(const FObjectInitializer& ObjectInitializer);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HudLayout", meta = (BindWidget))
	class UCanvasPanel* CanvasPanel;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HudLayout", meta = (BindWidget))
	class UInventoryLayoutWidget* Inventory;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HudLayout", meta = (BindWidget))
	class UTextBlock* Controlls;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HudLayout", meta = (BindWidget))
	class UInteractiveTextWidget* InteractiveText;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HudLayout", meta = (BindWidget))
	class UCharacterInfoFrame* PlayerFrame;



protected:
	void NativeConstruct() override;

};
