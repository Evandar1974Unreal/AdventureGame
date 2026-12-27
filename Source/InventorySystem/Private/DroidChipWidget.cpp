#include "DroidChipWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CheckBox.h"
#include "Components/ComboBoxString.h"
#include "Components/HorizontalBox.h"
#include "Components/ScrollBox.h"
#include "Components/SpinBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "InputCoreTypes.h"

TSharedRef<SWidget> UDroidChipWidget::RebuildWidget()
{
	if (Summary) { return Super::RebuildWidget(); }
	UBorder* Background = WidgetTree->ConstructWidget<UBorder>();
	Background->SetBrushColor(FLinearColor(.02f, .03f, .05f, .98f)); Background->SetPadding(FMargin(24));
	WidgetTree->RootWidget = Background;
	UScrollBox* Scroll = WidgetTree->ConstructWidget<UScrollBox>(); Background->SetContent(Scroll);
	UVerticalBox* Panel = WidgetTree->ConstructWidget<UVerticalBox>(); Scroll->AddChild(Panel);
	auto Text = [&](const TCHAR* Value)
	{
		UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>(); Label->SetText(FText::FromString(Value));
		FSlateFontInfo Font = Label->GetFont(); Font.Size = 16; Label->SetFont(Font); Label->SetAutoWrapText(true);
		Panel->AddChild(Label); return Label;
	};
	Text(TEXT("DROID INSTRUCTION CHIP"));
	Text(TEXT("Rules execute top-to-bottom while AI controls this droid. P closes. Editing does not pause the world."));
	Summary = Text(TEXT("")); RulesText = Text(TEXT("")); Result = Text(TEXT(""));
	UHorizontalBox* RowNavigation = WidgetTree->ConstructWidget<UHorizontalBox>(); Panel->AddChild(RowNavigation);
	auto Button = [&](const TCHAR* Label, UHorizontalBox* Row)
	{
		UButton* Control = WidgetTree->ConstructWidget<UButton>();
		UTextBlock* Caption = WidgetTree->ConstructWidget<UTextBlock>(); Caption->SetText(FText::FromString(Label)); Control->AddChild(Caption); Row->AddChild(Control); return Control;
	};
	Button(TEXT("Previous row"), RowNavigation)->OnClicked.AddDynamic(this, &UDroidChipWidget::Previous);
	Button(TEXT("Next row"), RowNavigation)->OnClicked.AddDynamic(this, &UDroidChipWidget::Next);
	Button(TEXT("Add"), RowNavigation)->OnClicked.AddDynamic(this, &UDroidChipWidget::Add);
	Button(TEXT("Delete"), RowNavigation)->OnClicked.AddDynamic(this, &UDroidChipWidget::Remove);
	Button(TEXT("Move up"), RowNavigation)->OnClicked.AddDynamic(this, &UDroidChipWidget::MoveUp);
	Button(TEXT("Move down"), RowNavigation)->OnClicked.AddDynamic(this, &UDroidChipWidget::MoveDown);
	Text(TEXT("Enabled")); EnabledBox = WidgetTree->ConstructWidget<UCheckBox>(); Panel->AddChild(EnabledBox);
	EnabledBox->OnCheckStateChanged.AddDynamic(this, &UDroidChipWidget::EnabledChanged);
	Text(TEXT("Condition")); ConditionBox = WidgetTree->ConstructWidget<UComboBoxString>(); Panel->AddChild(ConditionBox);
	for (const TCHAR* Value : {TEXT("Always"), TEXT("Enemy visible"), TEXT("Enemy in range"), TEXT("Health below %"), TEXT("Energy below %"), TEXT("Magazine empty"), TEXT("Leader farther than")}) { ConditionBox->AddOption(Value); }
	ConditionBox->OnSelectionChanged.AddDynamic(this, &UDroidChipWidget::ConditionChanged);
	Text(TEXT("Target")); TargetBox = WidgetTree->ConstructWidget<UComboBoxString>(); Panel->AddChild(TargetBox);
	for (const TCHAR* Value : {TEXT("Self"), TEXT("Nearest enemy"), TEXT("Leader's threat"), TEXT("Leader"), TEXT("Nearest ally")}) { TargetBox->AddOption(Value); }
	TargetBox->OnSelectionChanged.AddDynamic(this, &UDroidChipWidget::TargetChanged);
	Text(TEXT("Action")); ActionBox = WidgetTree->ConstructWidget<UComboBoxString>(); Panel->AddChild(ActionBox);
	for (const TCHAR* Value : {TEXT("Attack / pursue"), TEXT("Reload"), TEXT("Use own supplies"), TEXT("Follow"), TEXT("Hold")}) { ActionBox->AddOption(Value); }
	ActionBox->OnSelectionChanged.AddDynamic(this, &UDroidChipWidget::ActionChanged);
	Text(TEXT("Threshold (percentage or distance)")); ThresholdBox = WidgetTree->ConstructWidget<USpinBox>(); Panel->AddChild(ThresholdBox);
	ThresholdBox->SetMinValue(0); ThresholdBox->SetMaxValue(4000); ThresholdBox->SetDelta(1);
	ThresholdBox->OnValueChanged.AddDynamic(this, &UDroidChipWidget::ThresholdChanged);
	UHorizontalBox* Submission = WidgetTree->ConstructWidget<UHorizontalBox>(); Panel->AddChild(Submission);
	Button(TEXT("Apply program"), Submission)->OnClicked.AddDynamic(this, &UDroidChipWidget::Apply);
	Button(TEXT("Close"), Submission)->OnClicked.AddDynamic(this, &UDroidChipWidget::Close);
	Refresh();
	return Super::RebuildWidget();
}

