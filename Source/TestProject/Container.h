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


	class UCanvasPanel * CanvasPanel;
	class UBorder* OuterBorder;
	class USizeBox* SizeBox;
	class UVerticalBox* VerticalBox;
	class UBorder* TitleBorder;
	class UTextBlock* Title;
	class UButton* CloseButton;
	class UTextBlock* CloseButtonText;
	class USpacer* TopSpacer;
	class USizeBox* ContainerSize;
	class UScrollBox* ScrollBox;
	class UGridPanel* GridPanel;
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
