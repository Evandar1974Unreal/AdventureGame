#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/ComboBoxString.h"
#include "DroidInstructions.h"
#include "DroidChipWidget.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDroidProgramSubmitted, const FDroidProgram&, Program);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FDroidChipCloseRequested);

UCLASS()
class INVENTORYSYSTEM_API UDroidChipWidget : public UUserWidget
{
	GENERATED_BODY()
public:
	UFUNCTION(BlueprintCallable) void SetChip(const F_InventoryItem& Chip);
	UFUNCTION(BlueprintCallable) void ShowResult(const FString& Message);
	UFUNCTION(BlueprintPure) FDroidProgram GetDraft() const { return Draft; }
	UPROPERTY(BlueprintAssignable) FDroidProgramSubmitted OnProgramSubmitted;
	UPROPERTY(BlueprintAssignable) FDroidChipCloseRequested OnCloseRequested;
protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;
	virtual FReply NativeOnPreviewKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;
private:
	UPROPERTY() F_InventoryItem EditingChip;
	UPROPERTY() FDroidProgram Draft;
	UPROPERTY() TObjectPtr<class UTextBlock> Summary;
	UPROPERTY() TObjectPtr<class UTextBlock> RulesText;
	UPROPERTY() TObjectPtr<class UTextBlock> Result;
	UPROPERTY() TObjectPtr<class UComboBoxString> ConditionBox;
	UPROPERTY() TObjectPtr<class UComboBoxString> TargetBox;
	UPROPERTY() TObjectPtr<class UComboBoxString> ActionBox;
	UPROPERTY() TObjectPtr<class USpinBox> ThresholdBox;
	UPROPERTY() TObjectPtr<class UCheckBox> EnabledBox;
	int32 Selected = 0;
	bool Updating = false;
	void Refresh();
	UFUNCTION() void Previous();
	UFUNCTION() void Next();
	UFUNCTION() void Add();
	UFUNCTION() void Remove();
	UFUNCTION() void MoveUp();
	UFUNCTION() void MoveDown();
	UFUNCTION() void Apply();
	UFUNCTION() void Close();
	UFUNCTION() void ConditionChanged(FString Value, ESelectInfo::Type SelectionType);
	UFUNCTION() void TargetChanged(FString Value, ESelectInfo::Type SelectionType);
	UFUNCTION() void ActionChanged(FString Value, ESelectInfo::Type SelectionType);
	UFUNCTION() void ThresholdChanged(float Value);
	UFUNCTION() void EnabledChanged(bool Value);
};
