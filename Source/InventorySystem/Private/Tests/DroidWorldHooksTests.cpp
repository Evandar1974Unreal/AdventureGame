#include "DroidChipWidget.h"
#include "Itemisation.h"
#include "LevelBuilder.h"
#include "GeneratedLevel.h"
#include "LevelMechanism.h"
#include "LevelNavigation.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/ComboBoxString.h"
#include "Components/ScrollBox.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDroidWorldHooksTest, "Adventure.DroidInstructions.WorldHooks", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FDroidWorldHooksTest::RunTest(const FString& Parameters)
{
	UWorld::InitializationValues Settings; Settings.CreateNavigation(false);
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr, true, ERHIFeatureLevel::Num, &Settings);
	GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
	ON_SCOPE_EXIT { World->DestroyWorld(false); GEngine->DestroyWorldContext(World); };
	World->InitializeActorsForPlay(FURL()); World->BeginPlay();
	ALevelBuilder* Builder = World->SpawnActor<ALevelBuilder>();
	Builder->Catalog = ULevelModuleCatalog::CreatePrototype(Builder);
	TArray<FLevelLayout> Approved; FString Error;
	if (!TestTrue(TEXT("Approve exact recipe fixture"), FLevelArchitect::ApproveMission(1, Builder->Settings, *Builder->Catalog, Approved, Error))) { AddError(Error); return false; }
	AGeneratedLevel* Client = Builder->BuildCandidate(Approved[0], true);
	if (!TestNotNull(TEXT("Static client reconstruction succeeds without authority navigation"), Client)) { return false; }
	TestEqual(TEXT("Static reconstruction retains full hash"), Client->Layout.Hash, Approved[0].Hash);
	TestEqual(TEXT("Client never spawns duplicate mechanisms"), Client->Mechanisms.Num(), 0);
	TestEqual(TEXT("Client never spawns AI lift controllers"), Client->GameplayActors.Num(), 0);
	Builder->Commit(Client);
	ALevelLiftLink* Link = World->SpawnActor<ALevelLiftLink>();
	ALevelMechanism* Lift = World->SpawnActor<ALevelMechanism>();
	ACharacter* First = World->SpawnActor<ACharacter>(); ACharacter* Second = World->SpawnActor<ACharacter>();
	First->SetBase(Lift->Mesh); Link->Passenger = First;
	FLevelLiftTicket Ticket; Ticket.Character = Second; Link->Waiting.Add(Ticket);
	Link->CancelPassenger(First);
	TestTrue(TEXT("Possession releases active ticket"), Link->Passenger == nullptr);
	TestTrue(TEXT("Possession preserves physical platform base"), First->GetCharacterMovement()->GetMovementBase() == Lift->Mesh);
	TestEqual(TEXT("Another droid remains queued"), Link->Waiting.Num(), 1);
	Link->CancelPassenger(Second); TestEqual(TEXT("Queued possession removes only its ticket"), Link->Waiting.Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDroidChipEditorTest, "Adventure.DroidInstructions.Editor", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FDroidChipEditorTest::RunTest(const FString& Parameters)
{
	UWorld::InitializationValues Settings; Settings.CreateNavigation(false);
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr, true, ERHIFeatureLevel::Num, &Settings);
	GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
	ON_SCOPE_EXIT { World->DestroyWorld(false); GEngine->DestroyWorldContext(World); };
	World->InitializeActorsForPlay(FURL()); World->BeginPlay();
	APlayerController* PC = World->SpawnActor<APlayerController>();
	UDroidChipWidget* Editor = CreateWidget<UDroidChipWidget>(World, UDroidChipWidget::StaticClass());
	if (!TestNotNull(TEXT("Native editor created"), Editor)) { return false; }
	FString Error; F_InventoryItem Chip;
	if (!TestTrue(TEXT("Editor chip fixture"), UItemisationLibrary::RollItem(UItemCatalog::CreateDefault(PC), TEXT("Internal.0"), 490, 1, E_Quality::Q_Common, Chip, Error))) { return false; }
	Editor->SetChip(Chip); Editor->TakeWidget();
	TestNotNull(TEXT("Editor builds a rendered root before native construction"), Editor->WidgetTree->RootWidget.Get());
	TArray<UWidget*> Widgets; Editor->WidgetTree->GetAllWidgets(Widgets);
	auto Click = [&](const TCHAR* Caption)
	{
		for (UWidget* Widget : Widgets)
		{
			UButton* Button = Cast<UButton>(Widget); UTextBlock* Label = Button ? Cast<UTextBlock>(Button->GetContent()) : nullptr;
			if (Label && Label->GetText().ToString() == Caption) { Button->OnClicked.Broadcast(); return true; }
		}
		AddError(FString::Printf(TEXT("Editor button missing: %s"), Caption)); return false;
	};
	Click(TEXT("Add")); TestEqual(TEXT("Add actually edits the draft"), Editor->GetDraft().Rules.Num(), 1);
	for (UWidget* Widget : Widgets)
	{
		if (UComboBoxString* Combo = Cast<UComboBoxString>(Widget); Combo && Combo->GetOptionAtIndex(0) == TEXT("Attack / pursue")) { Combo->SetSelectedIndex(0); }
	}
	TestEqual(TEXT("Action dropdown edits selected row"), Editor->GetDraft().Rules[0].Action, EDroidAction::Attack);
	TestEqual(TEXT("Action selection provides compatible target"), Editor->GetDraft().Rules[0].Target, EDroidTarget::NearestEnemy);
	Click(TEXT("Add")); Click(TEXT("Add")); TestEqual(TEXT("Editor enforces exact basic capacity"), Editor->GetDraft().Rules.Num(), 2);
	Click(TEXT("Move up")); TestEqual(TEXT("Reorder changes actual priority"), Editor->GetDraft().Rules[1].Action, EDroidAction::Attack);
	Click(TEXT("Delete")); TestEqual(TEXT("Delete actually removes a row"), Editor->GetDraft().Rules.Num(), 1);
	TestEqual(TEXT("Remaining rule retains its action"), Editor->GetDraft().Rules[0].Action, EDroidAction::Attack);
	TestEqual(TEXT("Draft never silently mutates live chip"), Chip.Instance.Program.Rules.Num(), 0);
	bool Scrollable = false;
	for (UWidget* Widget : Widgets) { Scrollable |= Cast<UScrollBox>(Widget) != nullptr; }
	TestTrue(TEXT("Maximum program and submission controls remain scrollable"), Scrollable);
	if (!TestTrue(TEXT("Maximum mark fixture"), UItemisationLibrary::RollItem(UItemCatalog::CreateDefault(PC), TEXT("Internal.0"), 490, 22, E_Quality::Q_Common, Chip, Error))) { return false; }
	TestEqual(TEXT("Maximum mark is eight"), Chip.Instance.Mark, 8);
	Editor->SetChip(Chip);
	for (int32 Row = 0; Row < 17; ++Row) { Click(TEXT("Add")); }
	TestEqual(TEXT("Rendered editor stores precisely sixteen rows at mark eight"), Editor->GetDraft().Rules.Num(), 16);
	TestEqual(TEXT("Maximum draft still leaves live chip unchanged"), Chip.Instance.Program.Rules.Num(), 0);
	return true;
}
#endif
