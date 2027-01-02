#include "GeneratedCampaign.h"
#include "CampaignItemPresentation.h"
#include "GeneratedChargingPoint.h"
#include "GeneratedChest.h"
#include "ContainerSlotWidget.h"
#include "GeneratedLevel.h"
#include "BaseInventoryComponent.h"
#include "DroidSquad.h"
#include "LevelBuilder.h"
#include "AIController.h"
#include "Blueprint/WidgetTree.h"
#include "InventoryLayoutWidget.h"
#include "InventoryWidget.h"
#include "InventorySlotWidget.h"
#include "EquipmentWidget.h"
#include "HotbarWidget.h"
#include "HotbarSlotWidget.h"
#include "ContainerWidget.h"
#include "DragItemOp.h"
#include "Itemisation.h"
#include "Engine/DataTable.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Components/UniformGridPanel.h"
#include "Components/UniformGridSlot.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/TextBlock.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "InputCoreTypes.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace
{
constexpr int32 CampaignEquipmentSlots = int32(E_EquipmentSlot::ES_TotalCount);
constexpr int32 CampaignBagDisplayOffset = CampaignEquipmentSlots;

enum : uint8 { MoveAction, EquipAction, UnequipAction, UseAction, DropAction, SplitAction, PowerExchangeAction, BatteryTransferAction, FuelAction };

AGeneratedCampaignPlayer* CurrentDroid(const AGeneratedCampaignController* Controller)
{
	return Controller ? Cast<AGeneratedCampaignPlayer>(Controller->GetPawn()) : nullptr;
}

const F_InventoryItem* ItemAtDisplaySlot(const AGeneratedCampaignPlayer* Droid, int32 DisplaySlot)
{
	if (!Droid || !Droid->Items || !Droid->Bag) { return nullptr; }
	if (DisplaySlot == 1000 || DisplaySlot == 1001)
	{ return Droid->Items->PowerEquipment.IsValidIndex(DisplaySlot - 1000) ? &Droid->Items->PowerEquipment[DisplaySlot - 1000] : nullptr; }
	if (DisplaySlot >= 0 && DisplaySlot < CampaignEquipmentSlots)
	{ return Droid->Items->Equipment.IsValidIndex(DisplaySlot) ? &Droid->Items->Equipment[DisplaySlot] : nullptr; }
	const int32 BagSlot = DisplaySlot - CampaignBagDisplayOffset;
	return Droid->Bag->Inventory.IsValidIndex(BagSlot) ? &Droid->Bag->Inventory[BagSlot] : nullptr;
}

F_ItemInformation ToItemInformation(const F_InventoryItem& Item, const AGeneratedCampaignController* Controller)
{
	F_ItemInformation Info;
	if (Item.ID.IsNone() || !Item.Icon) { return Info; }
	const AGeneratedCampaignGameMode* Mode = Controller && Controller->GetWorld() ? Controller->GetWorld()->GetAuthGameMode<AGeneratedCampaignGameMode>() : nullptr;
	const FCampaignItemVisual* Visual = Mode && Mode->ItemPresentation ? Mode->ItemPresentation->Find(Item.ID) : nullptr;
	Info.ID = Item.ID;
	Info.Name = Item.Name;
	Info.Icon = Visual && Visual->Icon ? Visual->Icon.Get() : Item.Icon;
	Info.Type = Item.ItemType;
	Info.Quality = Item.Quality;
	Info.Amount = Item.Amount;
	Info.InstanceId = Item.Instance.Identity;
	Info.Details = UItemisationLibrary::DescribeItem(Item);
	Info.ToolTip = UItemisationLibrary::MakeToolTip(Item);
	Info.ToolTip.Icon = Info.Icon;
	return Info;
}

bool IsCampaignSupply(const F_InventoryItem& Item)
{
	return !Item.Instance.Version && Item.ID.ToString().StartsWith(TEXT("GeneratedSupplies")) && Item.Icon;
}

void SetStackAmount(UBaseInventoryComponent* Inventory, int32 Index, int32 Amount)
{
	if (!Inventory || !Inventory->Inventory.IsValidIndex(Index)) { return; }
	if (Amount <= 0) { Inventory->ClearInventoryItem(Index); return; }
	F_InventoryItem Item = Inventory->Inventory[Index];
	Item.Amount = Amount;
	Inventory->SetInventoryItem(Index, Item);
}
}

void AGeneratedCampaignController::BeginPlay()
{
	Super::BeginPlay();
	if (!GetPawn()) { Inventory->InitInventory(64); }
	SetInputMode(FInputModeGameOnly());
	if (!IsLocalController() || !GetLocalPlayer()) { return; }
	UClass* LayoutClass = LoadClass<UInventoryLayoutWidget>(nullptr, TEXT("/Game/UI/WBP_InventoryLayout.WBP_InventoryLayout_C"));
	if (!LayoutClass) { Message(TEXT("The campaign inventory layout asset could not be loaded."), true); return; }
	CampaignInventoryUI = CreateWidget<UInventoryLayoutWidget>(this, LayoutClass);
	if (!CampaignInventoryUI) { Message(TEXT("The campaign inventory layout could not be created."), true); return; }
	CampaignInventoryUI->AddToViewport();
	UClass* SlotClass = LoadClass<UInventorySlotWidget>(nullptr, TEXT("/Game/UI/WBP_InventorySlot.WBP_InventorySlot_C"));
	if (!SlotClass || !CampaignInventoryUI->Inventory || !CampaignInventoryUI->Inventory->InventoryGridPanel ||
		!CampaignInventoryUI->Equipment || CampaignInventoryUI->InventorySlots.Num() != CampaignEquipmentSlots)
	{
		Message(TEXT("The existing UMG inventory slot or equipment layout is incomplete."), true);
		CampaignInventoryUI->RemoveFromParent(); CampaignInventoryUI = nullptr; return;
	}
	for (int32 Slot = 0; Slot < CampaignEquipmentSlots; ++Slot)
	{
		if (UInventorySlotWidget* EquipmentSlot = CampaignInventoryUI->InventorySlots[Slot]) { EquipmentSlot->Index = Slot; }
	}
	for (int32 BagSlot = 0; BagSlot < 64; ++BagSlot)
	{
		UInventorySlotWidget* Slot = CreateWidget<UInventorySlotWidget>(this, SlotClass);
		if (!Slot) { Message(TEXT("Could not create the campaign bag slots."), true); break; }
		Slot->Index = CampaignBagDisplayOffset + BagSlot;
		const int32 GridIndex = BagSlot;
		if (UUniformGridSlot* GridSlot = CampaignInventoryUI->Inventory->InventoryGridPanel->AddChildToUniformGrid(Slot, GridIndex / 6, GridIndex % 6))
		{ CampaignInventoryUI->InventorySlots.Add(Slot); }
	}
	if (CampaignInventoryUI->Hotbar)
	{
		CampaignInventoryUI->Hotbar->ControllerReference = this;
		CampaignInventoryUI->Hotbar->HotbarSlots = {
			CampaignInventoryUI->Hotbar->HotbarSlot_0, CampaignInventoryUI->Hotbar->HotbarSlot_1,
			CampaignInventoryUI->Hotbar->HotbarSlot_2, CampaignInventoryUI->Hotbar->HotbarSlot_3,
			CampaignInventoryUI->Hotbar->HotbarSlot_4, CampaignInventoryUI->Hotbar->HotbarSlot_5,
			CampaignInventoryUI->Hotbar->HotbarSlot_6, CampaignInventoryUI->Hotbar->HotbarSlot_7};
		for (int32 Index = 0; Index < CampaignInventoryUI->Hotbar->HotbarSlots.Num(); ++Index)
		{
			if (UHotbarSlotWidget* Slot = CampaignInventoryUI->Hotbar->HotbarSlots[Index])
			{ Slot->HotbarNumber = Index; Slot->ControllerReference = this; }
		}
	}
	CampaignInventoryUI->Inventory->InventoryVisable = ESlateVisibility::Hidden;
	CampaignInventoryUI->Equipment->EquipmentVisibility = ESlateVisibility::Hidden;
	if (CampaignInventoryUI->Container) { CampaignInventoryUI->Container->ContainerVisibility = ESlateVisibility::Hidden; }
	CreateCampaignSquadStatus();
	if (CampaignInventoryUI->Equipment->MainCanvasPanel && CampaignInventoryUI->WidgetTree)
	{
		UHorizontalBox* Row = CampaignInventoryUI->WidgetTree->ConstructWidget<UHorizontalBox>();
		const TCHAR* Labels[] = {TEXT("Battery"), TEXT("Power cell")};
		for (int32 Index = 0; Index < 2; ++Index)
		{
			UTextBlock* Label = CampaignInventoryUI->WidgetTree->ConstructWidget<UTextBlock>();
			Label->SetText(FText::FromString(Labels[Index])); Row->AddChildToHorizontalBox(Label);
			UInventorySlotWidget* Widget = CreateWidget<UInventorySlotWidget>(this, SlotClass);
			if (!Widget) { Message(TEXT("Cannot create torso power slot."), true); return; }
			Widget->Index = 1000 + Index; PowerSlots.Add(Widget); Row->AddChildToHorizontalBox(Widget);
		}
		if (UCanvasPanelSlot* Slot = CampaignInventoryUI->Equipment->MainCanvasPanel->AddChildToCanvas(Row))
		{
			const UCanvasPanelSlot* TorsoSlot = Cast<UCanvasPanelSlot>(CampaignInventoryUI->Equipment->Torso->Slot);
			Slot->SetPosition(TorsoSlot ? TorsoSlot->GetPosition() + FVector2D(80, 0) : FVector2D(180, 120)); Slot->SetAutoSize(true);
		}
		PowerStatus = CampaignInventoryUI->WidgetTree->ConstructWidget<UTextBlock>();
		if (UCanvasPanelSlot* Slot = CampaignInventoryUI->CanvasPanel->AddChildToCanvas(PowerStatus))
		{ Slot->SetPosition(FVector2D(16, 110)); Slot->SetAutoSize(true); }
	}
	RefreshCampaignInventoryUI();
}

