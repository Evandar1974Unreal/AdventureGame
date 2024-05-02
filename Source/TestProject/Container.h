// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ContainerSlot.h"
#include "Components/GridPanel.h"
#include "Blueprint/UserWidget.h"
#include "Container.generated.h"

/**
 *
 */
UCLASS()
class TESTPROJECT_API UContainer : public UUserWidget
{
	GENERATED_BODY()

	UContainer(const FObjectInitializer& ObjectInitializer);
public:

	UPROPERTY(Meta = (BindWidget), BlueprintReadWrite, Category = "Container")
	class UCanvasPanel* CanvasPanel;
	UPROPERTY(Meta = (BindWidget), BlueprintReadWrite, Category = "Container")
	class UBorder* OuterBorder;
	UPROPERTY(Meta = (BindWidget), BlueprintReadWrite, Category = "Container")
	class USizeBox* SizeBox;
	UPROPERTY(Meta = (BindWidget), BlueprintReadWrite, Category = "Container")
	class UVerticalBox* VerticalBox;
	UPROPERTY(Meta = (BindWidget), BlueprintReadWrite, Category = "Container")
	class UBorder* TitleBorder;
	UPROPERTY(Meta = (BindWidget), BlueprintReadWrite, Category = "Container")
	class UHorizontalBox* TitleBox;
	UPROPERTY(Meta = (BindWidget), BlueprintReadWrite, Category = "Container")
	class UTextBlock* Title;
	UPROPERTY(Meta = (BindWidget), BlueprintReadWrite, Category = "Container")
	class USizeBox* CloseButtonSize;
	UPROPERTY(Meta = (BindWidget), BlueprintReadWrite, Category = "Container")
	class UButton* CloseButton;
	UPROPERTY(Meta = (BindWidget), BlueprintReadWrite, Category = "Container")
	class UTextBlock* CloseButtonText;
	UPROPERTY(Meta = (BindWidget), BlueprintReadWrite, Category = "Container")
	class USpacer* TopSpacer;
	UPROPERTY(Meta = (BindWidget), BlueprintReadWrite, Category = "Container")
	class USizeBox* ContainerSize;
	UPROPERTY(Meta = (BindWidget), BlueprintReadWrite, Category = "Container")
	class UScrollBox* ScrollBox;
	UPROPERTY(Meta = (BindWidget), BlueprintReadWrite, Category = "Container")
	class UGridPanel* GridPanel;
	UPROPERTY(Meta = (BindWidget), BlueprintReadWrite, Category = "Container")
	class USpacer* BottomSpacer;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Container")
	ESlateVisibility ContainerVisibility = ESlateVisibility::Hidden;
	FVector2D DragWindOffset;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Container")
	bool bIsStorageContainer = true;
	FName ContainerName;

	TArray<UContainerSlot*> ContainerSlots;

	bool bIsWindowLocked;
	class AAdventureGamePlayerController* ControllerReference;

	UFUNCTION()
	FText GetTitleText();

	UFUNCTION()
	ESlateVisibility GetContainerVisibility();




	void NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation) override;


	FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;


	void NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;


	void NativeOnMouseLeave(const FPointerEvent& InMouseEvent) override;


	void NativeConstruct() override;


	bool NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;
	UFUNCTION(BlueprintCallable, Category = "Container")
	void OnCloseButtonClicked();



protected:
	void NativeOnDragCancelled(const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;

};
