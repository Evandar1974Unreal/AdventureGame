#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "GeneratedCampaign.h"
#include "CampaignSaveBrowser.h"
#include "GeneratedChest.h"
#include "GeneratedLevel.h"
#include "LevelBuilder.h"
#include "BaseInventoryComponent.h"
#include "InventoryLayoutWidget.h"
#include "InventorySlotWidget.h"
#include "ContainerWidget.h"
#include "ContainerSlotWidget.h"
#include "DragItemOp.h"
#include "Components/GridPanel.h"
#include "Components/Button.h"
#include "Components/Border.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextBlock.h"
#include "Camera/CameraComponent.h"
#include "AIController.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/WorldSettings.h"
#include "Kismet/GameplayStatics.h"
#include "Slate/SObjectWidget.h"
#include "Slate/UMGDragDropOp.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCampaignChestUITest, "Adventure.Campaign.ChestUI", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCampaignChestUITest::RunTest(const FString& Parameters)
{
	UWorld::InitializationValues Settings; Settings.CreateNavigation(false);
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr, true, ERHIFeatureLevel::Num, &Settings);
	GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
	UGameInstance* Instance = NewObject<UGameInstance>(GEngine); World->SetGameInstance(Instance);
	World->GetWorldSettings()->DefaultGameMode = AGeneratedCampaignGameMode::StaticClass();
	ON_SCOPE_EXIT { World->DestroyWorld(false); GEngine->DestroyWorldContext(World); };
	FURL URL;
	if (!TestTrue(TEXT("Install campaign mode"), World->SetGameMode(URL))) { return false; }
	World->InitializeActorsForPlay(URL);
	AGeneratedCampaignGameMode* Mode = World->GetAuthGameMode<AGeneratedCampaignGameMode>();
	Mode->ItemCatalog = UItemCatalog::CreateDefault(Mode);
	Mode->Builder = World->SpawnActor<ALevelBuilder>();
	AGeneratedLevel* Level = World->SpawnActor<AGeneratedLevel>(); Mode->Builder->CurrentLevel = Level;
	AGeneratedCampaignController* PC = World->SpawnActor<AGeneratedCampaignController>();
	ULocalPlayer* LocalPlayer = NewObject<ULocalPlayer>(GEngine);
	PC->SetPlayer(LocalPlayer);
	FActorSpawnParameters Spawn; Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AGeneratedCampaignPlayer* Droid = World->SpawnActor<AGeneratedCampaignPlayer>(FVector(0, 0, 100), FRotator::ZeroRotator, Spawn);
	Droid->DroidId = FGuid(1, 2, 3, 4); Droid->Bag->InitInventory(64); Mode->Squad.Add(Droid); PC->Possess(Droid);
	Mode->SaveSlot = TEXT("StatusSelection_") + FGuid::NewGuid().ToString(EGuidFormats::Digits); Mode->CampaignId = FGuid::NewGuid();
	Droid->ShowInventory = true; PC->ToggleSaveBrowser();
	TestNull(TEXT("Inventory blocks save browser"), PC->SaveBrowser.Get());
	Droid->ShowInventory = false; Droid->Health = 0; PC->ToggleSaveBrowser();
	TestTrue(TEXT("Disabled controlled droid can open recovery browser"), PC->SaveBrowser && PC->IsProgramming());
	PC->CloseSaveBrowser(); Droid->Health = 100;
	TestFalse(TEXT("Closing browser releases modal state"), PC->IsProgramming());
	PC->ToggleSaveBrowser();
	TestNotNull(TEXT("Browser reopens"), PC->SaveBrowser.Get());
	PC->UnPossess();
	TestTrue(TEXT("Possession loss closes browser"), !PC->SaveBrowser && !PC->IsProgramming());
	PC->Possess(Droid);
	Mode->ManualSlot = 10; Droid->NextManualSlot();
	TestTrue(TEXT("Manual slot input wraps to one and reports empty slot"), Mode->ManualSlot == 1 && PC->Status.Contains(TEXT("slot 1: empty")));
	Mode->AutosaveSlot = 3; Droid->NextAutosaveSlot();
	TestTrue(TEXT("Autosave selection wraps to one and reports empty slot"), Mode->AutosaveSlot == 1 && PC->Status.Contains(TEXT("slot 1: empty")));
	const FString SettingsSlot = Mode->SaveSlot + TEXT(".Settings");
	ON_SCOPE_EXIT { UGameplayStatics::DeleteGameInSlot(SettingsSlot + TEXT(".A"), 0); UGameplayStatics::DeleteGameInSlot(SettingsSlot + TEXT(".B"), 0); };
	Mode->AutosaveSettings = FCampaignAutosaveSettingsStore(SettingsSlot);
	FString SettingsError;
	if (!TestTrue(TEXT("Load isolated autosave settings"), Mode->AutosaveSettings.Load(Mode->AutosaveMinutes, SettingsError))) { AddError(SettingsError); return false; }
	Droid->ChangeAutosaveInterval();
	TestTrue(TEXT("Autosave interval input selects fifteen minutes"), Mode->AutosaveMinutes == 15 && PC->Status.Contains(TEXT("15 minutes")));
	FCampaignAutosaveSettingsStore SettingsReader(SettingsSlot);
	int32 PersistedMinutes = 0;
	TestTrue(TEXT("Input interval survives a settings reload"), SettingsReader.Load(PersistedMinutes, SettingsError) && PersistedMinutes == 15);
	if (!TestTrue(TEXT("Write incompatible settings fixture"), UGameplayStatics::SaveGameToSlot(NewObject<UGeneratedCampaignSave>(), SettingsSlot + TEXT(".A"), 0))) { return false; }
	AddExpectedError(TEXT("Autosave settings are damaged or unsupported"), EAutomationExpectedErrorFlags::Contains, 1);
	Droid->ChangeAutosaveInterval();
	TestTrue(TEXT("Input reports settings failure without changing interval"), Mode->AutosaveMinutes == 15 && PC->Status.Contains(TEXT("damaged or unsupported")));
	AGeneratedChest* Chest = World->SpawnActor<AGeneratedChest>(FVector(150, 0, 100), FRotator::ZeroRotator, Spawn);
	Chest->Level = Level; Chest->StableId = 42; Chest->InitializeInventory();
	if (!TestEqual(TEXT("Chest initializes sixteen slots"), Chest->ContainerInventoryComponent->Inventory.Num(), 16)) { return false; }
	UClass* LayoutClass = LoadClass<UInventoryLayoutWidget>(nullptr, TEXT("/Game/UI/WBP_InventoryLayout.WBP_InventoryLayout_C"));
	if (!TestNotNull(TEXT("Campaign inventory layout asset"), LayoutClass)) { return false; }
	PC->CampaignInventoryUI = CreateWidget<UInventoryLayoutWidget>(PC, LayoutClass);
	if (!TestNotNull(TEXT("Create actual campaign inventory"), PC->CampaignInventoryUI.Get())) { return false; }
	TSharedPtr<SWidget> LayoutRoot = PC->CampaignInventoryUI->TakeWidget();
	UContainerWidget* Panel = PC->CampaignInventoryUI->Container;
	if (!TestNotNull(TEXT("Container panel"), Panel) || !TestNotNull(TEXT("Container grid"), Panel->GridPanel) || !TestNotNull(TEXT("Close button"), Panel->CloseButton)) { return false; }
	const int32 InitialBindings = Panel->CloseButton->OnClicked.GetAllObjects().FilterByPredicate([Panel](const UObject* Object) { return Object == Panel; }).Num();
	TWeakPtr<SWidget> PreviousRoot = LayoutRoot; LayoutRoot.Reset();
	TestFalse(TEXT("Fixture releases previous Slate root"), PreviousRoot.IsValid());
	LayoutRoot = PC->CampaignInventoryUI->TakeWidget();
	TestTrue(TEXT("Inventory layout reconstructs"), LayoutRoot.IsValid());
	TestEqual(TEXT("Reconstruction does not duplicate close binding"), Panel->CloseButton->OnClicked.GetAllObjects().FilterByPredicate([Panel](const UObject* Object) { return Object == Panel; }).Num(), InitialBindings);
	TestEqual(TEXT("Exactly one native chest close binding"), InitialBindings, 1);

	FString Error; F_InventoryItem Weapon, Other, Pack;
	if (!UItemisationLibrary::RollItem(Mode->ItemCatalog, TEXT("Weapon.Pistol"), 42, 6, E_Quality::Q_Rare, Weapon, Error) ||
		!UItemisationLibrary::RollItem(Mode->ItemCatalog, TEXT("Weapon.Pistol"), 43, 6, E_Quality::Q_Rare, Other, Error) ||
		!UItemisationLibrary::RollItem(Mode->ItemCatalog, TEXT("Backpack.0"), 44, 1, E_Quality::Q_Common, Pack, Error))
	{ AddError(Error); return false; }
	PC->CreateCampaignSquadStatus();
	if (!TestEqual(TEXT("Four squad status panels"), PC->CampaignSquadStatusSlots.Num(), 4)) { return false; }
	AGeneratedCampaignPlayer* Teammate = World->SpawnActor<AGeneratedCampaignPlayer>(FVector(500, 0, 100), FRotator::ZeroRotator, Spawn);
	AAIController* TeammateAI = World->SpawnActor<AAIController>();
	if (!TestNotNull(TEXT("Status teammate"), Teammate) || !TestNotNull(TEXT("Status teammate controller"), TeammateAI)) { return false; }
	TeammateAI->Possess(Teammate);
	Mode->Squad.Add(Teammate);
	Teammate->Health = 75; Teammate->Items->Energy = 42; Teammate->Items->Equipment[int32(E_EquipmentSlot::ES_Weapon)] = Weapon;
	Teammate->InstructionStatus = TEXT("Rule 2: follow leader");
	PC->RefreshCampaignSquadStatus();
	FString Status = PC->CampaignSquadStatusSlots[1]->GetText().ToString();
	TestTrue(TEXT("Squad panel shows actual health and charge"), Status.Contains(TEXT("HP 75")) && Status.Contains(TEXT("Battery 42/")));
	TestTrue(TEXT("Squad panel shows exact weapon and instruction"), Status.Contains(Weapon.Name.ToString()) && Status.Contains(TEXT("Rule 2: follow leader")));
	TestTrue(TEXT("Tooltip retains full instruction and selection hint"), PC->CampaignSquadStatusButtons[1]->GetToolTipText().ToString().Contains(TEXT("Rule 2: follow leader")) && PC->CampaignSquadStatusButtons[1]->GetToolTipText().ToString().Contains(TEXT("Click to select")));
	TestTrue(TEXT("Controlled droid reports direct control"), PC->CampaignSquadStatusSlots[0]->GetText().ToString().Contains(TEXT("Direct control")));
	TestTrue(TEXT("Missing squad member is explicit"), PC->CampaignSquadStatusSlots[2]->GetText().ToString().Contains(TEXT("unavailable")) && PC->CampaignSquadStatusButtons[2]->GetToolTipText().ToString().Contains(TEXT("unavailable")));
	TeammateAI->UnPossess(); PC->RefreshCampaignSquadStatus();
	Status = PC->CampaignSquadStatusSlots[1]->GetText().ToString();
	TestTrue(TEXT("Idle droid does not show stale rule"), Status.Contains(TEXT("IDLE")) && !Status.Contains(TEXT("Rule 2")));
	if (!TestTrue(TEXT("Initialize source physical power"), Droid->Items->InitializePower(2001, 50, false)) ||
		!TestTrue(TEXT("Initialize target physical power"), Teammate->Items->InitializePower(2002, 0, false))) { return false; }
	TestFalse(TEXT("Recharge rejects distant squadmate"), Droid->RechargeSquadmate(Teammate, Error));
	TestTrue(TEXT("Distant rejection keeps charge"), Droid->Items->Energy == 50 && Teammate->Items->Energy == 0);
	Teammate->SetActorLocation(FVector(0, -150, 100), false, nullptr, ETeleportType::TeleportPhysics);
	AActor* ChargeObstacle = World->SpawnActor<AActor>();
	if (!TestNotNull(TEXT("Recharge obstruction"), ChargeObstacle)) { return false; }
	UBoxComponent* Box = NewObject<UBoxComponent>(ChargeObstacle); ChargeObstacle->SetRootComponent(Box);
	Box->SetBoxExtent(FVector(30, 10, 100)); Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Box->SetCollisionResponseToAllChannels(ECR_Ignore); Box->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	Box->RegisterComponent(); ChargeObstacle->SetActorLocation(FVector(0, -75, 100));
	TestFalse(TEXT("Obstructed recharge rejected"), Droid->RechargeSquadmate(Teammate, Error));
	TestTrue(TEXT("Obstructed rejection preserves charge"), Droid->Items->Energy == 50 && Teammate->Items->Energy == 0);
	ChargeObstacle->Destroy();
	Mode->Squad.Remove(Teammate);
	TestFalse(TEXT("Outside squad recharge rejected"), Droid->RechargeSquadmate(Teammate, Error));
	Mode->Squad.Add(Teammate);
	Teammate->Health = 0;
	TestFalse(TEXT("Destroyed droid recharge rejected"), Droid->RechargeSquadmate(Teammate, Error));
	Teammate->Health = 75; Droid->ShowInventory = true;
	TestFalse(TEXT("Recharge rejected while inventory is open"), Droid->RechargeSquadmate(Teammate, Error));
	Droid->ShowInventory = false;
	TestTrue(TEXT("Rejected recharge attempts retain charge"), Droid->Items->Energy == 50 && Teammate->Items->Energy == 0);
	const FTransform CameraBefore = Droid->Camera->GetRelativeTransform();
	Droid->Camera->SetWorldLocationAndRotation(FVector(0, 0, 180), (Teammate->GetActorLocation() - FVector(0, 0, 180)).Rotation());
	Droid->RechargeSquadmateInput();
	Droid->Camera->SetRelativeTransform(CameraBefore);
	TestTrue(TEXT("Aimed recharge input conserves bounded charge"), Droid->Items->Energy == 25 && Teammate->Items->Energy == 25 &&
		Droid->Items->PowerEquipment[0].Instance.StoredEnergy == 25 && Teammate->Items->PowerEquipment[0].Instance.StoredEnergy == 25);
	Droid->Items->Energy = 96.45f; Teammate->Items->Energy = 40.2f;
	Droid->Items->SyncPower(); Teammate->Items->SyncPower();
	const double FractionalTotal = double(Droid->Items->Energy) + double(Teammate->Items->Energy);
	Droid->Camera->SetWorldLocationAndRotation(FVector(0, 0, 180), (Teammate->GetActorLocation() - FVector(0, 0, 180)).Rotation());
	Droid->RechargeSquadmateInput(); Droid->Camera->SetRelativeTransform(CameraBefore);
	TestEqual(TEXT("Aimed fractional charge conserves exact energy"), double(Droid->Items->Energy) + double(Teammate->Items->Energy), FractionalTotal);
	TestTrue(TEXT("Aimed fractional charge reports the smaller transfer"), PC->Status.Contains(TEXT("12.50")));
	TestFalse(TEXT("Cannot recharge self"), Droid->RechargeSquadmate(Droid, Error));
	Teammate->Items->Equipment[int32(E_EquipmentSlot::ES_Weapon)] = F_InventoryItem(); Teammate->Health = 0;
	PC->RefreshCampaignSquadStatus();
	Status = PC->CampaignSquadStatusSlots[1]->GetText().ToString();
	TestTrue(TEXT("Disabled and unequipped state replaces stale status"), Status.Contains(TEXT("DISABLED")) && Status.Contains(TEXT("Weapon: Fist")) && !Status.Contains(TEXT("Rule 2")));
	if (!TestEqual(TEXT("Four status selection buttons"), PC->CampaignSquadStatusButtons.Num(), 4)) { return false; }
	TestTrue(TEXT("Strip does not intercept gameplay input"), PC->CampaignSquadStatusBackground->GetVisibility() == ESlateVisibility::HitTestInvisible);
	PC->CampaignSquadStatusButtons[1]->OnClicked.Broadcast();
	TestTrue(TEXT("Selection ignored without inventory cursor"), PC->GetPawn() == Droid);
	Droid->ShowInventory = true; PC->RefreshCampaignSquadStatus();
	TestTrue(TEXT("Inventory mode enables panel hit testing"), PC->CampaignSquadStatusBackground->GetVisibility() == ESlateVisibility::SelfHitTestInvisible);
	PC->CampaignSquadStatusButtons[1]->OnClicked.Broadcast();
	TestTrue(TEXT("Disabled droid selection retains current control"), PC->GetPawn() == Droid && PC->Status.Contains(TEXT("selection failed")));
	Teammate->Health = 75; Teammate->DroidId = FGuid(5, 6, 7, 8); Teammate->Bag->InitInventory(64);
	PC->CampaignSquadStatusButtons[1]->OnClicked.Broadcast();
	TestTrue(TEXT("Panel selection controls target and binds its bag"), PC->GetPawn() == Teammate && PC->Inventory == Teammate->Bag);
	TestFalse(TEXT("Possession closes inventory to invalidate stale interactions"), Teammate->ShowInventory);
	if (!TestTrue(TEXT("Return to original droid"), Mode->SwitchDroid(PC, 0))) { return false; }
	Mode->Squad.Remove(Teammate); TeammateAI->Destroy(); Teammate->Destroy();
	Weapon.Instance.Ammo = 2; Weapon.Instance.Reserve = 7;
	Chest->ContainerInventoryComponent->Inventory[0] = Weapon;
	Droid->Bag->Inventory[0] = Other;
	if (!TestTrue(TEXT("Real actor use opens chest"), Chest->OnActorUsed_Implementation(PC))) { AddError(PC->Status); return false; }
	TestEqual(TEXT("Open grid contains sixteen generated slots"), Panel->GridPanel->GetChildrenCount(), 16);
	TestEqual(TEXT("Slot array contains sixteen entries"), Panel->ContainerSlots.Num(), 16);
	TestTrue(TEXT("Chest and inventory are visible"), Panel->ContainerVisibility == ESlateVisibility::Visible && Droid->ShowInventory);
	if (Panel->ContainerSlots.Num() != 16 || PC->CampaignInventoryUI->InventorySlots.Num() < 90) { return false; }
	for (int32 Index = 0; Index < 16; ++Index) { TestEqual(TEXT("Chest slot index"), Panel->ContainerSlots[Index]->Index, Index); }
	TestEqual(TEXT("Chest slot displays exact instance"), Panel->ContainerSlots[0]->ItemInformation.InstanceId, Weapon.Instance.Identity);

	auto MakeChestDrag = [&](int32 Index)
	{
		UContainerSlotWidget* Slot = Panel->ContainerSlots[Index];
		UDragItemOp* Op = NewObject<UDragItemOp>(PC); Op->Payload = Slot; Op->Index = Index;
		Op->bIsDraggedFromContainer = true; Op->DraggedItemInformation = Slot->ItemInformation; PC->BindChestDrag(Op); return Op;
	};
	auto MakeBagDrag = [&](int32 Display)
	{
		UInventorySlotWidget* Slot = PC->CampaignInventoryUI->InventorySlots[Display];
		UDragItemOp* Op = NewObject<UDragItemOp>(PC); Op->Payload = Slot; Op->Index = Display;
		Op->bIsDraggedFromInventory = true; Op->DraggedItemInformation = Slot->ItemInformation; PC->BindChestDrag(Op); return Op;
	};
	auto Drop = [&](UUserWidget* Target, UDragItemOp* Op)
	{
		UUserWidget* Source = CastChecked<UUserWidget>(Op->Payload);
		TSharedRef<SObjectWidget> SourceSlate = StaticCastSharedRef<SObjectWidget>(Source->TakeWidget());
		TSharedRef<FUMGDragDropOp> NativeOp = FUMGDragDropOp::New(Op, 0, FVector2D::ZeroVector, FVector2D::ZeroVector, 1, SourceSlate);
		FDragDropEvent Event(FPointerEvent(), NativeOp);
		return Target->TakeWidget()->OnDrop(Target->GetCachedGeometry(), Event).IsEventHandled();
	};
	constexpr int32 BagOffset = int32(E_EquipmentSlot::ES_TotalCount);
	AGeneratedCampaignPlayer* SecondDroid = World->SpawnActor<AGeneratedCampaignPlayer>(FVector(500, 0, 100), FRotator::ZeroRotator, Spawn);
	if (!TestNotNull(TEXT("Chest switch droid"), SecondDroid)) { return false; }
	SecondDroid->DroidId = FGuid(9, 10, 11, 12); SecondDroid->Bag->InitInventory(64); Mode->Squad.Add(SecondDroid);
	UDragItemOp* BeforeSwitch = MakeChestDrag(0);
	TestTrue(TEXT("Chest drag valid before panel switch"), PC->ValidateDrag(BeforeSwitch));
	PC->CampaignSquadStatusButtons[1]->OnClicked.Broadcast();
	TestTrue(TEXT("Panel switch closes chest and selects target"), PC->GetPawn() == SecondDroid && Panel->ContainerVisibility == ESlateVisibility::Hidden);
	TestFalse(TEXT("Panel switch invalidates chest drag"), PC->ValidateDrag(BeforeSwitch));
	TestEqual(TEXT("Panel switch preserves chest item"), Chest->ContainerInventoryComponent->Inventory[0].Instance.Identity, Weapon.Instance.Identity);
	if (!TestTrue(TEXT("Return to chest droid"), Mode->SwitchDroid(PC, 0))) { return false; }
	Mode->Squad.Remove(SecondDroid); SecondDroid->Destroy();
	if (!TestTrue(TEXT("Reopen chest after panel switch"), Chest->OnActorUsed_Implementation(PC))) { return false; }
	TestFalse(TEXT("Drag stays stale after reopening chest"), PC->ValidateDrag(BeforeSwitch));
	UDragItemOp* First = MakeChestDrag(0);
	TestTrue(TEXT("Current drag is valid"), PC->ValidateDrag(First));
	TestTrue(TEXT("Drop chest onto occupied bag uses real slot callback"), Drop(PC->CampaignInventoryUI->InventorySlots[BagOffset], First));
	TestEqual(TEXT("Chest-to-bag swaps exact rolled item"), Droid->Bag->Inventory[0].Instance.Identity, Weapon.Instance.Identity);
	TestEqual(TEXT("Swap deposits displaced item"), Chest->ContainerInventoryComponent->Inventory[0].Instance.Identity, Other.Instance.Identity);
	TestEqual(TEXT("Moved ammunition retained"), Droid->Bag->Inventory[0].Instance.Ammo, 2);
	TestEqual(TEXT("Moved reserve retained"), Droid->Bag->Inventory[0].Instance.Reserve, 7);
	TestFalse(TEXT("Previously used drag is stale"), PC->ValidateDrag(First));
	TestTrue(TEXT("Bag to chest slot drop"), Drop(Panel->ContainerSlots[1], MakeBagDrag(BagOffset)));
	TestEqual(TEXT("Deposit retains exact identity"), Chest->ContainerInventoryComponent->Inventory[1].Instance.Identity, Weapon.Instance.Identity);
	TestTrue(TEXT("Deposited bag slot empty"), Droid->Bag->Inventory[0].ID.IsNone());
	TestTrue(TEXT("Chest internal move"), Drop(Panel->ContainerSlots[2], MakeChestDrag(1)));
	TestEqual(TEXT("Chest internal move retains exact reserve"), Chest->ContainerInventoryComponent->Inventory[2].Instance.Reserve, 7);
	TestTrue(TEXT("Move source cleared"), Chest->ContainerInventoryComponent->Inventory[1].ID.IsNone());

	F_InventoryItem Supply; Supply.ID = TEXT("GeneratedSupplies.Test"); Supply.Icon = Weapon.Icon; Supply.Amount = 6; Supply.bStackable = true; Supply.MaxStackSize = 10;
	Droid->Bag->Inventory[1] = Supply; PC->RefreshCampaignInventoryUI();
	PC->UISplitItemFromInventory_Implementation(BagOffset + 1, 3, 2);
	TestEqual(TEXT("Bag split leaves source"), Droid->Bag->Inventory[1].Amount, 4);
	TestEqual(TEXT("Bag split creates chest stack"), Chest->ContainerInventoryComponent->Inventory[3].Amount, 2);
	PC->UISplitItemFromContainer_Implementation(3, BagOffset + 2, 1);
	TestEqual(TEXT("Chest split leaves source"), Chest->ContainerInventoryComponent->Inventory[3].Amount, 1);
	TestEqual(TEXT("Chest split creates bag stack"), Droid->Bag->Inventory[2].Amount, 1);
	PC->UISplitContainerItem_Implementation(3, 4, 1);
	TestTrue(TEXT("Cannot split entire source"), Chest->ContainerInventoryComponent->Inventory[4].ID.IsNone());
	TestEqual(TEXT("Failed split retains source"), Chest->ContainerInventoryComponent->Inventory[3].Amount, 1);
	PC->UIDepositContainerItem_Implementation(BagOffset + 2, 3);
	TestEqual(TEXT("Compatible supplies merge"), Chest->ContainerInventoryComponent->Inventory[3].Amount, 2);
	TestTrue(TEXT("Merged bag source is empty"), Droid->Bag->Inventory[2].ID.IsNone());

	F_InventoryItem Charge;
	if (!UItemisationLibrary::RollItem(UItemCatalog::CreateDemolitionDefault(Mode), TEXT("Utility.DemolitionCharge"), 600, 1, E_Quality::Q_Common, Charge, Error)) { AddError(Error); return false; }
	Chest->ContainerInventoryComponent->Inventory[6] = Charge; PC->RefreshCampaignInventoryUI();
	UDragItemOp* ChargeDrag = MakeChestDrag(6);
	TestTrue(TEXT("Charge moves through chest drag callback"), Drop(PC->CampaignInventoryUI->InventorySlots[BagOffset + 2], ChargeDrag));
	TestTrue(TEXT("Charge pickup preserves exact identity"), Droid->Bag->Inventory[2].Instance.Identity == Charge.Instance.Identity && Chest->ContainerInventoryComponent->Inventory[6].ID.IsNone());
	TestFalse(TEXT("Used charge drag is invalidated"), PC->ValidateDrag(ChargeDrag));
	PC->UIUseInventoryItem_Implementation(BagOffset + 2);
	TestTrue(TEXT("Graphical use reports charge has no action"), PC->Status.Contains(TEXT("no direct use action")) && Droid->Bag->Inventory[2].Instance.Identity == Charge.Instance.Identity);
	Droid->SelectedItem = 2; Droid->ConsumeSelected();
	TestTrue(TEXT("Keyboard use preserves charge"), PC->Status.Contains(TEXT("Select supplies")) && Droid->Bag->Inventory[2].Instance.Identity == Charge.Instance.Identity);
	PC->UIMoveHotbarItem_Implementation(BagOffset + 2, 0, true, false); PC->UseHotbarSlot(0);
	TestTrue(TEXT("Hotbar use reports charge has no action"), PC->Status.Contains(TEXT("no direct use action")) && Droid->Bag->Inventory[2].Instance.Identity == Charge.Instance.Identity);
	TestTrue(TEXT("Charge returns through bag drag callback"), Drop(Panel->ContainerSlots[6], MakeBagDrag(BagOffset + 2)));
	TestTrue(TEXT("Charge deposit preserves exact identity"), Chest->ContainerInventoryComponent->Inventory[6].Instance.Identity == Charge.Instance.Identity && Droid->Bag->Inventory[2].ID.IsNone());

	UDragItemOp* Changed = MakeChestDrag(2);
	Chest->ContainerInventoryComponent->Inventory[2].Instance.Ammo = 1;
	TestFalse(TEXT("Changed item state invalidates captured drag"), PC->ValidateDrag(Changed));
	TestFalse(TEXT("Stale drop does not dispatch"), Drop(PC->CampaignInventoryUI->InventorySlots[BagOffset], Changed));
	TestEqual(TEXT("Rejected stale drop retains source"), Chest->ContainerInventoryComponent->Inventory[2].Instance.Ammo, 1);
	PC->RefreshCampaignInventoryUI(); UDragItemOp* OldSession = MakeChestDrag(2);
	Panel->CloseButton->OnClicked.Broadcast();
	TestTrue(TEXT("Reconstructed close button hides chest"), Panel->ContainerVisibility == ESlateVisibility::Hidden);
	TestFalse(TEXT("Closed chest rejects drag"), PC->ValidateDrag(OldSession));
	if (!TestTrue(TEXT("Reopen chest"), Chest->OnActorUsed_Implementation(PC))) { return false; }
	TestFalse(TEXT("Prior-session drag rejected after reopen"), PC->ValidateDrag(OldSession));
	TestFalse(TEXT("Prior-session drop cannot mutate bag"), Drop(PC->CampaignInventoryUI->InventorySlots[BagOffset], OldSession));

	Chest->ContainerInventoryComponent->Inventory[5] = Pack; PC->RefreshCampaignInventoryUI();
	PC->UIEquipFromContainer_Implementation(5, int32(E_EquipmentSlot::ES_Weapon));
	TestEqual(TEXT("Incompatible equip preserves chest item"), Chest->ContainerInventoryComponent->Inventory[5].Instance.Identity, Pack.Instance.Identity);
	TestTrue(TEXT("Incompatible equip leaves weapon slot empty"), Droid->Items->Equipment[int32(E_EquipmentSlot::ES_Weapon)].ID.IsNone());
	PC->UIEquipFromContainer_Implementation(5, int32(E_EquipmentSlot::ES_Misc));
	TestEqual(TEXT("Equip backpack from chest"), Droid->Items->Equipment[int32(E_EquipmentSlot::ES_Misc)].Instance.Identity, Pack.Instance.Identity);
	TestEqual(TEXT("Backpack expands bag"), Droid->Bag->Inventory.Num(), 80);
	Droid->Bag->Inventory[79] = Weapon;
	PC->UIUnEquipToContainer_Implementation(int32(E_EquipmentSlot::ES_Misc), 5);
	TestEqual(TEXT("Occupied tail blocks removal"), Droid->Items->Equipment[int32(E_EquipmentSlot::ES_Misc)].Instance.Identity, Pack.Instance.Identity);
	TestEqual(TEXT("Failed removal retains tail state"), Droid->Bag->Inventory[79].Instance.Ammo, 2);
	TestTrue(TEXT("Failed removal leaves chest destination empty"), Chest->ContainerInventoryComponent->Inventory[5].ID.IsNone());
	Droid->Bag->Inventory[79] = F_InventoryItem();
	PC->UIUnEquipToContainer_Implementation(int32(E_EquipmentSlot::ES_Misc), 5);
	TestEqual(TEXT("Backpack removed to chest"), Chest->ContainerInventoryComponent->Inventory[5].Instance.Identity, Pack.Instance.Identity);
	TestEqual(TEXT("Backpack removal restores bag capacity"), Droid->Bag->Inventory.Num(), 64);
	for (F_InventoryItem& Item : Droid->Bag->Inventory) { Item = Supply; }
	const FGuid ChestIdentity = Chest->ContainerInventoryComponent->Inventory[2].Instance.Identity;
	PC->UIUseContainerItem_Implementation(2);
	TestEqual(TEXT("Full bag right-click retains chest item"), Chest->ContainerInventoryComponent->Inventory[2].Instance.Identity, ChestIdentity);
	TestTrue(TEXT("Full bag reports failure"), PC->Status.Contains(TEXT("full")));
	Droid->Health = 0;
	TestFalse(TEXT("Disabled droid loses access"), PC->HasValidChestContext());
	Chest->Tick(0);
	TestTrue(TEXT("Disabled droid closes panel"), Panel->ContainerVisibility == ESlateVisibility::Hidden);
	Droid->Health = 100;
	if (!TestTrue(TEXT("Living droid can reopen"), Chest->OnActorUsed_Implementation(PC))) { return false; }
	Mode->Builder->CurrentLevel = nullptr;
	TestFalse(TEXT("Non-current level loses access"), PC->HasValidChestContext());
	Chest->Tick(0);
	TestTrue(TEXT("Level change closes panel"), Panel->ContainerVisibility == ESlateVisibility::Hidden);
	Mode->Builder->CurrentLevel = Level;
	if (!TestTrue(TEXT("Current level permits reopen"), Chest->OnActorUsed_Implementation(PC))) { return false; }

	ABaseUsableActor* Obstacle = World->SpawnActor<ABaseUsableActor>(FVector(75, 0, 100), FRotator::ZeroRotator, Spawn);
	if (!TestNotNull(TEXT("Line-of-sight obstacle"), Obstacle)) { return false; }
	Obstacle->StaticMesh->SetStaticMesh(Chest->StaticMesh->GetStaticMesh());
	Obstacle->StaticMesh->SetRelativeScale3D(FVector(.2, 2, 2));
	Obstacle->StaticMesh->SetCollisionProfileName(TEXT("BlockAll"));
	TestFalse(TEXT("Obstructed chest loses access"), PC->HasValidChestContext());
	Chest->Tick(0);
	TestTrue(TEXT("Obstructed chest closes panel"), Panel->ContainerVisibility == ESlateVisibility::Hidden);
	Obstacle->Destroy();
	if (!TestTrue(TEXT("Cleared line of sight permits reopen"), Chest->OnActorUsed_Implementation(PC))) { return false; }

	Droid->SetActorLocation(FVector(1000, 0, 100), false, nullptr, ETeleportType::TeleportPhysics);
	TestFalse(TEXT("Out-of-range context rejected"), PC->HasValidChestContext());
	Chest->Tick(0);
	TestTrue(TEXT("Out-of-range closes panel"), Panel->ContainerVisibility == ESlateVisibility::Hidden);
	TestFalse(TEXT("Out-of-range transfer rejected"), PC->HandleChestTransfer(2, BagOffset, 0, true, false));
	TestEqual(TEXT("Out-of-range retains chest item"), Chest->ContainerInventoryComponent->Inventory[2].Instance.Identity, ChestIdentity);
	return !HasAnyErrors();
}
#endif