void AGeneratedCampaignController::CreateCampaignSquadStatus()
{
	if (!CampaignInventoryUI || !CampaignInventoryUI->CanvasPanel || !CampaignInventoryUI->WidgetTree) { return; }
	UBorder* Background = CampaignInventoryUI->WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Background->SetBrushColor(FLinearColor(0, 0, 0, .72f));
	Background->SetPadding(FMargin(10, 6));
	UHorizontalBox* Row = CampaignInventoryUI->WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	Background->SetContent(Row);
	if (UCanvasPanelSlot* CanvasSlot = CampaignInventoryUI->CanvasPanel->AddChildToCanvas(Background))
	{
		CanvasSlot->SetAnchors(FAnchors(0, 0, 1, 0));
		CanvasSlot->SetOffsets(FMargin(16, 16, 16, 92));
	}
	Background->SetVisibility(ESlateVisibility::HitTestInvisible);
	CampaignSquadStatusBackground = Background;
	CampaignSquadStatusButtons.Reset();
	CampaignSquadStatusSlots.Reset();
	for (int32 Slot = 0; Slot < 4; ++Slot)
	{
		UButton* Button = CampaignInventoryUI->WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
		UTextBlock* Label = CampaignInventoryUI->WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Label->SetColorAndOpacity(FSlateColor(FLinearColor::White));
		FSlateFontInfo Font = Label->GetFont(); Font.Size = 12; Label->SetFont(Font);
		Label->SetAutoWrapText(true);
		Label->SetClipping(EWidgetClipping::ClipToBounds);
		Button->AddChild(Label);
		if (UHorizontalBoxSlot* BoxSlot = Row->AddChildToHorizontalBox(Button))
		{ BoxSlot->SetPadding(FMargin(8, 2)); BoxSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill)); }
		CampaignSquadStatusButtons.Add(Button);
		CampaignSquadStatusSlots.Add(Label);
	}
	CampaignSquadStatusButtons[0]->OnClicked.AddDynamic(this, &AGeneratedCampaignController::SelectSquadStatusOne);
	CampaignSquadStatusButtons[1]->OnClicked.AddDynamic(this, &AGeneratedCampaignController::SelectSquadStatusTwo);
	CampaignSquadStatusButtons[2]->OnClicked.AddDynamic(this, &AGeneratedCampaignController::SelectSquadStatusThree);
	CampaignSquadStatusButtons[3]->OnClicked.AddDynamic(this, &AGeneratedCampaignController::SelectSquadStatusFour);
}

void AGeneratedCampaignController::RefreshCampaignSquadStatus()
{
	const AGeneratedCampaignGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<AGeneratedCampaignGameMode>() : nullptr;
	const AGeneratedCampaignWorldState* State = GetWorld() ? GetWorld()->GetGameState<AGeneratedCampaignWorldState>() : nullptr;
	const TArray<TObjectPtr<AGeneratedCampaignPlayer>>* Roster = Mode ? &Mode->Squad : State ? &State->Roster : nullptr;
	const AGeneratedCampaignPlayer* Selected = CurrentDroid(this);
	if (CampaignSquadStatusBackground)
	{ CampaignSquadStatusBackground->SetVisibility(Selected && Selected->ShowInventory && !IsProgramming() ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::HitTestInvisible); }
	for (int32 Slot = 0; Slot < CampaignSquadStatusSlots.Num(); ++Slot)
	{
		UTextBlock* Label = CampaignSquadStatusSlots[Slot];
		if (!Label) { continue; }
		UButton* Button = CampaignSquadStatusButtons.IsValidIndex(Slot) ? CampaignSquadStatusButtons[Slot].Get() : nullptr;
		const AGeneratedCampaignPlayer* Droid = Roster && Roster->IsValidIndex(Slot) ? (*Roster)[Slot].Get() : nullptr;
		if (!IsValid(Droid) || !Droid->Items)
		{
			const FText Unavailable = FText::FromString(FString::Printf(TEXT("Droid %d: unavailable"), Slot + 1));
			Label->SetText(Unavailable);
			if (Button) { Button->SetToolTipText(Unavailable); }
			Label->SetColorAndOpacity(FSlateColor(FLinearColor(.6f, .6f, .6f)));
			continue;
		}
		const bool IsAI = Droid->Controller && Droid->Controller->IsA<AAIController>();
		const TCHAR* Control = Droid->Health <= 0 ? TEXT("DISABLED") : Droid == Selected ? TEXT("CONTROLLED") : IsAI ? TEXT("AI") : TEXT("IDLE");
		const int32 WeaponSlot = int32(E_EquipmentSlot::ES_Weapon);
		const F_InventoryItem* Weapon = Droid->Items->Equipment.IsValidIndex(WeaponSlot) ? &Droid->Items->Equipment[WeaponSlot] : nullptr;
		const FString WeaponName = Weapon && !Weapon->ID.IsNone() ? Weapon->Name.ToString() : TEXT("Fist");
		const FString Action = Droid->Health <= 0 ? TEXT("Disabled") : Droid == Selected ? TEXT("Direct control") : !IsAI ? TEXT("Idle") : Droid->InstructionStatus.IsEmpty() ? TEXT("Waiting") : Droid->InstructionStatus;
		const FString Details = FString::Printf(TEXT("Droid %d  %s\nHP %.0f  Battery %.0f/%.0f\nWeapon: %s\n%s"), Slot + 1, Control, Droid->Health, Droid->Items->Energy, Droid->Items->Stats().Capacity, *WeaponName, *Action);
		Label->SetText(FText::FromString(Details));
		if (Button) { Button->SetToolTipText(FText::FromString(Details + TEXT("\nClick to select while inventory is open."))); }
		Label->SetColorAndOpacity(FSlateColor(Droid->Health <= 0 ? FLinearColor(.9f, .35f, .3f) : Droid == Selected ? FLinearColor(0.35f, 0.9f, 1.f) : FLinearColor::White));
	}
}

void AGeneratedCampaignController::SelectSquadStatus(int32 Slot)
{
	AGeneratedCampaignPlayer* Droid = CurrentDroid(this);
	if (!IsLocalController() || !Droid || !Droid->ShowInventory || IsProgramming()) { return; }
	if (HasAuthority())
	{
		AGeneratedCampaignGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<AGeneratedCampaignGameMode>() : nullptr;
		if (!Mode || !Mode->SwitchDroid(this, Slot)) { Message(TEXT("Droid selection failed: unavailable, disabled, occupied or world not ready.")); }
	}
	else { ServerClaimDroid(LocalWorldEpoch(), Droid->DroidId, Slot); }
}

void AGeneratedCampaignController::SelectSquadStatusOne() { SelectSquadStatus(0); }
void AGeneratedCampaignController::SelectSquadStatusTwo() { SelectSquadStatus(1); }
void AGeneratedCampaignController::SelectSquadStatusThree() { SelectSquadStatus(2); }
void AGeneratedCampaignController::SelectSquadStatusFour() { SelectSquadStatus(3); }

void AGeneratedCampaignController::SetupInputComponent()
{
	Super::SetupInputComponent();
	InputComponent->BindKey(EKeys::F10, IE_Pressed, this, &AGeneratedCampaignController::ToggleSessionPanel);
	InputComponent->BindKey(EKeys::F11, IE_Pressed, this, &AGeneratedCampaignController::ToggleSaveBrowser);
	InputComponent->BindKey(EKeys::One, IE_Pressed, this, &AGeneratedCampaignController::UseHotbarOne);
	InputComponent->BindKey(EKeys::Two, IE_Pressed, this, &AGeneratedCampaignController::UseHotbarTwo);
	InputComponent->BindKey(EKeys::Three, IE_Pressed, this, &AGeneratedCampaignController::UseHotbarThree);
	InputComponent->BindKey(EKeys::Four, IE_Pressed, this, &AGeneratedCampaignController::UseHotbarFour);
	InputComponent->BindKey(EKeys::Five, IE_Pressed, this, &AGeneratedCampaignController::UseHotbarFive);
	InputComponent->BindKey(EKeys::Six, IE_Pressed, this, &AGeneratedCampaignController::UseHotbarSix);
	InputComponent->BindKey(EKeys::Seven, IE_Pressed, this, &AGeneratedCampaignController::UseHotbarSeven);
	InputComponent->BindKey(EKeys::Eight, IE_Pressed, this, &AGeneratedCampaignController::UseHotbarEight);
}

void AGeneratedCampaignController::ToggleCampaignInventory()
{
	AGeneratedCampaignPlayer* Droid = CurrentDroid(this);
	if (!Droid || !CampaignInventoryUI || IsProgramming() || !IsLocalController()) { return; }
	Droid->ShowInventory = !Droid->ShowInventory;
	if (!Droid->ShowInventory) { CloseChest(); }
	if (Droid->ShowInventory) { Droid->ResetMovement(); }
	CampaignInventoryUI->Inventory->InventoryVisable = Droid->ShowInventory ? ESlateVisibility::Visible : ESlateVisibility::Hidden;
	CampaignInventoryUI->Equipment->EquipmentVisibility = Droid->ShowInventory ? ESlateVisibility::Visible : ESlateVisibility::Hidden;
	RefreshCampaignInventoryUI();
	if (Droid->ShowInventory)
	{
		FInputModeGameAndUI Mode;
		Mode.SetWidgetToFocus(CampaignInventoryUI->TakeWidget());
		Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		SetInputMode(Mode); bShowMouseCursor = true;
	}
	else { SetInputMode(FInputModeGameOnly()); bShowMouseCursor = false; }
}

