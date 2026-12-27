#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/ComboBoxString.h"
#include "DroidSessionWidget.generated.h"

UCLASS()
class INVENTORYSYSTEM_API UDroidSessionWidget : public UUserWidget
{
	GENERATED_BODY()
public:
	UDroidSessionWidget(const FObjectInitializer& ObjectInitializer);
	void ShowStatus(const FString& Text);
	void RefreshState();
#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
	void SmokeSet(const FString& ProfileId, const FString& GuestId, int32 GuestSlot);
	void SmokeSetNetwork(const FString& HostSlot, const FString& JoinAddress);
	void SmokeClick(int32 ButtonIndex);
	FString SmokeProfile() const;
#endif
protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeTick(const FGeometry& Geometry, float DeltaTime) override;
	virtual FReply NativeOnPreviewKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;
private:
	UPROPERTY() TObjectPtr<class UEditableTextBox> Address;
	UPROPERTY() TObjectPtr<class UEditableTextBox> CampaignSlot;
	UPROPERTY() TObjectPtr<class UEditableTextBox> Profile;
	UPROPERTY() TObjectPtr<class UComboBoxString> ProfileList;
	UPROPERTY() TObjectPtr<class UEditableTextBox> PlayerId;
	UPROPERTY() TObjectPtr<class UComboBoxString> SlotBox;
	UPROPERTY() TObjectPtr<class UTextBlock> State;
	UPROPERTY() TObjectPtr<class UTextBlock> Result;
	FString PendingAction;
	FString PendingFingerprint;
	float RefreshWait = 0;
	UPROPERTY(Transient) TArray<TObjectPtr<class UButton>> SmokeButtons;
	class AGeneratedCampaignController* Controller() const;
	bool Confirm(const FString& Action, const FString& Fingerprint, const FString& Description);
	void RefreshProfiles();
	UFUNCTION() void ProfileSelected(FString Value, ESelectInfo::Type SelectionType);
	UFUNCTION() void Host();
	UFUNCTION() void Join();
	UFUNCTION() void CreateProfile();
	UFUNCTION() void InspectProfile();
	UFUNCTION() void Offer();
	UFUNCTION() void InspectGuest();
	UFUNCTION() void Approve();
	UFUNCTION() void Reject();
	UFUNCTION() void Return();
	UFUNCTION() void CancelUnsent();
	UFUNCTION() void ExportSquad();
	UFUNCTION() void RecoverExport();
	void RequestLeave(bool RetainLock);
	UFUNCTION() void LeaveSession();
	UFUNCTION() void LeaveRetainingLock();
	UFUNCTION() void EndSession();
	UFUNCTION() void Close();
};