void UDroidChipWidget::NativeConstruct()
{
	Super::NativeConstruct(); Refresh();
}

FReply UDroidChipWidget::NativeOnPreviewKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
	if (Event.GetKey() == EKeys::P || Event.GetKey() == EKeys::Escape) { Close(); return FReply::Handled(); }
	return Super::NativeOnPreviewKeyDown(Geometry, Event);
}

void UDroidChipWidget::Close()
{
	if (OnCloseRequested.IsBound()) { OnCloseRequested.Broadcast(); }
	else { RemoveFromParent(); }
}

void UDroidChipWidget::SetChip(const F_InventoryItem& Chip)
{
	EditingChip = Chip; Draft = Chip.Instance.Program; Selected = 0; Refresh();
}

void UDroidChipWidget::ShowResult(const FString& Message)
{
	if (Result) { Result->SetText(FText::FromString(Message)); }
}

void UDroidChipWidget::Refresh()
{
	if (!Summary) { return; }
	Updating = true;
	Selected = Draft.Rules.IsEmpty() ? 0 : FMath::Clamp(Selected, 0, Draft.Rules.Num() - 1);
	Summary->SetText(FText::FromString(FString::Printf(TEXT("%s | Mark %d | Stored %d/%d"), *EditingChip.Name.ToString(), EditingChip.Instance.Mark,
		Draft.Rules.Num(), UDroidInstructions::IsChip(EditingChip) ? UDroidInstructions::Capacity(EditingChip.Instance.Mark) : 0)));
	FString Text;
	for (int32 Index = 0; Index < Draft.Rules.Num(); ++Index)
	{ Text += FString::Printf(TEXT("%s%d. %s\n"), Index == Selected ? TEXT("> ") : TEXT("  "), Index + 1, *UDroidInstructions::DescribeRule(Draft.Rules[Index])); }
	RulesText->SetText(FText::FromString(Text.IsEmpty() ? TEXT("No instructions stored. Add a row to begin.") : Text));
	const bool HasRow = Draft.Rules.IsValidIndex(Selected);
	ConditionBox->SetIsEnabled(HasRow); TargetBox->SetIsEnabled(HasRow); ActionBox->SetIsEnabled(HasRow); ThresholdBox->SetIsEnabled(HasRow); EnabledBox->SetIsEnabled(HasRow);
	if (HasRow)
	{
		const FDroidInstruction& Rule = Draft.Rules[Selected];
		ConditionBox->SetSelectedIndex(uint8(Rule.Condition)); TargetBox->SetSelectedIndex(uint8(Rule.Target)); ActionBox->SetSelectedIndex(uint8(Rule.Action));
		ThresholdBox->SetValue(Rule.Threshold); EnabledBox->SetIsChecked(Rule.Enabled);
	}
	Updating = false;
}