void AGeneratedCampaignController::RefreshCampaignInventoryUI()
{
	if (!CampaignInventoryUI) { return; }
	RefreshCampaignSquadStatus();
	RefreshPowerUI();
	AGeneratedCampaignPlayer* Droid = CurrentDroid(this);
	if (!Droid || !Droid->Bag || !Droid->Items) { return; }
	if (HasValidChestContext() && CampaignInventoryUI->Container)
	{
		for (UContainerSlotWidget* Slot : CampaignInventoryUI->Container->ContainerSlots)
		{ if (Slot && OpenCampaignChest->ContainerInventoryComponent->Inventory.IsValidIndex(Slot->Index)) { Slot->DisplayedChestSource = OpenCampaignChest->ContainerInventoryComponent->Inventory[Slot->Index]; Slot->ItemInformation = ToItemInformation(Slot->DisplayedChestSource, this); } }
	}
	const int32 BagSize = Droid->Bag->Inventory.Num();
	if (CampaignInventoryUI->InventorySlots.Num() != CampaignEquipmentSlots + BagSize)
	{
		UClass* SlotClass = LoadClass<UInventorySlotWidget>(nullptr, TEXT("/Game/UI/WBP_InventorySlot.WBP_InventorySlot_C"));
		if (!SlotClass) { Message(TEXT("Cannot rebuild backpack UI: slot asset missing."), true); return; }
		CampaignInventoryUI->Inventory->InventoryGridPanel->ClearChildren();
		CampaignInventoryUI->InventorySlots.SetNum(CampaignEquipmentSlots);
		for (int32 BagSlot = 0; BagSlot < BagSize; ++BagSlot)
		{
			UInventorySlotWidget* Widget = CreateWidget<UInventorySlotWidget>(this, SlotClass);
			if (!Widget) { Message(TEXT("Cannot create backpack UI slot."), true); return; }
			Widget->Index = CampaignBagDisplayOffset + BagSlot;
			if (!CampaignInventoryUI->Inventory->InventoryGridPanel->AddChildToUniformGrid(Widget, BagSlot / 6, BagSlot % 6))
			{ Message(TEXT("Cannot attach backpack UI slot."), true); return; }
			CampaignInventoryUI->InventorySlots.Add(Widget);
		}
	}
	if (CampaignInventoryUI->Equipment->InventorySlot_25)
	{ CampaignInventoryUI->Equipment->InventorySlot_25->SetToolTipText(FText::FromString(FString::Printf(TEXT("Backpack / Survey Sensor | %d bag slots"), BagSize))); }
	Droid->SelectedItem = FMath::Clamp(Droid->SelectedItem, 0, BagSize + CampaignEquipmentSlots - 1);
	for (int32 Slot = 0; Slot < CampaignEquipmentSlots; ++Slot)
	{
		if (CampaignInventoryUI->InventorySlots.IsValidIndex(Slot))
		{ CampaignInventoryUI->InventorySlots[Slot]->DisplayedChestSource = Droid->Items->Equipment[Slot]; CampaignInventoryUI->InventorySlots[Slot]->ItemInformation = ToItemInformation(Droid->Items->Equipment[Slot], this); }
	}
	for (int32 Slot = 0; Slot < BagSize; ++Slot)
	{
		const int32 DisplayIndex = CampaignBagDisplayOffset + Slot;
		if (CampaignInventoryUI->InventorySlots.IsValidIndex(DisplayIndex) && Droid->Bag->Inventory.IsValidIndex(Slot))
		{ CampaignInventoryUI->InventorySlots[DisplayIndex]->DisplayedChestSource = Droid->Bag->Inventory[Slot]; CampaignInventoryUI->InventorySlots[DisplayIndex]->ItemInformation = ToItemInformation(Droid->Bag->Inventory[Slot], this); }
	}
	TArray<F_ItemInformation>& Hotbar = DroidHotbars.FindOrAdd(Droid->DroidId);
	Hotbar.SetNum(8);
	TArray<int32>& HotbarSources = DroidHotbarSourceSlots.FindOrAdd(Droid->DroidId);
	if (HotbarSources.Num() != 8) { HotbarSources.Init(INDEX_NONE, 8); }
	if (CampaignInventoryUI->Hotbar)
	{
		for (int32 Slot = 0; Slot < FMath::Min(8, CampaignInventoryUI->Hotbar->HotbarSlots.Num()); ++Slot)
		{
			UHotbarSlotWidget* Widget = CampaignInventoryUI->Hotbar->HotbarSlots[Slot];
			if (!Widget) { continue; }
			const F_ItemInformation& Bound = Hotbar[Slot];
			bool StillOwned = false;
			if (!Bound.ID.IsNone())
			{
				if (Bound.InstanceId.IsValid())
				{
					for (int32 BagSlot = 0; BagSlot < Droid->Bag->Inventory.Num(); ++BagSlot)
					{ const F_InventoryItem& Item = Droid->Bag->Inventory[BagSlot]; if (Item.ID == Bound.ID && Item.Instance.Identity == Bound.InstanceId) { HotbarSources[Slot] = CampaignBagDisplayOffset + BagSlot; StillOwned = true; break; } }
					if (!StillOwned)
					{ for (int32 GearSlot = 0; GearSlot < Droid->Items->Equipment.Num(); ++GearSlot) { const F_InventoryItem& Item = Droid->Items->Equipment[GearSlot]; if (Item.ID == Bound.ID && Item.Instance.Identity == Bound.InstanceId) { HotbarSources[Slot] = GearSlot; StillOwned = true; break; } } }
				}
				else if (const F_InventoryItem* Item = ItemAtDisplaySlot(Droid, HotbarSources[Slot]))
				{ StillOwned = Item->ID == Bound.ID && !Item->Instance.Version && Item->Amount == Bound.Amount; }
			}
			if (!StillOwned) { Hotbar[Slot] = F_ItemInformation(); HotbarSources[Slot] = INDEX_NONE; }
			Widget->ItemInformation = Hotbar[Slot];
		}
	}
}

bool AGeneratedCampaignController::ValidateDrag(const UDragItemOp* Operation) const
{
	if (!Operation) { return false; }
	const AGeneratedCampaignPlayer* Droid = CurrentDroid(this);
	if (!Droid || !Operation->SourceDroidId.IsValid() || Operation->SourceDroidId != Droid->DroidId) { return false; }
	if (Operation->bIsDraggedFromHotbar)
	{
		const TArray<F_ItemInformation>* Hotbar = DroidHotbars.Find(Droid->DroidId);
		const TArray<int32>* Sources = DroidHotbarSourceSlots.Find(Droid->DroidId);
		if (!Hotbar || !Sources || !Hotbar->IsValidIndex(Operation->Index) || !Sources->IsValidIndex(Operation->Index) ||
			(*Hotbar)[Operation->Index].ID != Operation->DraggedItemInformation.ID || (*Hotbar)[Operation->Index].InstanceId != Operation->DraggedItemInformation.InstanceId) { return false; }
		const F_InventoryItem* Source = ItemAtDisplaySlot(Droid, (*Sources)[Operation->Index]);
		return Source && Source->ID == Operation->DraggedItemInformation.ID && Source->Instance.Identity == Operation->DraggedItemInformation.InstanceId && Source->Amount == Operation->DraggedItemInformation.Amount;
	}
	if (Operation->bIsDraggedFromContainer) { return IsChestDragCurrent(Operation); }
	if (!Operation->bIsDraggedFromInventory) { return false; }
	const F_InventoryItem* Item = ItemAtDisplaySlot(Droid, Operation->Index);
	return Item && Item->ID == Operation->DraggedItemInformation.ID && Item->Instance.Identity == Operation->DraggedItemInformation.InstanceId &&
		Item->Amount == Operation->DraggedItemInformation.Amount;
}

void AGeneratedCampaignController::UIGetPlayerStats_Implementation(int32& Gold, int32& Damage, int32& Armour, int32& Strength, int32& Dexterity, int32& Inteligence, int32& InventorySize)
{
	Gold = 0; Damage = Armour = Inteligence = 0; Strength = Dexterity = 10; InventorySize = CurrentDroid(this) ? CurrentDroid(this)->Bag->Inventory.Num() : 64;
	if (const AGeneratedCampaignGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<AGeneratedCampaignGameMode>() : nullptr) { Gold = Mode->Gold; }
	if (const AGeneratedCampaignPlayer* Droid = CurrentDroid(this); Droid && Droid->Items)
	{
		const FItemEquipmentStats Stats = Droid->Items->Stats();
		const F_InventoryItem& Weapon = Droid->Items->Equipment[int32(E_EquipmentSlot::ES_Weapon)];
		Damage = FMath::RoundToInt(Weapon.Damage); Armour = FMath::RoundToInt(Stats.Armour); Strength = Stats.Strength; Dexterity = Stats.Dexterity;
	}
}

void AGeneratedCampaignController::UIGetIsShiftKeyDown_Implementation(bool& IsShiftKeyDown)
{
	IsShiftKeyDown = IsInputKeyDown(EKeys::LeftShift) || IsInputKeyDown(EKeys::RightShift);
}

void AGeneratedCampaignController::UIGetToolTipInfo_Implementation(FName ItemID, F_InventoryItem& InventoryItem)
{
	if (const AGeneratedCampaignPlayer* Droid = CurrentDroid(this))
	{
		if (const F_InventoryItem* Item = Droid->Bag->Inventory.FindByPredicate([ItemID](const F_InventoryItem& Candidate) { return Candidate.ID == ItemID; })) { InventoryItem = *Item; return; }
		if (const F_InventoryItem* Item = Droid->Items->Equipment.FindByPredicate([ItemID](const F_InventoryItem& Candidate) { return Candidate.ID == ItemID; })) { InventoryItem = *Item; return; }
	}
	if (UDataTable* Table = LoadObject<UDataTable>(nullptr, TEXT("/Game/Items/ItemLists/ItemDataTable.ItemDataTable")))
	{
		TArray<FName> Names; Table->GetRowMap().GetKeys(Names); Names.Sort(FNameLexicalLess());
		for (const FName Name : Names)
		{
			if (const F_InventoryItem* Row = Table->FindRow<F_InventoryItem>(Name, TEXT("Campaign item tooltip"), false); Row && Row->ID == ItemID)
			{ InventoryItem = *Row; return; }
		}
	}
}

void AGeneratedCampaignController::UISetIsMouseOverUI_Implementation(bool IsMouseOverUI) { bIsMouseOverInventoryUI = IsMouseOverUI; }
void AGeneratedCampaignController::UICloseInventory_Implementation() { if (AGeneratedCampaignPlayer* Droid = CurrentDroid(this); Droid && Droid->ShowInventory) { ToggleCampaignInventory(); } }
void AGeneratedCampaignController::UICloseEquipment_Implementation() { UICloseInventory_Implementation(); }
void AGeneratedCampaignController::UICloseContainer_Implementation() { CloseChest(); }

void AGeneratedCampaignController::UIEquipInventoryItem_Implementation(int32 FromSlot, int32 ToSlot)
{
	if (ItemAtDisplaySlot(CurrentDroid(this), FromSlot) && FromSlot >= CampaignBagDisplayOffset && ToSlot >= 0 && ToSlot < CampaignEquipmentSlots)
	{ ServerInventoryUIAction(EquipAction, CurrentDroid(this) ? CurrentDroid(this)->DroidId : FGuid(), FromSlot, ToSlot, 0, ItemAtDisplaySlot(CurrentDroid(this), FromSlot) ? ItemAtDisplaySlot(CurrentDroid(this), FromSlot)->ID : NAME_None, ItemAtDisplaySlot(CurrentDroid(this), FromSlot) ? ItemAtDisplaySlot(CurrentDroid(this), FromSlot)->Instance.Identity : FGuid()); }
}

void AGeneratedCampaignController::UIUnequipInventoryItem_Implementation(int32 FromSlot, int32 ToSlot)
{
	const F_InventoryItem* Item = ItemAtDisplaySlot(CurrentDroid(this), FromSlot);
	if (FromSlot >= 0 && FromSlot < CampaignEquipmentSlots && ToSlot >= CampaignBagDisplayOffset && ItemAtDisplaySlot(CurrentDroid(this), ToSlot) && Item)
	{ ServerInventoryUIAction(UnequipAction, CurrentDroid(this)->DroidId, FromSlot, ToSlot, 0, Item->ID, Item->Instance.Identity); }
}

