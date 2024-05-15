// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CharacterInfoFrame.generated.h"

/**
 * 
 */
UCLASS()
class INVENTORYSYSTEM_API UCharacterInfoFrame : public UUserWidget
{
	GENERATED_BODY()
	
protected:
	void NativeConstruct() override;

	void NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation) override;

	FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

public:
	UFUNCTION(BlueprintCallable)
	FText GetNameText();
	UFUNCTION(BlueprintCallable)
	float GetHealthPercent();
	UFUNCTION(BlueprintCallable)
	FText GetHealthText();

	class AMainGamePlayerController* ControllerReference;
	FVector2D DragOffset;




	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UCanvasPanel* CanvasPanel;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UHorizontalBox* HorizontalBox;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class USizeBox* PicSizeBox;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UImage* PicImage;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class USizeBox* NameSizeBox;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UOverlay* NameOverlay;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UTextBlock* NameText;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UImage* NameImage;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class USizeBox* HealthSizeBox;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UProgressBar* HealthBar;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class USizeBox* HealthTextSizeBox;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UTextBlock* HealthText;

};