void UDroidChipWidget::Previous() { Selected = FMath::Max(0, Selected - 1); Refresh(); }
void UDroidChipWidget::Next() { Selected = FMath::Min(Draft.Rules.Num() - 1, Selected + 1); Refresh(); }
void UDroidChipWidget::Add()
{
	if (!UDroidInstructions::IsChip(EditingChip) || Draft.Rules.Num() >= UDroidInstructions::Capacity(EditingChip.Instance.Mark))
	{ ShowResult(TEXT("Chip capacity reached, or no processor chip installed.")); return; }
	Selected = Draft.Rules.Add(FDroidInstruction()); Refresh();
}
void UDroidChipWidget::Remove() { if (Draft.Rules.IsValidIndex(Selected)) { Draft.Rules.RemoveAt(Selected); Refresh(); } }
void UDroidChipWidget::MoveUp() { if (Selected > 0 && Draft.Rules.IsValidIndex(Selected)) { Draft.Rules.Swap(Selected, Selected - 1); --Selected; Refresh(); } }
void UDroidChipWidget::MoveDown() { if (Draft.Rules.IsValidIndex(Selected + 1)) { Draft.Rules.Swap(Selected, Selected + 1); ++Selected; Refresh(); } }
void UDroidChipWidget::Apply()
{
	FString Error;
	if (!UDroidInstructions::SetProgram(EditingChip, Draft, Error)) { ShowResult(Error); return; }
	if (!OnProgramSubmitted.IsBound()) { ShowResult(TEXT("No authoritative droid is bound to this editor.")); return; }
	ShowResult(TEXT("Program submitted; awaiting authority confirmation.")); OnProgramSubmitted.Broadcast(Draft);
}
void UDroidChipWidget::ConditionChanged(FString Value, ESelectInfo::Type SelectionType)
{
	if (!Updating && Draft.Rules.IsValidIndex(Selected))
	{
		FDroidInstruction& Rule = Draft.Rules[Selected]; Rule.Condition = EDroidCondition(ConditionBox->FindOptionIndex(Value));
		if (Rule.Condition == EDroidCondition::LeaderDistant) { Rule.Threshold = 400; }
		else if (Rule.Condition == EDroidCondition::HealthBelow || Rule.Condition == EDroidCondition::EnergyBelow) { Rule.Threshold = 30; }
		Refresh();
	}
}
void UDroidChipWidget::TargetChanged(FString Value, ESelectInfo::Type SelectionType)
{ if (!Updating && Draft.Rules.IsValidIndex(Selected)) { Draft.Rules[Selected].Target = EDroidTarget(TargetBox->FindOptionIndex(Value)); Refresh(); } }
void UDroidChipWidget::ActionChanged(FString Value, ESelectInfo::Type SelectionType)
{
	if (!Updating && Draft.Rules.IsValidIndex(Selected))
	{
		FDroidInstruction& Rule = Draft.Rules[Selected]; Rule.Action = EDroidAction(ActionBox->FindOptionIndex(Value));
		Rule.Target = Rule.Action == EDroidAction::Attack ? EDroidTarget::NearestEnemy : Rule.Action == EDroidAction::Follow ? EDroidTarget::Leader : EDroidTarget::Self;
		Refresh();
	}
}
void UDroidChipWidget::ThresholdChanged(float Value)
{ if (!Updating && Draft.Rules.IsValidIndex(Selected)) { Draft.Rules[Selected].Threshold = Value; Refresh(); } }
void UDroidChipWidget::EnabledChanged(bool Value)
{ if (!Updating && Draft.Rules.IsValidIndex(Selected)) { Draft.Rules[Selected].Enabled = Value; Refresh(); } }