void AGeneratedCampaignController::UIMoveInventoryItem_Implementation(int32 FromSlot, int32 ToSlot)
{
	const F_InventoryItem* Item = ItemAtDisplaySlot(CurrentDroid(this), FromSlot);
	if (Item && FromSlot >= CampaignBagDisplayOffset && ToSlot >= CampaignBagDisplayOffset && ItemAtDisplaySlot(CurrentDroid(this), ToSlot))
	{ ServerInventoryUIAction(MoveAction, CurrentDroid(this)->DroidId, FromSlot, ToSlot, 0, Item->ID, Item->Instance.Identity); }
}

void AGeneratedCampaignController::UISplitInventoryItem_Implementation(int32 FromSlot, int32 ToSlot, int32 Amount)
{
	const F_InventoryItem* Item = ItemAtDisplaySlot(CurrentDroid(this), FromSlot);
	if (Item && FromSlot >= CampaignBagDisplayOffset && ToSlot >= CampaignBagDisplayOffset && Item->Instance.Version == 0)
	{ ServerInventoryUIAction(SplitAction, CurrentDroid(this)->DroidId, FromSlot, ToSlot, Amount, Item->ID, Item->Instance.Identity); }
}

void AGeneratedCampaignController::UISplitItemFromInventory_Implementation(int32 FromSlot, int32 ToSlot, int32 Amount)
{
	HandleChestTransfer(FromSlot, ToSlot, Amount, false, true, true);
}

void AGeneratedCampaignController::UIUseInventoryItem_Implementation(int32 Slot)
{
	const F_InventoryItem* Item = ItemAtDisplaySlot(CurrentDroid(this), Slot);
	if (Item)
	{
		const int32 Kind = UItemisationLibrary::PowerKind(*Item);
		const uint8 Action = Kind == 2 ? BatteryTransferAction : Kind == 3 ? FuelAction : UseAction;
		ServerInventoryUIAction(Action, CurrentDroid(this)->DroidId, Slot, INDEX_NONE, IsInputKeyDown(EKeys::LeftShift) || IsInputKeyDown(EKeys::RightShift), Item->ID, Item->Instance.Identity);
	}
}

void AGeneratedCampaignController::UIDropInventoryItem_Implementation(int32 Slot)
{
	const F_InventoryItem* Item = ItemAtDisplaySlot(CurrentDroid(this), Slot);
	if (Item && Slot >= CampaignBagDisplayOffset) { ServerInventoryUIAction(DropAction, CurrentDroid(this)->DroidId, Slot, INDEX_NONE, 0, Item->ID, Item->Instance.Identity); }
}

void AGeneratedCampaignController::UIMoveHotbarItem_Implementation(int32 FromSlot, int32 ToSlot, bool bIsDraggedFromInventory, bool bIsDraggedFromHotbar)
{
	AGeneratedCampaignPlayer* Droid = CurrentDroid(this);
	if (!Droid || ToSlot < 0 || ToSlot >= 8) { return; }
	TArray<F_ItemInformation>& Hotbar = DroidHotbars.FindOrAdd(Droid->DroidId); Hotbar.SetNum(8);
	TArray<int32>& Sources = DroidHotbarSourceSlots.FindOrAdd(Droid->DroidId);
	if (Sources.Num() != 8) { Sources.Init(INDEX_NONE, 8); }
	if (bIsDraggedFromHotbar)
	{
		if (!Hotbar.IsValidIndex(FromSlot)) { return; }
		Hotbar.Swap(FromSlot, ToSlot); Sources.Swap(FromSlot, ToSlot);
	}
	else if (bIsDraggedFromInventory && FromSlot >= 0 && ItemAtDisplaySlot(Droid, FromSlot))
	{
		if (FromSlot >= 1000) { Message(TEXT("Installed power equipment cannot be bound to the hotbar; drag it into the bag first.")); return; }
		const F_InventoryItem* Item = ItemAtDisplaySlot(Droid, FromSlot);
		if (!Item || Item->ID.IsNone()) { return; }
		Hotbar[ToSlot] = ToItemInformation(*Item, this); Sources[ToSlot] = FromSlot;
	}
	else { return; }
	RefreshCampaignInventoryUI();
}

void AGeneratedCampaignController::UIClearHotbarItem_Implementation(int32 Slot)
{
	if (AGeneratedCampaignPlayer* Droid = CurrentDroid(this))
	{
		TArray<F_ItemInformation>& Hotbar = DroidHotbars.FindOrAdd(Droid->DroidId); Hotbar.SetNum(8);
		TArray<int32>& Sources = DroidHotbarSourceSlots.FindOrAdd(Droid->DroidId); if (Sources.Num() != 8) { Sources.Init(INDEX_NONE, 8); }
		if (Hotbar.IsValidIndex(Slot)) { Hotbar[Slot] = F_ItemInformation(); Sources[Slot] = INDEX_NONE; RefreshCampaignInventoryUI(); }
	}
}

void AGeneratedCampaignController::UseHotbarSlot(int32 Slot)
{
	AGeneratedCampaignPlayer* Droid = CurrentDroid(this);
	TArray<F_ItemInformation>* Hotbar = Droid ? DroidHotbars.Find(Droid->DroidId) : nullptr;
	if (!Hotbar || !Hotbar->IsValidIndex(Slot) || (*Hotbar)[Slot].ID.IsNone()) { return; }
	const F_ItemInformation Binding = (*Hotbar)[Slot];
	const TArray<int32>* Sources = DroidHotbarSourceSlots.Find(Droid->DroidId);
	const int32 SourceSlot = Sources && Sources->IsValidIndex(Slot) ? (*Sources)[Slot] : INDEX_NONE;
	const F_InventoryItem* Item = ItemAtDisplaySlot(Droid, SourceSlot);
	if (Item && Item->ID == Binding.ID && Item->Instance.Identity == Binding.InstanceId && Item->Amount == Binding.Amount)
	{
		if (SourceSlot < CampaignBagDisplayOffset || SourceSlot >= 1000) { Message(TEXT("Equipped hotbar items cannot be activated directly.")); return; }
		ServerInventoryUIAction(UseAction, Droid->DroidId, SourceSlot, INDEX_NONE, 0, Item->ID, Item->Instance.Identity); return;
	}
	UIClearHotbarItem_Implementation(Slot);
	Message(TEXT("Hotbar item is no longer available."));
}
void AGeneratedCampaignController::UseHotbarOne() { UseHotbarSlot(0); }
void AGeneratedCampaignController::UseHotbarTwo() { UseHotbarSlot(1); }
void AGeneratedCampaignController::UseHotbarThree() { UseHotbarSlot(2); }
void AGeneratedCampaignController::UseHotbarFour() { UseHotbarSlot(3); }
void AGeneratedCampaignController::UseHotbarFive() { UseHotbarSlot(4); }
void AGeneratedCampaignController::UseHotbarSix() { UseHotbarSlot(5); }
void AGeneratedCampaignController::UseHotbarSeven() { UseHotbarSlot(6); }
void AGeneratedCampaignController::UseHotbarEight() { UseHotbarSlot(7); }

bool AGeneratedCampaignController::OpenChest(AGeneratedChest* Chest)
{
	FString Error;
	AGeneratedCampaignPlayer* Droid = CurrentDroid(this);
	if (!Chest || !Chest->CanAccess(this, Error) || !CampaignInventoryUI || !CampaignInventoryUI->Container ||
		!CampaignInventoryUI->Container->GridPanel || IsProgramming())
	{ Message(Error.IsEmpty() ? TEXT("Chest interface is unavailable.") : Error); return false; }
	UClass* SlotClass = LoadClass<UContainerSlotWidget>(nullptr, TEXT("/Game/UI/WBP_ContainerSlot.WBP_ContainerSlot_C"));
	if (!SlotClass) { Message(TEXT("Chest slot asset is unavailable.")); return false; }
	CloseChest();
	UContainerWidget* Widget = CampaignInventoryUI->Container;
	Widget->GridPanel->ClearChildren(); Widget->ContainerSlots.Reset();
	for (int32 Index = 0; Index < Chest->ContainerInventoryComponent->Inventory.Num(); ++Index)
	{
		UContainerSlotWidget* Slot = CreateWidget<UContainerSlotWidget>(this, SlotClass);
		if (!Slot) { Widget->GridPanel->ClearChildren(); Widget->ContainerSlots.Reset(); Message(TEXT("Could not create chest slots.")); return false; }
		Slot->Index = Index; Slot->bIsStorageSlot = true;
		if (!Widget->GridPanel->AddChildToGrid(Slot, Index / 4, Index % 4))
		{ Widget->GridPanel->ClearChildren(); Widget->ContainerSlots.Reset(); Message(TEXT("Could not attach chest slots.")); return false; }
		Widget->ContainerSlots.Add(Slot);
	}
	OpenCampaignChest = Chest; ChestDroid = Droid; ++ChestSession; Chest->SetViewer(this);
	Widget->ContainerName = Chest->ActorName; Widget->bIsStorageContainer = true; Widget->ContainerVisibility = ESlateVisibility::Visible;
	if (!Droid->ShowInventory) { ToggleCampaignInventory(); }
	RefreshCampaignInventoryUI();
	return true;
}

void AGeneratedCampaignController::CloseChest()
{
	if (AGeneratedChest* Chest = OpenCampaignChest.Get()) { Chest->ClearViewer(this); }
	OpenCampaignChest.Reset(); ChestDroid.Reset(); ++ChestSession;
	if (CampaignInventoryUI && CampaignInventoryUI->Container) { CampaignInventoryUI->Container->ContainerVisibility = ESlateVisibility::Hidden; }
}

bool AGeneratedCampaignController::HasValidChestContext() const
{
	FString Error;
	const AGeneratedChest* Chest = OpenCampaignChest.Get();
	const AGeneratedCampaignPlayer* Droid = ChestDroid.Get();
	return Chest && Droid && Droid == CurrentDroid(this) && Droid->ShowInventory && !IsProgramming() && Chest->CanAccess(this, Error);
}

void AGeneratedCampaignController::BindChestDrag(UDragItemOp* Operation) const
{
	if (!Operation || !HasValidChestContext()) { return; }
	const AGeneratedCampaignPlayer* Droid = CurrentDroid(this);
	Operation->SourceDroidId = Droid->DroidId;
	Operation->SourceChest = OpenCampaignChest; Operation->ChestSession = ChestSession;
	if (const UContainerSlotWidget* ContainerSlot = Cast<UContainerSlotWidget>(Operation->Payload); ContainerSlot && Operation->bIsDraggedFromContainer)
	{ Operation->ChestSourceSnapshot = ContainerSlot->DisplayedChestSource; Operation->HasChestSourceSnapshot = true; }
	else if (const UInventorySlotWidget* InventorySlot = Cast<UInventorySlotWidget>(Operation->Payload); InventorySlot && Operation->bIsDraggedFromInventory)
	{ Operation->ChestSourceSnapshot = InventorySlot->DisplayedChestSource; Operation->HasChestSourceSnapshot = true; }
}

