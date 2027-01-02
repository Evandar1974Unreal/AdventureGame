#include "CampaignSaveBrowser.h"
#include "GeneratedCampaign.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/HorizontalBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Engine/World.h"
#include "InputCoreTypes.h"

TSharedRef<SWidget> UCampaignSaveBrowser::RebuildWidget()
{
	SetIsFocusable(true);
	if (Slots) { return Super::RebuildWidget(); }
	UBorder* Background = WidgetTree->ConstructWidget<UBorder>();
	Background->SetBrushColor(FLinearColor(.02f, .03f, .05f, .98f)); Background->SetPadding(FMargin(24)); WidgetTree->RootWidget = Background;
	UVerticalBox* Panel = WidgetTree->ConstructWidget<UVerticalBox>(); Background->SetContent(Panel);
	auto Text = [&](const TCHAR* Caption)
	{
		UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>(); Label->SetText(FText::FromString(Caption)); Label->SetAutoWrapText(true); Panel->AddChild(Label); return Label;
	};
	Text(TEXT("CAMPAIGN SAVES - world continues in real time"));
	Text(TEXT("Choose a slot, then press Save or Restore twice to confirm. Restoring replaces the current checkpoint. Autosaves cannot be manually overwritten."));
	Slots = WidgetTree->ConstructWidget<UComboBoxString>(); Panel->AddChild(Slots);
	for (int32 Index = 1; Index <= 10; ++Index) { Slots->AddOption(FString::Printf(TEXT("Manual %02d"), Index)); }
	for (int32 Index = 1; Index <= 3; ++Index) { Slots->AddOption(FString::Printf(TEXT("Autosave %02d"), Index)); }
	Slots->OnSelectionChanged.AddDynamic(this, &UCampaignSaveBrowser::SelectionChanged);
	Details = Text(TEXT("")); Result = Text(TEXT(""));
	UHorizontalBox* Actions = WidgetTree->ConstructWidget<UHorizontalBox>(); Panel->AddChild(Actions);
	auto Button = [&](const TCHAR* Caption)
	{
		UButton* Control = WidgetTree->ConstructWidget<UButton>(); UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>();
		Label->SetText(FText::FromString(Caption)); Control->AddChild(Label); Actions->AddChild(Control); return Control;
	};
	Button(TEXT("Save selected"))->OnClicked.AddDynamic(this, &UCampaignSaveBrowser::SaveSelected);
	Button(TEXT("Restore selected"))->OnClicked.AddDynamic(this, &UCampaignSaveBrowser::RestoreSelected);
	Button(TEXT("Refresh"))->OnClicked.AddDynamic(this, &UCampaignSaveBrowser::Refresh);
	Button(TEXT("Close"))->OnClicked.AddDynamic(this, &UCampaignSaveBrowser::Close);
	Slots->SetSelectedIndex(0);
	ShowSelection();
	return Super::RebuildWidget();
}

FReply UCampaignSaveBrowser::NativeOnPreviewKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
	if (Event.GetKey() == EKeys::Escape || Event.GetKey() == EKeys::F11) { Close(); return FReply::Handled(); }
	return Super::NativeOnPreviewKeyDown(Geometry, Event);
}

void UCampaignSaveBrowser::InitializeBrowser(AGeneratedCampaignController* Controller)
{
	OwnerController = Controller;
	ClearConfirmation();
	ShowSelection();
}

void UCampaignSaveBrowser::ClearConfirmation()
{
	PendingSlot = INDEX_NONE;
	PendingDescription.Empty();
}

void UCampaignSaveBrowser::ShowSelection()
{
	if (!Slots || !Details) { return; }
	const int32 Index = Slots->FindOptionIndex(Slots->GetSelectedOption());
	AGeneratedCampaignGameMode* Mode = OwnerController && OwnerController->GetWorld() ? OwnerController->GetWorld()->GetAuthGameMode<AGeneratedCampaignGameMode>() : nullptr;
	FString Description;
	if (!Mode || Index < 0 || Index >= 13) { Description = TEXT("Campaign save selection is unavailable."); }
	else if (!Mode->DescribeSaveSlot(Index >= 10, Index >= 10 ? Index - 9 : Index + 1, Description)) { Description = TEXT("Unavailable: ") + Description; }
	Details->SetText(FText::FromString(Description));
}

void UCampaignSaveBrowser::SelectionChanged(FString Value, ESelectInfo::Type SelectionType)
{
	ClearConfirmation();
	if (Result) { Result->SetText(FText::GetEmpty()); }
	ShowSelection();
}

void UCampaignSaveBrowser::Refresh()
{
	ClearConfirmation();
	if (Result) { Result->SetText(FText::FromString(TEXT("Selection refreshed."))); }
	ShowSelection();
}

void UCampaignSaveBrowser::Execute(bool Save)
{
	if (!Slots || !Result) { return; }
	AGeneratedCampaignGameMode* Mode = OwnerController && OwnerController->GetWorld() ? OwnerController->GetWorld()->GetAuthGameMode<AGeneratedCampaignGameMode>() : nullptr;
	const int32 Index = Slots->FindOptionIndex(Slots->GetSelectedOption());
	if (!Mode || Index < 0 || Index >= 13) { ClearConfirmation(); Result->SetText(FText::FromString(TEXT("Campaign save selection is unavailable."))); return; }
	const bool Automatic = Index >= 10;
	const int32 SlotNumber = Automatic ? Index - 9 : Index + 1;
	if (Save && Automatic) { ClearConfirmation(); Result->SetText(FText::FromString(TEXT("Autosave slots are reserved for rotation."))); return; }
	FString Description;
	if (!Mode->DescribeSaveSlot(Automatic, SlotNumber, Description)) { ClearConfirmation(); Result->SetText(FText::FromString(Description)); ShowSelection(); return; }
	if (PendingSlot != Index || PendingSave != Save)
	{
		PendingSlot = Index; PendingSave = Save; PendingDescription = Description;
		Result->SetText(FText::FromString(FString::Printf(TEXT("%s %s Press the same button again to confirm."), Save ? TEXT("Save to") : TEXT("Restore"), *Description)));
		return;
	}
	if (PendingDescription != Description)
	{
		ClearConfirmation(); ShowSelection(); Result->SetText(FText::FromString(TEXT("Slot changed; review it and confirm again."))); return;
	}
	ClearConfirmation();
	const bool Success = Save ? Mode->SaveManualCampaign(SlotNumber) : Automatic ? Mode->LoadAutosave(SlotNumber) : Mode->LoadManualCampaign(SlotNumber);
	if (!Success) { Result->SetText(FText::FromString(Mode->LastError)); ShowSelection(); return; }
	if (!Save) { Close(); return; }
	ShowSelection(); Result->SetText(FText::FromString(OwnerController->Status));
}

void UCampaignSaveBrowser::SaveSelected() { Execute(true); }
void UCampaignSaveBrowser::RestoreSelected() { Execute(false); }
void UCampaignSaveBrowser::Close()
{
	if (OwnerController) { OwnerController->CloseSaveBrowser(); }
	else { RemoveFromParent(); }
}
