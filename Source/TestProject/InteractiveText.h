// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/CanvasPanel.h"
#include "Components/HorizontalBox.h"
#include "Components/TextBlock.h"
#include "Layout/Visibility.h"
#include "InteractiveText.generated.h"

/**
 * 
 */
UCLASS()
class TESTPROJECT_API UInteractiveText : public UUserWidget
{
	GENERATED_BODY()
	UInteractiveText(const FObjectInitializer& ObjectInitializer);
	public:
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InteractiveText")
		class UCanvasPanel* CanvasPanel = nullptr;
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InteractiveText")
		class UHorizontalBox* HorizontalBox = nullptr;
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InteractiveText")
		class UTextBlock* TextBlock1 = nullptr;
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InteractiveText")
		class UTextBlock* TextBlock2 = nullptr;
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InteractiveText")
		class UTextBlock* TextBlock3 = nullptr;
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InteractiveText")
		class UTextBlock* InteractiveText = nullptr;

		
		ESlateVisibility GetVisibility() const;

		FString Message;
		class UInventoryManagementComponent* InventoryManagementReference = nullptr;
		ESlateVisibility Visibility = ESlateVisibility::Hidden;

protected:
	void NativeConstruct() override;

};