bool AGeneratedCampaignController::IsChestDragCurrent(const UDragItemOp* Operation) const
{
	if (!Operation || !HasValidChestContext() || !Operation->HasChestSourceSnapshot || Operation->SourceChest != OpenCampaignChest ||
		Operation->ChestSession != ChestSession || Operation->SourceDroidId != ChestDroid->DroidId) { return false; }
	const F_InventoryItem* Source = Operation->bIsDraggedFromContainer ?
		(OpenCampaignChest->ContainerInventoryComponent->Inventory.IsValidIndex(Operation->Index) ? &OpenCampaignChest->ContainerInventoryComponent->Inventory[Operation->Index] : nullptr) :
		(Operation->bIsDraggedFromInventory ? ItemAtDisplaySlot(ChestDroid.Get(), Operation->Index) : nullptr);
	return Source && !Source->ID.IsNone() && Source->ID == Operation->DraggedItemInformation.ID &&
		Source->Instance.Identity == Operation->DraggedItemInformation.InstanceId && Source->Amount == Operation->DraggedItemInformation.Amount &&
		F_InventoryItem::StaticStruct()->CompareScriptStruct(Source, &Operation->ChestSourceSnapshot, 0);
}

bool AGeneratedCampaignController::HandleChestTransfer(int32 FromSlot, int32 ToSlot, int32 Amount, bool FromChest, bool ToChest, bool Split)
{
	if (!HasValidChestContext()) { CloseChest(); Message(TEXT("Chest is no longer accessible.")); return false; }
	AGeneratedCampaignPlayer* Droid = CurrentDroid(this);
	UBaseInventoryComponent* Chest = OpenCampaignChest->ContainerInventoryComponent;
	UBaseInventoryComponent* Bag = Droid->Bag;
	const int32 GearSlot = FromChest ? ToSlot : FromSlot;
	const bool Equipment = FromChest != ToChest && !Split && (GearSlot < CampaignEquipmentSlots || GearSlot == 1000 || GearSlot == 1001);
	if (Equipment)
	{
		const int32 ChestSlot = FromChest ? FromSlot : ToSlot;
		if (!Chest->Inventory.IsValidIndex(ChestSlot) || !Bag->Inventory.IsValidIndex(0) || GearSlot < 0)
		{ Message(TEXT("Invalid chest or equipment slot.")); return false; }
		const F_InventoryItem InChest = Chest->Inventory[ChestSlot];
		if (FromChest && InChest.ID.IsNone()) { Message(TEXT("Chest slot is empty.")); return false; }
		const F_InventoryItem SavedBagItem = Bag->Inventory[0];
		Bag->Inventory[0] = InChest;
		bool Success = false;
		if (GearSlot >= 1000)
		{ Success = Droid->Items->ExchangePower(Bag, 0, GearSlot - 1000); }
		else if (FromChest)
		{
			if (int32(InChest.EquipmentSlot) == GearSlot) { Success = Droid->Items->EquipFromBag(Bag, 0); }
			else { Droid->Items->LastError = TEXT("That item does not fit this equipment slot."); }
		}
		else { Success = Droid->Items->UnequipToBagSlot(Bag, GearSlot, 0); }
		if (Success) { Chest->Inventory[ChestSlot] = Bag->Inventory[0]; }
		Bag->Inventory[0] = SavedBagItem;
		if (!Success) { Message(Droid->Items->LastError.IsEmpty() ? TEXT("Equipment exchange failed.") : Droid->Items->LastError); return false; }
		Droid->RefreshArmourVisuals(); RefreshCampaignInventoryUI(); Message(TEXT("Chest updated.")); return true;
	}
	UBaseInventoryComponent* Source = FromChest ? Chest : Bag;
	UBaseInventoryComponent* Destination = ToChest ? Chest : Bag;
	const int32 From = FromChest ? FromSlot : FromSlot - CampaignBagDisplayOffset;
	const int32 To = ToChest ? ToSlot : ToSlot - CampaignBagDisplayOffset;
	if (!Source->Inventory.IsValidIndex(From) || !Destination->Inventory.IsValidIndex(To) || (Source == Destination && From == To))
	{ Message(TEXT("Invalid chest transfer slots.")); return false; }
	F_InventoryItem A = Source->Inventory[From], B = Destination->Inventory[To];
	if (A.ID.IsNone() || !A.Icon || A.Amount <= 0 || (B.ID.IsNone() != (B.Icon == nullptr)))
	{ Message(TEXT("The source or destination item is invalid.")); return false; }
	const bool Empty = B.ID.IsNone();
	if (Split)
	{
		if (A.Instance.Version || !A.bStackable || Amount <= 0 || Amount >= A.Amount ||
			(!Empty && (!UItemisationLibrary::CanStack(A, B) || B.Amount < 0 || Amount > B.MaxStackSize - B.Amount)) ||
			(Empty && Amount > A.MaxStackSize))
		{ Message(TEXT("The destination cannot accept that stack split.")); return false; }
		if (Empty) { B = A; B.Amount = Amount; } else { B.Amount += Amount; }
		A.Amount -= Amount;
	}
	else if (!Empty && UItemisationLibrary::CanStack(A, B))
	{
		const int32 Transfer = FMath::Min(A.Amount, FMath::Max(0, B.MaxStackSize - B.Amount));
		if (Transfer <= 0) { Message(TEXT("The destination stack is full.")); return false; }
		B.Amount += Transfer; A.Amount -= Transfer; if (!A.Amount) { A = F_InventoryItem(); }
	}
	else { Swap(A, B); }
	Source->Inventory[From] = A; Destination->Inventory[To] = B;
	RefreshCampaignInventoryUI(); Message(TEXT("Chest updated.")); return true;
}

void AGeneratedCampaignController::UIUseContainerItem_Implementation(int32 Slot)
{
	if (!HasValidChestContext()) { CloseChest(); Message(TEXT("Chest is no longer accessible.")); return; }
	AGeneratedCampaignPlayer* Droid = CurrentDroid(this);
	int32 Empty = INDEX_NONE; bool Found = false; Droid->Bag->GetEmptyInventorySpace(Empty, Found);
	if (!Found) { Message(TEXT("Inventory is full.")); return; }
	HandleChestTransfer(Slot, CampaignBagDisplayOffset + Empty, 0, true, false);
}
void AGeneratedCampaignController::UIMoveContainerItem_Implementation(int32 From, int32 To) { HandleChestTransfer(From, To, 0, true, true); }
void AGeneratedCampaignController::UITakeContainerItem_Implementation(int32 From, int32 To) { HandleChestTransfer(From, To, 0, true, false); }
void AGeneratedCampaignController::UIDepositContainerItem_Implementation(int32 From, int32 To) { HandleChestTransfer(From, To, 0, false, true); }
void AGeneratedCampaignController::UIEquipFromContainer_Implementation(int32 From, int32 To) { HandleChestTransfer(From, To, 0, true, false); }
void AGeneratedCampaignController::UIUnEquipToContainer_Implementation(int32 From, int32 To) { HandleChestTransfer(From, To, 0, false, true); }
void AGeneratedCampaignController::UISplitContainerItem_Implementation(int32 From, int32 To, int32 Amount) { HandleChestTransfer(From, To, Amount, true, true, true); }
void AGeneratedCampaignController::UISplitItemFromContainer_Implementation(int32 From, int32 To, int32 Amount) { HandleChestTransfer(From, To, Amount, true, false, true); }

