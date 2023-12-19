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

	UPROPERTY(BindWidget, BlueprintReadWrite, Category = "Container")
	class UCanvasPanel * CanvasPanel;
	UPROPERTY(BindWidget, BlueprintReadWrite, Category = "Container")
	class UBorder* OuterBorder;
	UPROPERTY(BindWidget, BlueprintReadWrite, Category = "Container")
	class USizeBox* SizeBox;
	UPROPERTY(BindWidget, BlueprintReadWrite, Category = "Container")
	class UVerticalBox* VerticalBox;
	UPROPERTY(BindWidget, BlueprintReadWrite, Category = "Container")
	class UBorder* TitleBorder;
	UPROPERTY(BindWidget, BlueprintReadWrite, Category = "Container")
	class UTextBlock* Title;
	UPROPERTY(BindWidget, BlueprintReadWrite, Category = "Container")
	class UButton* CloseButton;
	UPROPERTY(BindWidget, BlueprintReadWrite, Category = "Container")
	class UTextBlock* CloseButtonText;
	UPROPERTY(BindWidget, BlueprintReadWrite, Category = "Container")
	class USpacer* TopSpacer;
	UPROPERTY(BindWidget, BlueprintReadWrite, Category = "Container")
	class USizeBox* ContainerSize;
	UPROPERTY(BindWidget, BlueprintReadWrite, Category = "Container")
	class UScrollBox* ScrollBox;
	UPROPERTY(BindWidget, BlueprintReadWrite, Category = "Container")
	class UGridPanel* GridPanel;
	UPROPERTY(BindWidget, BlueprintReadWrite, Category = "Container")
	class USpacer* BottomSpacer;

	ESlateVisibility* ContainerVisibility;
	bool bIsStorageContainer;
	FName ContainerName;
	TArray<UContainerSlot*> ContainerSlots;
	bool bIsWindowLocked;
	class APlayerController* ControllerReference;




protected:
	void NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation) override;


	FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;


	void NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;


	void NativeOnMouseLeave(const FPointerEvent& InMouseEvent) override;


	void NativeConstruct() override;


	bool NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;

	void OnCloseButtonClicked();

	FString GetTitleText();



};
