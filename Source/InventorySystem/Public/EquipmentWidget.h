// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/Button.h"
#include "Runtime/UMG/Public/UMG.h"
#include "Runtime/UMG/Public/UMGStyle.h" 
#include "Runtime/UMG/Public/Slate/SObjectWidget.h" 
#include "Runtime/UMG/Public/IUMGModule.h" 
#include "Runtime/UMG/Public/Blueprint/UserWidget.h"
#include "Components/Button.h"
#include "EquipmentWidget.generated.h"


/**
 *
 */
UCLASS()
class INVENTORYSYSTEM_API UEquipmentWidget : public UUserWidget
{
	GENERATED_BODY()
public:
#pragma region ui
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UCanvasPanel* CanvasPanel;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UBorder* OuterBorder;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class USizeBox* SizeBox;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UVerticalBox* VerticalBox;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UBorder* HeadBorder;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UHorizontalBox* HeadHorizontalBox;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UTextBlock* HeadText;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class USizeBox* HeadSizeBox;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UButton* CloseButton;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UTextBlock* CloseText;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class USizeBox* MainSizeBox;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UOverlay* MainOverlay;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UBorder* MainBorder;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UCanvasPanel* MainCanvasPanel;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class USizeBox* Head;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UOverlay* HeadOverlay;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UBorder* HeadSlotBorder;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UInventorySlotWidget* InventorySlot_0;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class USizeBox* Neck;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UOverlay* NeckOverlay;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UBorder* NeckBorder;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UInventorySlotWidget* InventorySlot_1;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class USizeBox* Torso;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UOverlay* TorsoOverlay;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UBorder* TorsoBorder;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UInventorySlotWidget* InventorySlot_2;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class USizeBox* LeftShoulder;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UOverlay* LeftShoulderOverlay;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UBorder* LeftShoulderBorder;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UInventorySlotWidget* InventorySlot_3;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class USizeBox* RightShoulder;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UOverlay* RightShoulderOverlay;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UBorder* RightShoulderBorder;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UInventorySlotWidget* InventorySlot_4;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class USizeBox* Pelvis;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UOverlay* PelvisOverlay;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UBorder* PelvisBorder;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UInventorySlotWidget* InventorySlot_5;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class USizeBox* Belly;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UOverlay* BellyOverlay;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UBorder* BellyBorder;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UInventorySlotWidget* InventorySlot_6;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class USizeBox* LeftUpperArm;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UOverlay* LeftUpperArmOverlay;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UBorder* LeftUpperArmBorder;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UInventorySlotWidget* InventorySlot_7;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class USizeBox* RightUpperArm;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UOverlay* RightUpperArmOverlay;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UBorder* RightUpperArmBorder;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UInventorySlotWidget* InventorySlot_8;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class USizeBox* LeftLowerArm;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UOverlay* LeftLowerArmOverlay;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UBorder* LeftLowerArmBorder;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UInventorySlotWidget* InventorySlot_9;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class USizeBox* RightLowerArm;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UOverlay* RightLowerArmOverlay;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UBorder* RightLowerArmBorder;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UInventorySlotWidget* InventorySlot_10;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class USizeBox* LeftHand;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UOverlay* LeftHandOverlay;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UBorder* LeftHandBorder;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UInventorySlotWidget* InventorySlot_11;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class USizeBox* RightHand;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UOverlay* RightHandOverlay;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UBorder* RightHandBorder;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UInventorySlotWidget* InventorySlot_12;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class USizeBox* LeftUpperLeg;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UOverlay* LeftUpperLegOverlay;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UBorder* LeftUpperLegBorder;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UInventorySlotWidget* InventorySlot_13;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class USizeBox* RightUpperLeg;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UOverlay* RightUpperLegOverlay;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UBorder* RightUpperLegBorder;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UInventorySlotWidget* InventorySlot_14;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class USizeBox* LeftLowerLeg;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UOverlay* LeftLowerLegOverlay;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UBorder* LeftLowerLegBorder;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UInventorySlotWidget* InventorySlot_15;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class USizeBox* RightLowerLeg;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UOverlay* RightLowerLegOverlay;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UBorder* RightLowerLegBorder;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UInventorySlotWidget* InventorySlot_16;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class USizeBox* LeftFoot;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UOverlay* LeftFootOverlay;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UBorder* LeftFootBorder;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UInventorySlotWidget* InventorySlot_17;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class USizeBox* RightFoot;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UOverlay* RightFootOverlay;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UBorder* RightFootBorder;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UInventorySlotWidget* InventorySlot_18;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class USizeBox* LeftToes;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UOverlay* LeftToesOverlay;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UBorder* LeftToesBorder;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UInventorySlotWidget* InventorySlot_19;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class USizeBox* RightToes;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UOverlay* RightToesOverlay;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UBorder* RightToesBorder;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UInventorySlotWidget* InventorySlot_20;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class USizeBox* Weapon;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UOverlay* WeaponOverlay;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UBorder* WeaponBorder;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UInventorySlotWidget* InventorySlot_21;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class USizeBox* Accessory;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UOverlay* AccessoryOverlay;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UBorder* AccessoryBorder;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UInventorySlotWidget* InventorySlot_22;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class USizeBox* Module;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UOverlay* ModuleOverlay;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UBorder* ModuleBorder;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UInventorySlotWidget* InventorySlot_23;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class USizeBox* Upgrade;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UOverlay* UpgradeOverlay;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UBorder* UpgradeBorder;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UInventorySlotWidget* InventorySlot_24;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class USizeBox* Misc;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UOverlay* MiscOverlay;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UBorder* MiscBorder;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UInventorySlotWidget* InventorySlot_25;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class USizeBox* StatsBox;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UVerticalBox* Stats;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UTextBlock* Damage;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UTextBlock* Armour;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UTextBlock* Strength;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UTextBlock* Dexterity;
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	class UTextBlock* Intelligence;

#pragma endregion

	UEquipmentWidget(const FObjectInitializer& ObjectInitializer);
	
	class AMainGamePlayerController* ControllerReference;
	class UHUDInterface* HUDInterfaceReference;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Equipment")
	ESlateVisibility EquipmentVisibility = ESlateVisibility::Hidden;
	bool bIsWindowLocked;

	UFUNCTION(BlueprintCallable)
	void OnCloseButtonClicked();

	void NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation) override;


	FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;


	void NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;


	void NativeOnMouseLeave(const FPointerEvent& InMouseEvent) override;

	UFUNCTION(BlueprintCallable)
	FText GetDamageText();
	UFUNCTION(BlueprintCallable)
	FText GetArmourText();
	UFUNCTION(BlueprintCallable)
	FText GetStrengthText();
	UFUNCTION(BlueprintCallable)
	FText GetDexterityText();
	UFUNCTION(BlueprintCallable)
	FText GetIntelligenceText();


	UFUNCTION(BlueprintCallable)
	ESlateVisibility GetEquipmentVisibility();




protected:
	void NativeConstruct() override;


	bool NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;


	bool NativeOnDragOver(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;





};