void AGeneratedCampaignController::ServerInventoryUIAction_Implementation(uint8 Action, FGuid DroidId, int32 FromSlot, int32 ToSlot, int32 Amount, FName ItemId, FGuid InstanceId)
{
	AGeneratedCampaignGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<AGeneratedCampaignGameMode>() : nullptr;
	AGeneratedCampaignPlayer* Droid = CurrentDroid(this);
	if (!Mode || !Droid || Mode->IsLoading() || (GetNetMode() != NM_Standalone && !IsWorldReady()) || !ControlsDroid(DroidId) || Droid->DroidId != DroidId || !Mode->Squad.Contains(Droid) ||
		Action > FuelAction || Droid->Health <= 0)
	{ ClientCampaignStatus(TEXT("Inventory action rejected: controlled droid or campaign is unavailable.")); return; }
	const F_InventoryItem* Source = ItemAtDisplaySlot(Droid, FromSlot);
	if (!Source || ItemId.IsNone() || Source->ID != ItemId || Source->Instance.Identity != InstanceId)
	{ ClientCampaignStatus(TEXT("Inventory changed before the operation; action cancelled.")); ClientRefreshInventoryUI(); return; }
	bool Success = false;
	FString Error;
	const int32 BagFrom = FromSlot - CampaignBagDisplayOffset;
	const int32 BagSize = Droid->Bag->Inventory.Num();
	switch (Action)
	{
	case PowerExchangeAction:
	{
		const int32 PowerSlot = FromSlot >= 1000 ? FromSlot - 1000 : ToSlot - 1000;
		const int32 Index = FromSlot >= 1000 ? ToSlot - CampaignBagDisplayOffset : BagFrom;
		Success = Droid->Items->ExchangePower(Droid->Bag, Index, PowerSlot); Error = Droid->Items->LastError; break;
	}
	case BatteryTransferAction:
		Success = Droid->Items->TransferBattery(Droid->Bag, BagFrom, Amount != 0); Error = Droid->Items->LastError; break;
	case FuelAction:
		Success = Droid->Items->LoadFuel(Droid->Bag, BagFrom); Error = Droid->Items->LastError; break;
	case MoveAction:
	{
		const int32 BagTo = ToSlot - CampaignBagDisplayOffset;
		if (BagFrom < 0 || BagFrom >= BagSize || BagTo < 0 || BagTo >= BagSize || BagFrom == BagTo) { Error = TEXT("Invalid bag destination."); break; }
		F_InventoryItem A = Droid->Bag->Inventory[BagFrom], B = Droid->Bag->Inventory[BagTo];
		if (UItemisationLibrary::CanStack(A, B))
		{
			const int32 Transfer = FMath::Min(A.Amount, FMath::Max(0, B.MaxStackSize - B.Amount));
			if (Transfer <= 0) { Error = TEXT("The destination stack is full."); break; }
			SetStackAmount(Droid->Bag, BagTo, B.Amount + Transfer); SetStackAmount(Droid->Bag, BagFrom, A.Amount - Transfer); Success = true;
		}
		else if (Droid->Bag->SetInventoryItem(BagFrom, B) && Droid->Bag->SetInventoryItem(BagTo, A)) { Success = true; }
		else { Droid->Bag->SetInventoryItem(BagFrom, A); Droid->Bag->SetInventoryItem(BagTo, B); Error = TEXT("Bag swap failed; both items were retained."); }
		break;
	}
	case EquipAction:
		if (BagFrom < 0 || BagFrom >= BagSize || ToSlot < 0 || ToSlot >= CampaignEquipmentSlots) { Error = TEXT("Invalid equipment destination."); break; }
		if (int32(Source->EquipmentSlot) != ToSlot) { Error = TEXT("That item does not fit this equipment slot."); break; }
		Success = Droid->Items->EquipFromBag(Droid->Bag, BagFrom); Error = Droid->Items->LastError; break;
	case UnequipAction:
	{
		const int32 GearSlot = FromSlot;
		const int32 BagTo = ToSlot - CampaignBagDisplayOffset;
		if (GearSlot < 0 || GearSlot >= CampaignEquipmentSlots || BagTo < 0 || BagTo >= BagSize || Source->ID.IsNone()) { Error = TEXT("Invalid equipment or bag slot."); break; }
		Success = Droid->Items->UnequipToBagSlot(Droid->Bag, GearSlot, BagTo); Error = Droid->Items->LastError;
		break;
	}
	case UseAction:
		if (FromSlot < CampaignBagDisplayOffset || BagFrom < 0 || BagFrom >= BagSize) { Error = TEXT("Only bag items can be used here."); break; }
		if (UItemisationLibrary::PowerKind(*Source) == 0 || UItemisationLibrary::PowerKind(*Source) == 1)
		{ Success = Droid->Items->ExchangePower(Droid->Bag, BagFrom, UItemisationLibrary::PowerKind(*Source)); Error = Droid->Items->LastError; }
		else if (UItemisationLibrary::PowerKind(*Source) == 2)
		{ Success = Droid->Items->TransferBattery(Droid->Bag, BagFrom, false); Error = Droid->Items->LastError; }
		else if (UItemisationLibrary::PowerKind(*Source) == 3)
		{ Success = Droid->Items->LoadFuel(Droid->Bag, BagFrom); Error = Droid->Items->LastError; }
		else if (Source->ItemType == E_ItemType::IT_Equipment)
		{ Success = Droid->Items->EquipFromBag(Droid->Bag, BagFrom); Error = Droid->Items->LastError; }
		else if (IsCampaignSupply(*Source))
		{ const int32 Remaining = Source->Amount - 1; Droid->Items->Supply(); Droid->Health = FMath::Min(100.f, Droid->Health + 25); SetStackAmount(Droid->Bag, BagFrom, Remaining); Success = true; }
		else { Error = TEXT("This item has no direct use action."); }
		break;
	case DropAction:
		if (FromSlot < CampaignBagDisplayOffset || BagFrom < 0 || BagFrom >= BagSize) { Error = TEXT("Equipped items cannot be dropped directly."); break; }
		{
			const int32 PreviousIndex = Droid->SelectedItem; const bool PreviousVisible = Droid->ShowInventory;
			Droid->SelectedItem = BagFrom; Droid->ShowInventory = true; Droid->DropSelected();
			Success = Droid->Bag->Inventory[BagFrom].ID.IsNone(); Droid->SelectedItem = PreviousIndex; Droid->ShowInventory = PreviousVisible;
			if (!Success) { Error = Status.IsEmpty() ? TEXT("Drop failed; the item remains in the bag.") : Status; }
		}
		break;
	case SplitAction:
	{
		const int32 BagTo = ToSlot - CampaignBagDisplayOffset;
		if (BagFrom < 0 || BagFrom >= BagSize || BagTo < 0 || BagTo >= BagSize || BagFrom == BagTo || Amount <= 0 || Source->Instance.Version || !Source->bStackable)
		{ Error = TEXT("Only legacy stackable items can be split."); break; }
		const F_InventoryItem From = Droid->Bag->Inventory[BagFrom], To = Droid->Bag->Inventory[BagTo];
		if (Amount >= From.Amount) { Error = TEXT("A split must leave at least one item in the source stack."); break; }
		if (To.ID.IsNone() || !To.Icon)
		{
			F_InventoryItem NewStack = From; NewStack.Amount = Amount;
			if (Droid->Bag->SetInventoryItem(BagTo, NewStack)) { SetStackAmount(Droid->Bag, BagFrom, From.Amount - Amount); Success = true; }
		}
		else if (UItemisationLibrary::CanStack(From, To) && To.Amount + Amount <= To.MaxStackSize)
		{ SetStackAmount(Droid->Bag, BagTo, To.Amount + Amount); SetStackAmount(Droid->Bag, BagFrom, From.Amount - Amount); Success = true; }
		if (!Success) { Error = TEXT("The destination cannot accept that stack split."); }
		break;
	}
	default: break;
	}
	if (Success)
	{
		Droid->RefreshArmourVisuals();
		ClientCampaignStatus(TEXT("Inventory updated.")); ClientRefreshInventoryUI();
	}
	else { ClientCampaignStatus(Error.IsEmpty() ? TEXT("Inventory operation failed; no item was removed.") : Error); }
}

void AGeneratedCampaignController::ClientRefreshInventoryUI_Implementation() { RefreshCampaignInventoryUI(); }

bool AGeneratedCampaignController::HandlePowerDrop(const UDragItemOp* Operation, int32 Destination)
{
	AGeneratedCampaignPlayer* Droid = CurrentDroid(this);
	if (!Droid || !ValidateDrag(Operation)) { return false; }
	const bool FromPower = Operation->Index == 1000 || Operation->Index == 1001;
	const bool ToPower = Destination == 1000 || Destination == 1001;
	const int32 BagDisplay = FromPower ? Destination : Operation->Index;
	if (FromPower == ToPower || BagDisplay < CampaignBagDisplayOffset || !Droid->Bag->Inventory.IsValidIndex(BagDisplay - CampaignBagDisplayOffset))
	{ Message(TEXT("Drag power equipment between its torso slot and your bag.")); return false; }
	Status.Empty();
	ServerInventoryUIAction(PowerExchangeAction, Droid->DroidId, Operation->Index, Destination, 0, Operation->DraggedItemInformation.ID, Operation->DraggedItemInformation.InstanceId);
	return GetNetMode() == NM_Standalone && Status == TEXT("Inventory updated.");
}

void AGeneratedCampaignController::RefreshPowerUI()
{
	AGeneratedCampaignPlayer* Droid = CurrentDroid(this);
	if (!Droid || !Droid->Items->PhysicalPower || Droid->Items->PowerEquipment.Num() != 2) { return; }
	Droid->Items->SyncPower();
	for (int32 Index = 0; Index < PowerSlots.Num(); ++Index)
	{ if (PowerSlots[Index]) { PowerSlots[Index]->DisplayedChestSource = Droid->Items->PowerEquipment[Index]; PowerSlots[Index]->ItemInformation = ToItemInformation(Droid->Items->PowerEquipment[Index], this); } }
	if (PowerStatus)
	{ PowerStatus->SetText(FText::FromString(FString::Printf(TEXT("Battery %.1f/%.0f | Fuel %.1f | %s %.0f/s | %s%s"), Droid->Items->Energy, Droid->Items->Stats().Capacity,
		Droid->Items->PowerEquipment[1].Instance.StoredFuel, *UItemisationLibrary::PowerPlantType(Droid->Items->PowerEquipment[1]).ToString(), UItemisationLibrary::GeneratorRate(Droid->Items->PowerEquipment[1]),
		Droid->Items->Energy > 0 ? TEXT("Powered") : TEXT("Reserve mobility"), Droid->ChargingPoint.IsValid() ? TEXT(" | Socket connected") : TEXT("")))); }
}


