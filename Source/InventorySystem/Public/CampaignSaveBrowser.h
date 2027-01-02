#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/ComboBoxString.h"
#include "CampaignSaveBrowser.generated.h"

UCLASS()
class INVENTORYSYSTEM_API UCampaignSaveBrowser : public UUserWidget
{
	GENERATED_BODY()
public:
	void InitializeBrowser(class AGeneratedCampaignController* Controller);
protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual FReply NativeOnPreviewKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;
private:
	UPROPERTY() TObjectPtr<class AGeneratedCampaignController> OwnerController;
	UPROPERTY() TObjectPtr<UComboBoxString> Slots;
	UPROPERTY() TObjectPtr<class UTextBlock> Details;
	UPROPERTY() TObjectPtr<class UTextBlock> Result;
	FString PendingDescription;
	int32 PendingSlot = INDEX_NONE;
	bool PendingSave = false;
	void ClearConfirmation();
	void ShowSelection();
	void Execute(bool Save);
	UFUNCTION() void SelectionChanged(FString Value, ESelectInfo::Type SelectionType);
	UFUNCTION() void Refresh();
	UFUNCTION() void SaveSelected();
	UFUNCTION() void RestoreSelected();
	UFUNCTION() void Close();
};
