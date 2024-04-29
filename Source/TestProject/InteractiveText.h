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
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InteractiveText", meta = (BindWidget))
		class UCanvasPanel* CanvasPanel;
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InteractiveText", meta = (BindWidget))
		class UHorizontalBox* HorizontalBox;
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InteractiveText", meta = (BindWidget))
		class UTextBlock* TextBlock1 = nullptr;
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InteractiveText", meta = (BindWidget))
		class UTextBlock* TextBlock2 = nullptr;
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InteractiveText", meta = (BindWidget))
		class UTextBlock* TextBlock3 = nullptr;
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InteractiveText", meta = (BindWidget))
		class UTextBlock* InteractiveText = nullptr;

		UFUNCTION(BlueprintCallable, Category = "InteractiveText")
		ESlateVisibility GetTextVisibility();
		UFUNCTION(BlueprintCallable, Category = "InteractiveText")
		FText GetMessage();


		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InteractiveText")
		FText Message;

		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InteractiveText")
		class UInventoryManagementComponent* InventoryManagementReference = nullptr;

		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InteractiveText")
		ESlateVisibility TextVisibility = ESlateVisibility::Hidden;

protected:
	void NativeConstruct() override;

};