#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
bool AGeneratedCampaignController::RunInventoryCallbackSmoke(FString& Error)
{
	AGeneratedCampaignGameMode* Mode = GetWorld()->GetAuthGameMode<AGeneratedCampaignGameMode>();
	AGeneratedCampaignPlayer* Droid = CurrentDroid(this);
	if (!Mode || !Droid || Mode->IsLoading() || (GetNetMode() != NM_Standalone && !IsWorldReady()) || !CampaignInventoryUI || CampaignInventoryUI->InventorySlots.Num() != CampaignEquipmentSlots + Droid->Bag->Inventory.Num() ||
		!CampaignInventoryUI->Hotbar || CampaignInventoryUI->Hotbar->HotbarSlots.Num() != 8)
	{ Error = FString::Printf(TEXT("Inventory callback prerequisites: mode=%d droid=%d ready=%d ui=%d slots=%d hotbar=%d hotbar_slots=%d"), !!Mode, !!Droid, IsWorldReady(), !!CampaignInventoryUI, CampaignInventoryUI ? CampaignInventoryUI->InventorySlots.Num() : -1, CampaignInventoryUI && CampaignInventoryUI->Hotbar ? 1 : 0, CampaignInventoryUI && CampaignInventoryUI->Hotbar ? CampaignInventoryUI->Hotbar->HotbarSlots.Num() : -1); return false; }
	const TArray<F_InventoryItem> OriginalBag = Droid->Bag->Inventory;
	Droid->Items->SyncPower();
	const TArray<F_InventoryItem> OriginalEquipment = Droid->Items->Equipment;
	const TArray<F_InventoryItem> OriginalPower = Droid->Items->PowerEquipment;
	const float OriginalEnergy = Droid->Items->Energy, OriginalHealth = Droid->Health;
	const auto OriginalHotbars = DroidHotbars;
	const auto OriginalSources = DroidHotbarSourceSlots;
	const int32 OriginalSquadSlot = Droid->SquadSlot;
	const bool PowerCheckpointSmoke = FParse::Param(FCommandLine::Get(), TEXT("PowerCheckpointSmoke"));
	if (PowerCheckpointSmoke && !Mode->SaveSlot.StartsWith(TEXT("PowerAcceptance_")))
	{ Error = TEXT("Power checkpoint smoke requires an explicit PowerAcceptance_ test slot."); return false; }
	if (PowerCheckpointSmoke && OriginalBag.IsValidIndex(7) && OriginalBag[7].ID == TEXT("Power.ExternalBattery.0"))
	{
		if (OriginalPower.Num() != 2 || OriginalEnergy != 42 || OriginalPower[0].Instance.StoredEnergy != 42 || OriginalPower[1].Instance.StoredFuel != 0 || OriginalBag[7].Instance.StoredEnergy != 10)
		{ Error = TEXT("Physical power checkpoint exact stores did not restore."); return false; }
		UE_LOG(LogTemp, Display, TEXT("PowerCheckpoint RESTORED_PASS energy=42 fuel=0 portable=10"));
	}
	const bool CheckpointSmoke = FParse::Param(FCommandLine::Get(), TEXT("BackpackCheckpointSmoke"));
	if (CheckpointSmoke && !Mode->SaveSlot.StartsWith(TEXT("BackpackAcceptance_")))
	{ Error = TEXT("Backpack checkpoint smoke requires an explicit BackpackAcceptance_ test slot."); return false; }
	if (CheckpointSmoke && OriginalBag.Num() == 128)
	{
		if (UItemisationLibrary::BackpackCapacity(OriginalEquipment[25]) != 128 || OriginalBag[127].ID != TEXT("GeneratedSupplies2") || OriginalBag[127].Amount != 1)
		{ Error = TEXT("Upgraded backpack checkpoint did not restore exact last-slot state."); return false; }
		UE_LOG(LogTemp, Display, TEXT("BackpackCheckpoint RESTORED_PASS: 128 slots, equipped pack and exact last-slot supply."));
	}
	bool Passed = true;
	auto Check = [&](bool Condition, const TCHAR* Label)
	{
		if (!Condition) { if (Passed) { Error = FString::Printf(TEXT("Inventory callback smoke failed: %s"), Label); } Passed = false; }
	};
	UItemCatalog* Catalog = UItemCatalog::CreateDefault(this);
	F_InventoryItem A, B, Capacitor; FString RollError;
	const bool Rolled = UItemisationLibrary::RollItem(Catalog, TEXT("Armour.Human.0"), 20, 1, E_Quality::Q_Common, A, RollError) &&
		UItemisationLibrary::RollItem(Catalog, TEXT("Armour.Human.0"), 21, 1, E_Quality::Q_Common, B, RollError) &&
		UItemisationLibrary::RollItem(Catalog, TEXT("Internal.1"), 22, 1, E_Quality::Q_Legendary, Capacitor, RollError);
	Check(Rolled, TEXT("create test rolls"));
	if (Rolled)
	{
		Droid->Bag->Inventory.Init(F_InventoryItem(), 64);
		Droid->Items->Equipment.Init(F_InventoryItem(), CampaignEquipmentSlots);
		Droid->Items->Energy = FMath::Min(Droid->Items->Energy, Droid->Items->Stats().Capacity);
		Droid->Bag->Inventory[0] = A; Droid->Bag->Inventory[1] = B;
		if (!Droid->ShowInventory) { ToggleCampaignInventory(); }
		Check(Droid->ShowInventory && CampaignInventoryUI->Inventory->InventoryVisable == ESlateVisibility::Visible &&
			CampaignInventoryUI->Equipment->EquipmentVisibility == ESlateVisibility::Visible, TEXT("real inventory and equipment opened"));
		RefreshCampaignInventoryUI();
		const FDragDropEvent Event{FPointerEvent(), TSharedPtr<FDragDropOperation>()};
		auto MakeDrag = [&](int32 Slot)
		{
			UDragItemOp* Op = NewObject<UDragItemOp>(this);
			Op->SourceDroidId = Droid->DroidId; Op->bIsDraggedFromInventory = true; Op->Index = Slot;
			Op->DraggedItemInformation = Slot >= 1000 ? PowerSlots[Slot - 1000]->ItemInformation : CampaignInventoryUI->InventorySlots[Slot]->ItemInformation;
			return Op;
		};
		auto Drop = [&](int32 From, int32 To)
		{
			UInventorySlotWidget* Target = To >= 1000 ? PowerSlots[To - 1000].Get() : CampaignInventoryUI->InventorySlots[To];
			return Target->NativeOnDrop(Target->GetCachedGeometry(), Event, MakeDrag(From));
		};
		Check(Drop(26, 27), TEXT("bag callback accepted"));
		Check(Droid->Bag->Inventory[0].Instance.Identity == B.Instance.Identity && Droid->Bag->Inventory[1].Instance.Identity == A.Instance.Identity,
			TEXT("distinct rolled items swap without stacking"));
		Check(Drop(27, 1), TEXT("wrong equipment drop dispatched"));
		Check(Droid->Bag->Inventory[1].Instance.Identity == A.Instance.Identity && Droid->Items->Equipment[1].ID.IsNone() && Status.Contains(TEXT("does not fit")),
			TEXT("wrong slot rejects with status"));
		Check(Drop(27, 0), TEXT("armour equip callback accepted"));
		Check(Droid->Items->Equipment[0].Instance.Identity == A.Instance.Identity && Droid->Bag->Inventory[1].ID.IsNone(), TEXT("armour equipped exactly"));
		F_InventoryItem* Visual = nullptr;
		TArray<FName> Rows; Droid->ArmourPresentationTable->GetRowMap().GetKeys(Rows); Rows.Sort(FNameLexicalLess());
		for (FName Name : Rows)
		{
			F_InventoryItem* Row = Droid->ArmourPresentationTable->FindRow<F_InventoryItem>(Name, TEXT("Callback smoke"), false);
			if (Row && int32(Row->EquipmentSlot) == 0 && Row->EquipmentMesh) { Visual = Row; break; }
		}
		Check(Visual && Droid->Head->GetStaticMesh() == Visual->EquipmentMesh &&
			(!Visual->EquipmentMaterial || Droid->Head->GetMaterial(0) == Visual->EquipmentMaterial), TEXT("equipped armour uses authored mesh and material"));
		UGeneratedCampaignSave* Snapshot = Mode->Builder && Mode->Builder->CurrentLevel ? Mode->Snapshot(Mode->Builder->CurrentLevel, true) : nullptr;
		if (Snapshot) { Snapshot->Sequence = 1; }
		TArray<uint8> SaveBytes; FString SaveError;
		const bool Serialized = Snapshot && Snapshot->Seal(SaveError) && UGameplayStatics::SaveGameToMemory(Snapshot, SaveBytes);
		UGeneratedCampaignSave* RoundTrip = Serialized ? Cast<UGeneratedCampaignSave>(UGameplayStatics::LoadGameFromMemory(SaveBytes)) : nullptr;
		Check(RoundTrip && RoundTrip->Validate(SaveError) && RoundTrip->Squad.IsValidIndex(OriginalSquadSlot) &&
			RoundTrip->Squad[OriginalSquadSlot].Equipment[0].Instance.Identity == A.Instance.Identity &&
			RoundTrip->Squad[OriginalSquadSlot].Inventory[0].Instance.Identity == B.Instance.Identity,
			TEXT("live callback results survive campaign save serialization"));
		if (!Passed) { UE_LOG(LogTemp, Warning, TEXT("Callback snapshot: snapshot=%d serialized=%d loaded=%d error=%s mode=%s"), !!Snapshot, Serialized, !!RoundTrip, *SaveError, *Mode->LastError); }
		UHotbarSlotWidget* Hotbar = CampaignInventoryUI->Hotbar->HotbarSlots[0];
		Check(Hotbar->NativeOnDrop(Hotbar->GetCachedGeometry(), Event, MakeDrag(0)), TEXT("equipped item hotbar callback"));
		Check(Hotbar->ItemInformation.InstanceId == A.Instance.Identity, TEXT("hotbar binds equipped exact instance"));
		Check(Drop(0, 26), TEXT("occupied bag unequip callback"));
		Check(Droid->Items->Equipment[0].Instance.Identity == B.Instance.Identity && Droid->Bag->Inventory[0].Instance.Identity == A.Instance.Identity, TEXT("compatible occupied destination swaps"));
		Check(Drop(0, 27), TEXT("empty bag unequip callback"));
		Check(Droid->Items->Equipment[0].ID.IsNone() && Droid->Bag->Inventory[1].Instance.Identity == B.Instance.Identity, TEXT("unequip into selected empty slot"));
		Check(!Droid->Head->GetStaticMesh() && Droid->Head->OverrideMaterials.Num() == 0, TEXT("unequip clears armour mesh and material"));
		Droid->Bag->Inventory[2] = Capacitor; RefreshCampaignInventoryUI();
		const int32 CapacitorSlot = int32(Capacitor.EquipmentSlot);
		Check(Drop(28, CapacitorSlot), TEXT("capacitor equip callback"));
		Droid->Items->Energy = Droid->Items->Stats().Capacity;
		Check(Drop(CapacitorSlot, 28), TEXT("capacitor unequip callback"));
		Check(Droid->Items->Energy <= Droid->Items->Stats().Capacity, TEXT("unequip clamps energy"));
		F_InventoryItem Supply; Supply.ID = TEXT("GeneratedSupplies2"); Supply.Icon = A.Icon; Supply.Amount = 3; Supply.bStackable = true; Supply.MaxStackSize = 10;
		Droid->Bag->Inventory[3] = Supply; RefreshCampaignInventoryUI();
		Check(Drop(26, 0), TEXT("equip before incompatible destination"));
		Check(Drop(0, 29), TEXT("occupied destination callback dispatched"));
		Check(Droid->Items->Equipment[0].Instance.Identity == A.Instance.Identity && Droid->Bag->Inventory[3].Amount == 3 &&
			Status.Contains(TEXT("cannot be equipped")), TEXT("incompatible occupied destination rejected without mutation"));
		Check(Drop(0, 26), TEXT("restore armour to bag"));
		UIUseInventoryItem_Implementation(29);
		Check(Droid->Bag->Inventory[3].Amount == 2, TEXT("use consumes one supply"));
		F_InventoryItem Pack;
		Check(UItemisationLibrary::RollItem(Catalog, TEXT("Backpack.3"), 123, 25, E_Quality::Q_Common, Pack, RollError), TEXT("roll backpack"));
		Droid->Bag->Inventory[4] = Pack; RefreshCampaignInventoryUI();
		Check(Drop(30, 25), TEXT("backpack equipment callback"));
		Check(Droid->Bag->Inventory.Num() == 128 && CampaignInventoryUI->InventorySlots.Num() == 154 && Droid->Items->Equipment[25].Instance.Identity == Pack.Instance.Identity, TEXT("backpack expands live UI to 128 slots"));
		Check(Drop(29, 153), TEXT("move supply into upgraded last slot"));
		Check(Droid->Bag->Inventory[127].Amount == 2, TEXT("last upgraded slot receives exact supply"));
		Hotbar = CampaignInventoryUI->Hotbar->HotbarSlots[1];
		Check(Hotbar->NativeOnDrop(Hotbar->GetCachedGeometry(), Event, MakeDrag(153)), TEXT("last-slot hotbar binding"));
		UseHotbarSlot(1); Check(Droid->Bag->Inventory[127].Amount == 1, TEXT("hotbar uses upgraded last slot"));
		Check(Mode->SwitchDroid(this, (OriginalSquadSlot + 1) % 4), TEXT("switch away from upgraded backpack"));
		Check(CampaignInventoryUI->InventorySlots.Num() == CampaignEquipmentSlots + CurrentDroid(this)->Bag->Inventory.Num(), TEXT("other droid gets its own bag size"));
		Check(Mode->SwitchDroid(this, OriginalSquadSlot), TEXT("switch back to upgraded backpack"));
		Check(CampaignInventoryUI->InventorySlots.Num() == 154 && Droid->Bag->Inventory[127].Amount == 1, TEXT("upgraded grid and last-slot item retained after switch"));
		Snapshot = Mode->Snapshot(Mode->Builder->CurrentLevel, true);
		if (Snapshot) { Snapshot->Sequence = 1; }
		SaveBytes.Reset(); SaveError.Empty();
		const bool PackSerialized = Snapshot && Snapshot->Seal(SaveError) && UGameplayStatics::SaveGameToMemory(Snapshot, SaveBytes);
		RoundTrip = PackSerialized ? Cast<UGeneratedCampaignSave>(UGameplayStatics::LoadGameFromMemory(SaveBytes)) : nullptr;
		Check(RoundTrip && RoundTrip->Validate(SaveError) && RoundTrip->Squad[OriginalSquadSlot].Inventory.Num() == 128 &&
			RoundTrip->Squad[OriginalSquadSlot].Inventory[127].Amount == 1 && RoundTrip->Squad[OriginalSquadSlot].Equipment[25].Instance.Identity == Pack.Instance.Identity,
			TEXT("upgraded UI backpack and last-slot item survive campaign serialization"));
		if (CheckpointSmoke)
		{
			Check(Mode->SaveCampaign(), TEXT("write and verify upgraded test checkpoint"));
			if (Passed) { UE_LOG(LogTemp, Display, TEXT("BackpackCheckpoint SAVED_PASS: equipped pack and last-slot supply written and read back.")); }
		}
		Check(Drop(25, 30), TEXT("unsafe backpack removal dispatched"));
		Check(Droid->Bag->Inventory.Num() == 128 && Droid->Items->Equipment[25].Instance.Identity == Pack.Instance.Identity && Status.Contains(TEXT("too small")), TEXT("occupied tail prevents UI backpack removal"));
		Check(Drop(153, 29), TEXT("empty upgraded tail"));
		Check(Drop(25, 30), TEXT("safe backpack removal callback"));
		Check(Droid->Bag->Inventory.Num() == 64 && CampaignInventoryUI->InventorySlots.Num() == 90 && Droid->Bag->Inventory[4].Instance.Identity == Pack.Instance.Identity, TEXT("backpack removal restores baseline UI without item loss"));
		if (Droid->Items->PhysicalPower)
		{
			F_InventoryItem Battery, Generator, Portable, Fuel;
			const int64 PowerSmokeSeed = OriginalPower.IsValidIndex(0) && OriginalPower[0].Instance.Seed == 900 ? 910 : 900;
			Check(UItemisationLibrary::RollItem(Catalog, TEXT("Power.Battery.1"), PowerSmokeSeed, 9, E_Quality::Q_Common, Battery, RollError) &&
				UItemisationLibrary::RollItem(Catalog, TEXT("Power.Generator.1"), PowerSmokeSeed + 1, 9, E_Quality::Q_Common, Generator, RollError) &&
				UItemisationLibrary::RollItem(Catalog, TEXT("Power.ExternalBattery.0"), 902, 1, E_Quality::Q_Common, Portable, RollError) &&
				UItemisationLibrary::RollItem(Catalog, TEXT("Power.Fuel.0"), 903, 1, E_Quality::Q_Common, Fuel, RollError), TEXT("roll physical power items"));
			Battery.Instance.StoredEnergy = 42; Portable.Instance.StoredEnergy = 10;
			Droid->Bag->Inventory[5] = Battery; Droid->Bag->Inventory[6] = Generator; Droid->Bag->Inventory[7] = Portable; Droid->Bag->Inventory[8] = Fuel;
			RefreshCampaignInventoryUI();
			Check(PowerSlots.Num() == 2, TEXT("dedicated torso power slots present"));
			if (PowerSlots.Num() == 2)
			{
				Check(PowerSlots[0]->NativeOnDrop(PowerSlots[0]->GetCachedGeometry(), Event, MakeDrag(31)), TEXT("battery real drop callback"));
				Check(Droid->Items->Energy == 42 && Droid->Items->PowerEquipment[0].Instance.Identity == Battery.Instance.Identity, TEXT("battery swap retains exact charge"));
				Check(PowerSlots[1]->NativeOnDrop(PowerSlots[1]->GetCachedGeometry(), Event, MakeDrag(32)), TEXT("power cell real drop callback"));
				Check(!PowerSlots[1]->NativeOnDrop(PowerSlots[1]->GetCachedGeometry(), Event, MakeDrag(33)), TEXT("wrong power slot rejects portable battery"));
				Check(!Drop(1000, 33), TEXT("occupied incompatible bag rejects battery removal"));
				Check(Droid->Items->Energy == 42 && Droid->Bag->Inventory[7].Instance.Identity == Portable.Instance.Identity, TEXT("failed removal retains both stores"));
				Check(Drop(1000, 35), TEXT("battery unequips to actual empty bag slot"));
				Check(Droid->Items->Energy == 0 && Droid->Items->PowerEquipment[0].ID.IsNone() && Droid->Bag->Inventory[9].Instance.StoredEnergy == 42, TEXT("battery removal preserves charge and clears internal bridge"));
				Check(Drop(35, 1000), TEXT("removed battery re-equips through actual callback"));
				Check(Drop(1001, 36) && Drop(36, 1001), TEXT("power cell unequip and re-equip callbacks"));
			}
			UIUseInventoryItem_Implementation(33);
			Check(Droid->Items->Energy == 52 && Droid->Bag->Inventory[7].Instance.StoredEnergy == 0, TEXT("portable battery UI conserves power"));
			Check(Droid->Items->TransferBattery(Droid->Bag, 7, true), TEXT("charge portable battery in reverse"));
			Check(Droid->Items->Energy == 0 && Droid->Bag->Inventory[7].Instance.StoredEnergy == 52, TEXT("reverse transfer conserves power"));
			UIUseInventoryItem_Implementation(34); Droid->Items->TickPower(1);
			Check(Droid->Items->Energy == 10 && Droid->Bag->Inventory[8].Instance.StoredFuel == 0 && Droid->Items->PowerEquipment[1].Instance.StoredFuel == 90, TEXT("UI fuel consumed by generator exactly"));
			Droid->Items->Energy = 42; Droid->Items->PowerEquipment[1].Instance.StoredFuel = 0; Droid->Bag->Inventory[7].Instance.StoredEnergy = 10; Droid->Items->SyncPower();
			const FTransform BeforeCharging = Droid->GetActorTransform();
			for (const EChargingPointKind Kind : {EChargingPointKind::Console, EChargingPointKind::WallSocket})
			{
				AGeneratedChargingPoint* Point = nullptr;
				for (AActor* Actor : Mode->Builder->CurrentLevel->GameplayActors)
				{
					AGeneratedChargingPoint* Candidate = Cast<AGeneratedChargingPoint>(Actor);
					if (Candidate && Candidate->Kind == Kind && (Mode->Builder->CurrentLevel->ProgressFlags & Candidate->RequiredFlags) == Candidate->RequiredFlags)
					{ Point = Candidate; break; }
				}
				Check(Point != nullptr, TEXT("generated reachable console and wall socket present"));
				if (!Point) { continue; }
				const FVector RoomCenter = Mode->Builder->CurrentLevel->GetActorTransform().TransformPosition(FVector(Mode->Builder->CurrentLevel->Layout.Rooms[Point->StableId].Center));
				FVector Position = Point->GetActorLocation() + (RoomCenter - Point->GetActorLocation()).GetSafeNormal2D() * 160;
				Position.Z = RoomCenter.Z + 90;
				Droid->SetActorLocation(Position, false, nullptr, ETeleportType::TeleportPhysics);
				const float Before = Droid->Items->Energy;
				Check(IUsableInterface::Execute_OnActorUsed(Point, this), TEXT("real charging socket reflected use connects"));
				Point->Tick(1);
				Check(Droid->Items->Energy == Before + Point->Rate(), TEXT("socket adds exact mains output"));
				Check(IUsableInterface::Execute_OnActorUsed(Point, this), TEXT("real socket disconnect callback"));
				Check(Point->Connect(this, 7), TEXT("real socket connects exact portable battery")); Point->Tick(1);
				Check(Droid->Bag->Inventory[7].Instance.StoredEnergy == 10 + Point->Rate(), TEXT("socket charges portable battery without internal drain"));
				Check(Point->Connect(this, 7), TEXT("portable socket disconnect callback"));
				Droid->Bag->Inventory[7].Instance.StoredEnergy = 10;
			}
			Droid->SetActorTransform(BeforeCharging, false, nullptr, ETeleportType::TeleportPhysics);
			Droid->Items->Energy = 42; Droid->Items->SyncPower();
			if (Passed) { UE_LOG(LogTemp, Display, TEXT("ChargingPoints CALLBACKS_PASS console=20 wall=5 internal_and_portable")); }
			RefreshCampaignInventoryUI();
			if (PowerCheckpointSmoke)
			{
				Check(Mode->SaveCampaign(), TEXT("physical power checkpoint written and verified"));
				if (Passed) { UE_LOG(LogTemp, Display, TEXT("PowerCheckpoint SAVED_PASS energy=42 fuel=0 portable=10")); }
			}
			UE_LOG(LogTemp, Display, TEXT("PowerUI CALLBACKS_CHECKED"));
		}
		UDragItemOp* Stale = MakeDrag(26);
		Check(Mode->SwitchDroid(this, (OriginalSquadSlot + 1) % 4), TEXT("switch for stale drag"));
		Check(!CampaignInventoryUI->InventorySlots[27]->NativeOnDrop(CampaignInventoryUI->InventorySlots[27]->GetCachedGeometry(), Event, Stale), TEXT("stale droid drop rejected"));
		Check(CampaignInventoryUI->Hotbar->HotbarSlots[0]->ItemInformation.ID.IsNone(), TEXT("hotbar is per droid"));
		Check(Mode->SwitchDroid(this, OriginalSquadSlot), TEXT("switch back"));
		Check(CampaignInventoryUI->Hotbar->HotbarSlots[0]->ItemInformation.InstanceId == A.Instance.Identity, TEXT("original hotbar restored"));
	}
	if (CurrentDroid(this) != Droid) { Mode->SwitchDroid(this, OriginalSquadSlot); }
	Droid->Bag->Inventory = OriginalBag; Droid->Items->Equipment = OriginalEquipment; Droid->Items->PowerEquipment = OriginalPower;
	Droid->Items->Energy = OriginalEnergy; Droid->Health = OriginalHealth;
	DroidHotbars = OriginalHotbars; DroidHotbarSourceSlots = OriginalSources;
	Droid->RefreshArmourVisuals(); RefreshCampaignInventoryUI();
	return Passed;
}
#endif
