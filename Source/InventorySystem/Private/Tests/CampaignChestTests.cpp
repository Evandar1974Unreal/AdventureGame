#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "GeneratedCampaign.h"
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
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/WorldSettings.h"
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
