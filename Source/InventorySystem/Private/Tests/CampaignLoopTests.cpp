#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "GeneratedCampaign.h"
#include "CampaignItemPresentation.h"
#include "CampaignSaveBrowser.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/ComboBoxString.h"
#include "Components/TextBlock.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Animation/AnimSequenceBase.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "GeneratedShop.h"
#include "GeneratedChest.h"
#include "GeneratedChargingPoint.h"
#include "GeneratedLevel.h"
#include "LevelBuilder.h"
#include "LevelNavigation.h"
#include "LevelMechanism.h"
#include "BaseInventoryComponent.h"
#include "AI/NavigationSystemConfig.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Engine/DamageEvents.h"
#include "GameFramework/WorldSettings.h"
#include "HAL/PlatformProcess.h"
#include "Kismet/GameplayStatics.h"
#include "NavigationSystem.h"
#if WITH_EDITOR
#include "Engine/Blueprint.h"
#include "Engine/BlueprintGeneratedClass.h"
#include "Kismet2/KismetEditorUtilities.h"
#endif

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFreshCampaignStartupTest, "Adventure.Campaign.FreshStartupConflict", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFreshCampaignStartupTest::RunTest(const FString& Parameters)
{
	UWorld::InitializationValues Settings; Settings.CreateNavigation(false);
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr, true, ERHIFeatureLevel::Num, &Settings);
	GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
	UGameInstance* Instance = NewObject<UGameInstance>(GEngine); World->SetGameInstance(Instance);
	World->GetWorldSettings()->DefaultGameMode = AGeneratedCampaignGameMode::StaticClass();
	const FString Slot = TEXT("FreshStartup_") + FGuid::NewGuid().ToString(EGuidFormats::Digits);
	FURL URL; URL.AddOption(*FString::Printf(TEXT("CampaignSlot=%s"), *Slot)); URL.AddOption(TEXT("FreshCampaign"));
	ON_SCOPE_EXIT
	{
		UGameplayStatics::DeleteGameInSlot(Slot + TEXT(".B"), 0);
		World->EndPlay(EEndPlayReason::Quit); World->DestroyWorld(false); GEngine->DestroyWorldContext(World);
	};
	if (!TestTrue(TEXT("Install campaign mode"), World->SetGameMode(URL))) { return false; }
	World->InitializeActorsForPlay(URL);
	AGeneratedCampaignGameMode* Mode = World->GetAuthGameMode<AGeneratedCampaignGameMode>();
	if (!TestNotNull(TEXT("Campaign mode exists"), Mode)) { return false; }
	UGeneratedCampaignSave* Existing = NewObject<UGeneratedCampaignSave>();
	Existing->Sequence = 42;
	if (!TestTrue(TEXT("Create checkpoint after initialization"), UGameplayStatics::SaveGameToSlot(Existing, Slot + TEXT(".B"), 0))) { return false; }
	AddExpectedError(TEXT("FreshCampaign refuses an existing checkpoint"), EAutomationExpectedErrorFlags::Contains, 1);
	World->BeginPlay();
	TestNull(TEXT("Fresh startup does not create a level builder after conflict"), Mode->Builder.Get());
	TestTrue(TEXT("Fresh startup reports conflict"), Mode->LastError.Contains(TEXT("FreshCampaign refuses an existing checkpoint")));
	UGeneratedCampaignSave* Saved = Cast<UGeneratedCampaignSave>(UGameplayStatics::LoadGameFromSlot(Slot + TEXT(".B"), 0));
	TestTrue(TEXT("Conflicting checkpoint is preserved"), Saved && Saved->Sequence == 42);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPendingEvacuationStartupTest, "Adventure.Campaign.PendingEvacuationStartup", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPendingEvacuationStartupTest::RunTest(const FString& Parameters)
{
	UWorld::InitializationValues Settings; Settings.CreateNavigation(false);
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr, true, ERHIFeatureLevel::Num, &Settings);
	GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
	UGameInstance* Instance = NewObject<UGameInstance>(GEngine); World->SetGameInstance(Instance);
	World->GetWorldSettings()->DefaultGameMode = AGeneratedCampaignGameMode::StaticClass();
	const FString Slot = TEXT("PendingEvacuation_") + FGuid::NewGuid().ToString(EGuidFormats::Digits);
	ON_SCOPE_EXIT
	{
		UGameplayStatics::DeleteGameInSlot(Slot + TEXT(".EvacuationPending"), 0);
		World->EndPlay(EEndPlayReason::Quit); World->DestroyWorld(false); GEngine->DestroyWorldContext(World);
	};
	if (!TestTrue(TEXT("Create isolated marker"), UGameplayStatics::SaveGameToSlot(NewObject<UGeneratedCampaignSave>(), Slot + TEXT(".EvacuationPending"), 0))) { return false; }
	FURL URL; URL.AddOption(*FString::Printf(TEXT("CampaignSlot=%s"), *Slot));
	if (!TestTrue(TEXT("Install campaign mode"), World->SetGameMode(URL))) { return false; }
	World->InitializeActorsForPlay(URL);
	AGeneratedCampaignGameMode* Mode = World->GetAuthGameMode<AGeneratedCampaignGameMode>();
	if (!TestNotNull(TEXT("Campaign mode exists"), Mode)) { return false; }
	AddExpectedError(TEXT("unresolved write"), EAutomationExpectedErrorFlags::Contains, 1);
	World->BeginPlay();
	TestNull(TEXT("Marker-only startup does not construct a fresh level"), Mode->Builder.Get());
	TestTrue(TEXT("Marker-only startup reports recovery"), Mode->LastError.Contains(TEXT("unresolved write")));
	TestTrue(TEXT("Startup preserves marker"), UGameplayStatics::DoesSaveGameExist(Slot + TEXT(".EvacuationPending"), 0));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInvalidCampaignStartupTest, "Adventure.Campaign.InvalidStartupOptions", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FInvalidCampaignStartupTest::RunTest(const FString& Parameters)
{
	UWorld::InitializationValues Settings; Settings.CreateNavigation(false);
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr, true, ERHIFeatureLevel::Num, &Settings);
	GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
	UGameInstance* Instance = NewObject<UGameInstance>(GEngine); World->SetGameInstance(Instance);
	World->GetWorldSettings()->DefaultGameMode = AGeneratedCampaignGameMode::StaticClass();
	const FString Slot = TEXT("InvalidStartup_") + FGuid::NewGuid().ToString(EGuidFormats::Digits);
	if (UGameplayStatics::DoesSaveGameExist(Slot + TEXT(".A"), 0) || UGameplayStatics::DoesSaveGameExist(Slot + TEXT(".B"), 0))
	{ AddError(TEXT("Generated startup test slots already exist.")); World->DestroyWorld(false); GEngine->DestroyWorldContext(World); return false; }
	ON_SCOPE_EXIT
	{
		UGameplayStatics::DeleteGameInSlot(Slot + TEXT(".A"), 0); UGameplayStatics::DeleteGameInSlot(Slot + TEXT(".B"), 0);
		World->EndPlay(EEndPlayReason::Quit); World->DestroyWorld(false); GEngine->DestroyWorldContext(World);
	};
	FURL URL; URL.AddOption(*FString::Printf(TEXT("CampaignSlot=%s"), *Slot)); URL.AddOption(TEXT("GeneratorRoomPrototype"));
	if (!TestTrue(TEXT("Install campaign mode with invalid options"), World->SetGameMode(URL))) { return false; }
	World->InitializeActorsForPlay(URL);
	AGeneratedCampaignGameMode* Mode = World->GetAuthGameMode<AGeneratedCampaignGameMode>();
	if (!TestNotNull(TEXT("Campaign mode exists"), Mode)) { return false; }
	Mode->SaveSlot = Slot;
	AddExpectedError(TEXT("GeneratorRoomPrototype requires FreshCampaign"), EAutomationExpectedErrorFlags::Contains, 1);
	World->BeginPlay(); Mode->Tick(1.f);
	TestNull(TEXT("Invalid startup does not construct a level"), Mode->Builder.Get());
	TestTrue(TEXT("Invalid startup reports its original error"), Mode->LastError.Contains(TEXT("GeneratorRoomPrototype requires FreshCampaign")));
	TestFalse(TEXT("Invalid startup does not create a checkpoint"), UGameplayStatics::DoesSaveGameExist(Slot + TEXT(".A"), 0) || UGameplayStatics::DoesSaveGameExist(Slot + TEXT(".B"), 0));
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCampaignLoopTest, "Adventure.Campaign.LoopPersistence", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCampaignLoopTest::RunTest(const FString& Parameters)
{
	UWorld::InitializationValues Settings; Settings.CreateNavigation(false);
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr, true, ERHIFeatureLevel::Num, &Settings);
	GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
	UGameInstance* Instance = NewObject<UGameInstance>(GEngine); World->SetGameInstance(Instance);
	World->GetWorldSettings()->DefaultGameMode = AGeneratedCampaignGameMode::StaticClass();
	UNavigationSystemConfig* Config = NewObject<UNavigationSystemConfig>(World->GetWorldSettings());
	Config->NavigationSystemClass = FSoftClassPath(ULevelNavigationSystem::StaticClass()); Config->DefaultAgentName = TEXT("GeneratedDroid");
	FNavigationSystem::AddNavigationSystemToWorld(*World, FNavigationSystemRunMode::GameMode, Config);
	const FString Slot = TEXT("CampaignLoop_") + FGuid::NewGuid().ToString(EGuidFormats::Digits);
	FURL URL; URL.AddOption(*FString::Printf(TEXT("CampaignSlot=%s"), *Slot)); URL.AddOption(TEXT("FreshCampaign")); URL.AddOption(TEXT("GeneratorRoomPrototype"));
	ON_SCOPE_EXIT
	{
		UGameplayStatics::DeleteGameInSlot(Slot + TEXT(".A"), 0); UGameplayStatics::DeleteGameInSlot(Slot + TEXT(".B"), 0);
		UGameplayStatics::DeleteGameInSlot(Slot + TEXT(".EvacuationPending"), 0);
		UGameplayStatics::DeleteGameInSlot(Slot + TEXT(".Manual01.A"), 0); UGameplayStatics::DeleteGameInSlot(Slot + TEXT(".Manual01.B"), 0);
		UGameplayStatics::DeleteGameInSlot(Slot + TEXT(".Manual02.A"), 0); UGameplayStatics::DeleteGameInSlot(Slot + TEXT(".Manual03.A"), 0);
		UGameplayStatics::DeleteGameInSlot(Slot + TEXT(".Manual04.A"), 0); UGameplayStatics::DeleteGameInSlot(Slot + TEXT(".Manual04.B"), 0);
		UGameplayStatics::DeleteGameInSlot(Slot + TEXT(".Manual10.A"), 0);
		UGameplayStatics::DeleteGameInSlot(Slot + TEXT(".Settings.A"), 0); UGameplayStatics::DeleteGameInSlot(Slot + TEXT(".Settings.B"), 0);
		for (int32 Index = 1; Index <= 3; ++Index)
		{
			const FString Base = Slot + FString::Printf(TEXT(".Auto%02d"), Index);
			UGameplayStatics::DeleteGameInSlot(Base + TEXT(".A"), 0); UGameplayStatics::DeleteGameInSlot(Base + TEXT(".B"), 0);
		}
		World->EndPlay(EEndPlayReason::Quit); World->DestroyWorld(false); GEngine->DestroyWorldContext(World);
	};
	if (!TestTrue(TEXT("Install authoritative campaign mode"), World->SetGameMode(URL))) { return false; }
	World->InitializeActorsForPlay(URL);
	AGeneratedCampaignGameMode* Mode = World->GetAuthGameMode<AGeneratedCampaignGameMode>();
	Mode->AutosaveSettings = FCampaignAutosaveSettingsStore(Slot + TEXT(".Settings"));
	FCampaignAutosaveSettingsStore SetupSettings(Slot + TEXT(".Settings"));
	int32 SavedInterval = 0;
	FString SettingsError;
	if (!TestTrue(TEXT("Load isolated settings fixture"), SetupSettings.Load(SavedInterval, SettingsError)) ||
		!TestTrue(TEXT("Write startup settings fixture"), SetupSettings.Save(15, SettingsError))) { AddError(SettingsError); return false; }
#if WITH_EDITOR
	auto BlueprintClass = [this](UClass* Parent) -> UClass*
	{
		const FName Name = MakeUniqueObjectName(GetTransientPackage(), UBlueprint::StaticClass(), TEXT("CampaignActorTest"));
		UBlueprint* Blueprint = FKismetEditorUtilities::CreateBlueprint(Parent, GetTransientPackage(), Name, BPTYPE_Normal, UBlueprint::StaticClass(), UBlueprintGeneratedClass::StaticClass());
		if (!TestNotNull(TEXT("Create transient campaign Blueprint"), Blueprint)) { return nullptr; }
		FKismetEditorUtilities::CompileBlueprint(Blueprint);
		return Blueprint->GeneratedClass;
	};
	Mode->DefaultPawnClass = BlueprintClass(AGeneratedCampaignPlayer::StaticClass());
	Mode->EnemyClass = LoadClass<AGeneratedLevelEnemy>(nullptr, TEXT("/Game/Generated/Blueprints/BP_CampaignEnemy.BP_CampaignEnemy_C"));
	Mode->LootClass = BlueprintClass(AGeneratedLevelLoot::StaticClass());
	Mode->ControlClass = BlueprintClass(AGeneratedLevelControl::StaticClass());
	Mode->ChargingPointClass = BlueprintClass(AGeneratedChargingPoint::StaticClass());
	Mode->ShopClass = BlueprintClass(AGeneratedShopTerminal::StaticClass());
	Mode->ChestClass = BlueprintClass(AGeneratedChest::StaticClass());
	if (!Mode->DefaultPawnClass || !Mode->EnemyClass || !Mode->LootClass || !Mode->ControlClass || !Mode->ChargingPointClass || !Mode->ShopClass || !Mode->ChestClass) { return false; }
#endif
	USkeletalMesh* EnemyMesh = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Basic_Robot/BR_A02_Medium/Mesh/BR_A02_Medium_SK.BR_A02_Medium_SK"));
	UClass* EnemyAnimation = LoadClass<UAnimInstance>(nullptr, TEXT("/Game/Basic_Robot/UE4_Mannequin/Animations/ThirdPerson_AnimBP.ThirdPerson_AnimBP_C"));
	UStaticMesh* PistolPickup = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/PrototypeWeap/Prototype_Pistol_Pickup.Prototype_Pistol_Pickup"));
	USkeletalMesh* PistolMesh = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/PrototypeWeap/Prototype_Pistol.Prototype_Pistol"));
	UAnimSequenceBase* FireAnimation = LoadObject<UAnimSequenceBase>(nullptr, TEXT("/Game/PrototypeWeap/Anims/Fire_Pistol_W.Fire_Pistol_W"));
	UAnimSequenceBase* ReloadAnimation = LoadObject<UAnimSequenceBase>(nullptr, TEXT("/Game/PrototypeWeap/Anims/Reload_Pistol_W.Reload_Pistol_W"));
	UAnimSequenceBase* WrongSkeleton = LoadObject<UAnimSequenceBase>(nullptr, TEXT("/Game/Characters/Droid/Animations/Pistol/Aim/anim_pistol_aim_fire.anim_pistol_aim_fire"));
	if (!TestNotNull(TEXT("Enemy mesh"), EnemyMesh) || !TestNotNull(TEXT("Enemy animation"), EnemyAnimation) || !TestNotNull(TEXT("Pistol pickup art"), PistolPickup) || !TestNotNull(TEXT("Pistol equipped art"), PistolMesh) || !TestNotNull(TEXT("Pistol fire animation"), FireAnimation) || !TestNotNull(TEXT("Pistol reload animation"), ReloadAnimation) || !TestNotNull(TEXT("Incompatible animation fixture"), WrongSkeleton)) { return false; }
	Mode->ItemPresentation = NewObject<UCampaignItemPresentation>(Mode);
	FCampaignItemVisual Visual; Visual.DefinitionId = TEXT("Weapon.Pistol"); Visual.PickupMesh = PistolPickup; Visual.WeaponMesh = PistolMesh; Visual.WeaponAttackAnimation = FireAnimation; Visual.WeaponReloadAnimation = ReloadAnimation;
	Mode->ItemPresentation->Items.Add(Visual);
	FString VisualError;
	UItemCatalog* VisualCatalog = UItemCatalog::CreateDefault(Mode);
	UCampaignItemPresentation* SavedPresentation = LoadObject<UCampaignItemPresentation>(nullptr, TEXT("/Game/Generated/Blueprints/DA_CampaignItemPresentation.DA_CampaignItemPresentation"));
	if (!TestNotNull(TEXT("Saved presentation asset"), SavedPresentation)) { return false; }
	const FCampaignItemVisual* SavedPistol = SavedPresentation->Find(TEXT("Weapon.Pistol"));
	TestTrue(TEXT("Saved pistol action animations"), SavedPistol && SavedPistol->WeaponAttackAnimation == FireAnimation && SavedPistol->WeaponReloadAnimation == ReloadAnimation);
	TestTrue(TEXT("Saved presentation is valid"), SavedPresentation->Validate(*VisualCatalog, VisualError));
	TestTrue(TEXT("Valid item presentation"), Mode->ItemPresentation->Validate(*VisualCatalog, VisualError));
	Mode->ItemPresentation->Items.Add(Visual);
	TestFalse(TEXT("Duplicate item presentation rejected"), Mode->ItemPresentation->Validate(*VisualCatalog, VisualError));
	Mode->ItemPresentation->Items.Pop();
	Mode->ItemPresentation->Items[0].DefinitionId = TEXT("Unknown.Item");
	TestFalse(TEXT("Unknown item presentation rejected"), Mode->ItemPresentation->Validate(*VisualCatalog, VisualError));
	Mode->ItemPresentation->Items[0] = Visual;
	Mode->ItemPresentation->Items[0].WeaponAttackAnimation = WrongSkeleton;
	TestFalse(TEXT("Incompatible weapon animation rejected"), Mode->ItemPresentation->Validate(*VisualCatalog, VisualError));
	Mode->ItemPresentation->Items[0] = Visual;
	AGeneratedCampaignController* PC = World->SpawnActor<AGeneratedCampaignController>(); PC->SetAsLocalPlayerController();
	World->BeginPlay();
	TestEqual(TEXT("Campaign startup restores saved autosave interval"), Mode->AutosaveMinutes, 15);
	if (!TestTrue(TEXT("Cycle to thirty"), Mode->ChangeAutosaveInterval(SettingsError)) ||
		!TestTrue(TEXT("Cycle to five"), Mode->ChangeAutosaveInterval(SettingsError)) ||
		!TestTrue(TEXT("Cycle to ten"), Mode->ChangeAutosaveInterval(SettingsError))) { AddError(SettingsError); return false; }
	TestEqual(TEXT("Autosave cycle wraps to ten"), Mode->AutosaveMinutes, 10);
	World->Tick(LEVELTICK_All, 1.f / 60);
	if (UNavigationSystemV1* Navigation = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World)) { Navigation->Build(); }
	AGeneratedLevel* InitialLevel = Mode->Builder->CurrentLevel;
	if (!TestNotNull(TEXT("Initial level"), InitialLevel) || !TestTrue(TEXT("Entrance room exists"), !InitialLevel->Layout.Rooms.IsEmpty())) { return false; }
	const FIntVector OriginalEntrance = InitialLevel->Layout.Rooms[0].Center;
	InitialLevel->Layout.Rooms[0].Center += FIntVector(1000000, 0, 0);
	AddExpectedError(TEXT("Navigation initialization timed out: no usable generated entrance floor"), EAutomationExpectedErrorFlags::Contains, 1);
	Mode->Tick(61.f);
	TestTrue(TEXT("Missing walkable entrance remains loading after timeout"), Mode->IsLoading());
	TestTrue(TEXT("Navigation timeout explicitly reported"), Mode->LastError.Contains(TEXT("no usable generated entrance floor")));
	Mode->Tick(1.f);
	TestTrue(TEXT("Timeout does not silently unlock campaign"), Mode->IsLoading());
	InitialLevel->Layout.Rooms[0].Center = OriginalEntrance;
	Mode->Tick(1.f / 60);
	if (!TestFalse(TEXT("Campaign ready"), Mode->IsLoading()) || !TestEqual(TEXT("Four droids"), Mode->Squad.Num(), 4)) { return false; }
	TestFalse(TEXT("Recovered navigation clears timeout"), Mode->LastError.Contains(TEXT("Navigation initialization timed out")));
	for (const AGeneratedCampaignPlayer* Member : Mode->Squad) { TestTrue(TEXT("Every squad member uses configured droid class"), Member && Member->GetClass() == Mode->DefaultPawnClass); }
	AGeneratedLevel* Level = Mode->Builder->CurrentLevel;
	TestEqual(TEXT("Fresh prototype starts generator version two"), Level->Layout.Recipe.GeneratorVersion, 2);
	TestEqual(TEXT("Prototype generator room present"), Level->Layout.Rooms[3].Role, ELevelRoomRole::Generator);
	TestEqual(TEXT("Prototype entrance room present"), Level->Layout.Rooms[0].Role, ELevelRoomRole::Entrance);
	AGeneratedShopTerminal* Shop = nullptr; AGeneratedLevelEnemy* Enemy = nullptr; AGeneratedChest* Chest = nullptr;
	for (AActor* Actor : Level->GameplayActors)
	{
		if (AGeneratedShopTerminal* Terminal = Cast<AGeneratedShopTerminal>(Actor)) { TestNull(TEXT("Only one shop"), Shop); Shop = Terminal; }
		if (!Enemy) { Enemy = Cast<AGeneratedLevelEnemy>(Actor); }
		if (!Chest) { Chest = Cast<AGeneratedChest>(Actor); }
	}
	if (!TestNotNull(TEXT("Shop present"), Shop) || !TestNotNull(TEXT("Enemy present"), Enemy) || !TestNotNull(TEXT("Chest present"), Chest)) { return false; }
	TestTrue(TEXT("Configured shop class"), Shop->GetClass() == Mode->ShopClass);
	TestTrue(TEXT("Configured enemy class"), Enemy->GetClass() == Mode->EnemyClass);
	TestTrue(TEXT("Configured chest class"), Chest->GetClass() == Mode->ChestClass);
	TestTrue(TEXT("Enemy skeletal mesh assigned"), Enemy->GetMesh()->GetSkeletalMeshAsset() == EnemyMesh);
	TestNotNull(TEXT("Enemy animation initialized"), Enemy->GetMesh()->GetAnimInstance());
	TestFalse(TEXT("Enemy prototype body hidden"), Enemy->PrototypeBody->IsVisible());
	FString ChargeError; F_InventoryItem Charge;
	if (!TestTrue(TEXT("Create snapshot charge"), UItemisationLibrary::RollItem(UItemCatalog::CreateDemolitionDefault(Mode), TEXT("Utility.DemolitionCharge"), 600, 1, E_Quality::Q_Common, Charge, ChargeError))) { AddError(ChargeError); return false; }
	const F_InventoryItem PreviousBagItem = Mode->Squad[1]->Bag->Inventory[0];
	Mode->Squad[1]->Bag->Inventory[0] = Charge;
	UGeneratedCampaignSave* ChargeSnapshot = Mode->Snapshot(Level, true);
	if (!TestNotNull(TEXT("Snapshot containing a charge"), ChargeSnapshot)) { AddError(Mode->LastError); return false; }
	TestEqual(TEXT("Charge snapshot uses schema 9"), ChargeSnapshot->Schema, 9);
	ChargeSnapshot->Sequence = 1;
	if (!TestTrue(TEXT("Seal charge snapshot"), ChargeSnapshot->Seal(ChargeError)) || !TestTrue(TEXT("Validate charge snapshot"), ChargeSnapshot->Validate(ChargeError))) { AddError(ChargeError); return false; }
	AGeneratedCampaignPlayer* ChargeDroid = Cast<AGeneratedCampaignPlayer>(PC->GetPawn());
	if (!TestNotNull(TEXT("Controlled droid for placement preflight"), ChargeDroid)) { return false; }
	const FTransform BeforePlacement = ChargeDroid->GetActorTransform();
	const F_InventoryItem PreviousControlledItem = ChargeDroid->Bag->Inventory[0];
	ChargeDroid->Bag->Inventory[0] = Charge;
	ChargeDroid->SetActorLocation(Level->GetActorTransform().TransformPosition(FVector(Level->Layout.Rooms[3].Center) + FVector(0, 0, 90)), false, nullptr, ETeleportType::TeleportPhysics);
	FVector Floor(17, 18, 19); const int32 ActorCount = Level->GameplayActors.Num();
	TestFalse(TEXT("Stale source droid rejected"), Mode->PrepareDemolitionPlacement(PC, FGuid::NewGuid(), 0, Charge.Instance.Identity, 30, Floor, ChargeError));
	TestFalse(TEXT("Stale charge identity rejected"), Mode->PrepareDemolitionPlacement(PC, ChargeDroid->DroidId, 0, FGuid::NewGuid(), 30, Floor, ChargeError));
	TestFalse(TEXT("Short countdown rejected"), Mode->PrepareDemolitionPlacement(PC, ChargeDroid->DroidId, 0, Charge.Instance.Identity, 29, Floor, ChargeError));
	TestFalse(TEXT("Long countdown rejected"), Mode->PrepareDemolitionPlacement(PC, ChargeDroid->DroidId, 0, Charge.Instance.Identity, 121, Floor, ChargeError));
	ChargeDroid->Bag->Inventory[0].Health = 1;
	TestFalse(TEXT("Forged charge rejected"), Mode->PrepareDemolitionPlacement(PC, ChargeDroid->DroidId, 0, Charge.Instance.Identity, 30, Floor, ChargeError));
	ChargeDroid->Bag->Inventory[0] = Charge;
	TestEqual(TEXT("Failed preflights preserve floor output"), Floor, FVector(17, 18, 19));
	if (!TestTrue(TEXT("Valid charge preflight finds generator floor"), Mode->PrepareDemolitionPlacement(PC, ChargeDroid->DroidId, 0, Charge.Instance.Identity, 30, Floor, ChargeError))) { AddError(ChargeError); return false; }
	TestEqual(TEXT("Floor belongs to generator level"), Floor.Z, Level->GetActorLocation().Z + Level->Layout.Rooms[3].Center.Z);
	TestTrue(TEXT("Maximum timer passes preflight"), Mode->PrepareDemolitionPlacement(PC, ChargeDroid->DroidId, 0, Charge.Instance.Identity, 120, Floor, ChargeError));
	TestTrue(TEXT("Preflight never consumes or arms"), ChargeDroid->Bag->Inventory[0].Instance.Identity == Charge.Instance.Identity && !Mode->IsEscapeArmed() && Level->GameplayActors.Num() == ActorCount);
	AActor* FloorObstacle = World->SpawnActor<AActor>();
	if (!TestNotNull(TEXT("Floor obstruction fixture"), FloorObstacle)) { return false; }
	UBoxComponent* Obstacle = NewObject<UBoxComponent>(FloorObstacle); FloorObstacle->SetRootComponent(Obstacle);
	Obstacle->SetBoxExtent(FVector(20, 20, 5)); Obstacle->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Obstacle->SetCollisionResponseToAllChannels(ECR_Ignore); Obstacle->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	Obstacle->RegisterComponent(); FloorObstacle->SetActorLocation(Floor + FVector(0, 0, 8));
	TestFalse(TEXT("Obstructed floor rejected"), Mode->PrepareDemolitionPlacement(PC, ChargeDroid->DroidId, 0, Charge.Instance.Identity, 30, Floor, ChargeError));
	Obstacle->SetBoxExtent(FVector(2, 2, 2)); FloorObstacle->SetActorLocation(Floor + FVector(8, 0, 12));
	TestFalse(TEXT("Obstructed footprint rejected even if floor ray is clear"), Mode->PrepareDemolitionPlacement(PC, ChargeDroid->DroidId, 0, Charge.Instance.Identity, 30, Floor, ChargeError));
	TestFalse(TEXT("Obstructed planting transaction rejected"), Mode->PlantDemolitionCharge(PC, ChargeDroid->DroidId, 0, Charge.Instance.Identity, 30, ChargeError));
	TestTrue(TEXT("Obstructed planting retains exact item and state"), UItemisationLibrary::SameItem(ChargeDroid->Bag->Inventory[0], Charge) && Level->GameplayActors.Num() == ActorCount && !Mode->IsEscapeArmed());
	FloorObstacle->Destroy();
	ChargeDroid->AddActorWorldOffset(FVector(0, 0, 30), false, nullptr, ETeleportType::TeleportPhysics);
	TestFalse(TEXT("Airborne droid rejected"), Mode->PrepareDemolitionPlacement(PC, ChargeDroid->DroidId, 0, Charge.Instance.Identity, 30, Floor, ChargeError));
	ChargeDroid->AddActorWorldOffset(FVector(0, 0, -30), false, nullptr, ETeleportType::TeleportPhysics);
	if (!Mode->EscapeCountdown.Arm(30, ChargeError)) { AddError(ChargeError); return false; }
	TestFalse(TEXT("Already armed countdown rejected"), Mode->PrepareDemolitionPlacement(PC, ChargeDroid->DroidId, 0, Charge.Instance.Identity, 30, Floor, ChargeError));
	Mode->EscapeCountdown = FBaseEscapeCountdown();
	ChargeDroid->SetActorLocation(Level->GetActorTransform().TransformPosition(FVector(Level->Layout.Rooms[0].Center) + FVector(0, 0, 90)), false, nullptr, ETeleportType::TeleportPhysics);
	TestFalse(TEXT("Outside generator room rejected"), Mode->PrepareDemolitionPlacement(PC, ChargeDroid->DroidId, 0, Charge.Instance.Identity, 30, Floor, ChargeError));
	ChargeDroid->SetActorTransform(BeforePlacement, false, nullptr, ETeleportType::TeleportPhysics);
	ChargeDroid->Bag->Inventory[0] = PreviousControlledItem;
	FGuid RejectedProfile;
	TestFalse(TEXT("Export rejects droid carrying a charge"), Mode->ExportSquadMember(PC, 1, RejectedProfile, ChargeError));
	TestTrue(TEXT("Rejected export leaves no staged profile and preserves charge"), !RejectedProfile.IsValid() && Mode->Squad[1]->Bag->Inventory[0].Instance.Identity == Charge.Instance.Identity);
	TestTrue(TEXT("Rejected export explains charge restriction"), ChargeError.Contains(TEXT("demolition charges")));
	Mode->Squad[1]->Bag->Inventory[0] = PreviousBagItem;
	AGeneratedCampaignPlayer* PistolDroid = Mode->Squad[3];
	PistolDroid->RefreshArmourVisuals();
	TestTrue(TEXT("Pistol appears on the droid hand"), PistolDroid->RolledWeaponVisual->GetSkeletalMeshAsset() == PistolMesh && PistolDroid->RolledWeaponVisual->GetAttachSocketName() == FName(TEXT("hand_r")));
	const int32 WeaponSlot = int32(E_EquipmentSlot::ES_Weapon);
	const F_InventoryItem EquippedPistol = PistolDroid->Items->Equipment[WeaponSlot];
	PistolDroid->Items->Equipment[WeaponSlot] = F_InventoryItem(); PistolDroid->RefreshArmourVisuals();
	TestNull(TEXT("Unequipped pistol visual removed"), PistolDroid->RolledWeaponVisual->GetSkeletalMeshAsset());
	PistolDroid->Items->Equipment[WeaponSlot] = EquippedPistol; PistolDroid->RefreshArmourVisuals();
	TestTrue(TEXT("Re-equipping preserves exact pistol and visual"), UItemisationLibrary::SameItem(PistolDroid->Items->Equipment[WeaponSlot], EquippedPistol) && PistolDroid->RolledWeaponVisual->GetSkeletalMeshAsset() == PistolMesh);
	PistolDroid->Items->Equipment[WeaponSlot].Instance.Ammo = 2;
	PistolDroid->Items->Equipment[WeaponSlot].Instance.Reserve = 5;
	PistolDroid->Items->AttackWait = 0; PistolDroid->Items->ReloadWait = 0;
	TestTrue(TEXT("Successful pistol attack"), PistolDroid->Items->Attack(PistolDroid->GetActorLocation(), FVector::UpVector, PC));
	UAnimSingleNodeInstance* WeaponAnimation = PistolDroid->RolledWeaponVisual->GetSingleNodeInstance();
	TestTrue(TEXT("Successful attack plays pistol fire"), WeaponAnimation && WeaponAnimation->GetCurrentAsset() == FireAnimation);
	TestFalse(TEXT("Reload rejected while weapon recovers"), PistolDroid->Items->Reload());
	TestTrue(TEXT("Rejected reload does not start animation"), WeaponAnimation && WeaponAnimation->GetCurrentAsset() == FireAnimation);
	PistolDroid->Items->AttackWait = 0;
	TestTrue(TEXT("Successful pistol reload"), PistolDroid->Items->Reload());
	WeaponAnimation = PistolDroid->RolledWeaponVisual->GetSingleNodeInstance();
	TestTrue(TEXT("Successful reload plays pistol reload"), WeaponAnimation && WeaponAnimation->GetCurrentAsset() == ReloadAnimation);
	PistolDroid->Items->Equipment[WeaponSlot] = F_InventoryItem(); PistolDroid->RefreshArmourVisuals();
	WeaponAnimation = PistolDroid->RolledWeaponVisual->GetSingleNodeInstance();
	TestTrue(TEXT("Unequip clears old weapon animation"), !WeaponAnimation || !WeaponAnimation->GetCurrentAsset());
	PistolDroid->Items->Equipment[WeaponSlot] = EquippedPistol; PistolDroid->RefreshArmourVisuals();
	WeaponAnimation = PistolDroid->RolledWeaponVisual->GetSingleNodeInstance();
	TestTrue(TEXT("Re-equipped weapon does not resume stale animation"), !WeaponAnimation || !WeaponAnimation->GetCurrentAsset());
	PistolDroid->Items->Equipment[WeaponSlot].Instance.Ammo = 3;
	const F_InventoryItem SavedPistolItem = PistolDroid->Items->Equipment[WeaponSlot];
	PistolDroid->Items->AttackWait = 0; PistolDroid->Items->ReloadWait = 0;
	int32 Controls = 0, Chargers = 0, LootCount = 0;
	for (const AActor* Actor : Level->GameplayActors)
	{
		if (Actor->IsA<AGeneratedLevelControl>()) { ++Controls; TestTrue(TEXT("Configured control class"), Actor->GetClass() == Mode->ControlClass); }
		if (Actor->IsA<AGeneratedChargingPoint>()) { ++Chargers; TestTrue(TEXT("Configured charging point class"), Actor->GetClass() == Mode->ChargingPointClass); }
		if (Actor->IsA<AGeneratedLevelLoot>()) { ++LootCount; TestTrue(TEXT("Configured generated loot class"), Actor->GetClass() == Mode->LootClass); }
	}
	TestTrue(TEXT("Controls, chargers and generated loot present"), Controls > 0 && Chargers > 0 && LootCount > 0);
	const int32 ChestId = Chest->StableId;
	TestEqual(TEXT("Chest has 16 slots"), Chest->ContainerInventoryComponent->Inventory.Num(), 16);
	const FGuid ChestLoot = Chest->ContainerInventoryComponent->Inventory[0].Instance.Identity;
	TestTrue(TEXT("Chest starts with exact rolled loot"), ChestLoot.IsValid());
	AGeneratedLevelControl* Exit = nullptr;
	for (AActor* Actor : Level->GameplayActors)
	{ if (AGeneratedLevelControl* Control = Cast<AGeneratedLevelControl>(Actor); Control && Control->Placement.Kind == ELevelFeature::Exit) { Exit = Control; break; } }
	if (!TestNotNull(TEXT("Exit present"), Exit)) { return false; }
	const int32 PreviousFlags = Level->ProgressFlags;
	Level->ProgressFlags |= Exit->Placement.RequiredFlags;
	TestFalse(TEXT("First exit use warns about remaining chest items"), Exit->OnActorUsed_Implementation(PC));
	TestTrue(TEXT("Exit warning describes base-scoped storage"), PC->Status.Contains(TEXT("will not follow")));
	Level->ProgressFlags = PreviousFlags;
	const FVector Center = Level->GetActorTransform().TransformPosition(FVector(Level->Layout.Rooms[0].Center));
	AGeneratedCampaignPlayer* Droid = Cast<AGeneratedCampaignPlayer>(PC->GetPawn());
	const FVector TowardCenter = (Center - Shop->GetActorLocation()).GetSafeNormal2D();
	Droid->SetActorLocation(Shop->GetActorLocation() + TowardCenter * 150 + FVector(0, 0, 30), false, nullptr, ETeleportType::TeleportPhysics);
	Mode->Gold = 1000;
	const FGuid Purchased = Shop->Stock[0].Item.Instance.Identity;
	const int32 Price = Shop->Stock[0].Price;
	FString Error;
	if (!TestTrue(TEXT("Buy before checkpoint"), Shop->Buy(PC, 0, Purchased, Error))) { AddError(Error); return false; }
	int32 BagIndex = Droid->Bag->Inventory.IndexOfByPredicate([&](const F_InventoryItem& Item) { return Item.Instance.Identity == Purchased; });
	if (!TestTrue(TEXT("Sell before checkpoint"), Shop->Sell(PC, BagIndex, Purchased, Error))) { AddError(Error); return false; }
	const int32 ExpectedGoldBeforeKill = 1000 - Price + Price / 2;
	TestEqual(TEXT("Sale wallet"), Mode->Gold, ExpectedGoldBeforeKill);
	const FGuid DropId = Enemy->DeathItem.Instance.Identity; const int32 Reward = Enemy->GoldReward; const int32 EnemyId = Enemy->StableId;
	TestTrue(TEXT("Enemy reward pre-rolled"), DropId.IsValid());
	FDamageEvent Event; Enemy->TakeDamage(1000, Event, nullptr, Droid);
	TestEqual(TEXT("Death credited once"), Mode->Gold, ExpectedGoldBeforeKill + Reward);
	TestEqual(TEXT("Enemy died"), Enemy->Health, 0.f);
	int32 Drops = 0;
	for (AActor* Actor : Level->GameplayActors) { if (const AGeneratedLevelLoot* Loot = Cast<AGeneratedLevelLoot>(Actor); Loot && Loot->InventoryItem.Instance.Identity == DropId) { ++Drops; } }
	TestEqual(TEXT("Death spawns exactly one item"), Drops, 1);
	Enemy->TakeDamage(1000, Event, nullptr, Droid);
	TestEqual(TEXT("Repeated death does not credit again"), Mode->Gold, ExpectedGoldBeforeKill + Reward);
	AGeneratedLevelLoot* RewardDrop = nullptr;
	for (AActor* Actor : Level->GameplayActors) { if (AGeneratedLevelLoot* Loot = Cast<AGeneratedLevelLoot>(Actor); Loot && Loot->InventoryItem.Instance.Identity == DropId) { RewardDrop = Loot; break; } }
	if (!TestNotNull(TEXT("Reward pickup"), RewardDrop) || !TestTrue(TEXT("Collect reward"), RewardDrop->OnActorUsed_Implementation(PC))) { return false; }
	TestTrue(TEXT("Enemy reward uses configured pickup class"), RewardDrop->GetClass() == Mode->LootClass);
	TestFalse(TEXT("Reward cannot be collected twice"), RewardDrop->OnActorUsed_Implementation(PC));
	F_InventoryItem Unclaimed;
	if (!UItemisationLibrary::RollItem(Mode->ItemCatalog, TEXT("Weapon.Pistol"), 456, 6, E_Quality::Q_Common, Unclaimed, Error)) { AddError(Error); return false; }
	Unclaimed.Instance.Ammo = 3;
	FActorSpawnParameters Spawn; Spawn.Owner = Level; Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AGeneratedLevelLoot* Other = World->SpawnActor<AGeneratedLevelLoot>(Droid->GetActorLocation(), FRotator::ZeroRotator, Spawn);
	if (!TestNotNull(TEXT("Unclaimed pickup fixture"), Other)) { return false; }
	Other->StableId = 9001; Other->InventoryItem = Unclaimed; Other->RefreshPresentation(); Level->GameplayActors.Add(Other);
	TestTrue(TEXT("Pickup displays mapped mesh"), Other->StaticMesh->GetStaticMesh() == PistolPickup);
	TestTrue(TEXT("Pickup mapping leaves exact item unchanged"), UItemisationLibrary::SameItem(Other->InventoryItem, Unclaimed));
	const int32 GoldBeforeAutosaves = Mode->Gold;
	const FTransform SafeTransform = Droid->GetActorTransform();
	Droid->SetActorLocation(FVector(10000000, 0, 0), false, nullptr, ETeleportType::TeleportPhysics);
	Mode->Tick(599.f);
	TestFalse(TEXT("Autosave not written before ten minutes"), UGameplayStatics::DoesSaveGameExist(Slot + TEXT(".Auto01.A"), 0));
	AddExpectedError(TEXT("Checkpoint inside a room"), EAutomationExpectedErrorFlags::Contains, 1);
	Mode->Tick(1.f);
	TestFalse(TEXT("Unsafe autosave does not write"), UGameplayStatics::DoesSaveGameExist(Slot + TEXT(".Auto01.A"), 0));
	Droid->SetActorTransform(SafeTransform, false, nullptr, ETeleportType::TeleportPhysics);
	Mode->Tick(29.f);
	TestFalse(TEXT("Unsafe autosave waits before retry"), UGameplayStatics::DoesSaveGameExist(Slot + TEXT(".Auto01.A"), 0));
	Mode->Tick(1.f);
	if (!TestTrue(TEXT("Safe autosave retries after thirty seconds"), UGameplayStatics::DoesSaveGameExist(Slot + TEXT(".Auto01.A"), 0))) { return false; }
	for (int32 Index = 1; Index < 4; ++Index)
	{
		Mode->Gold = GoldBeforeAutosaves + Index;
		if (!TestTrue(TEXT("Write rotating autosave"), Mode->SaveAutosave())) { AddError(Mode->LastError); return false; }
	}
	UGeneratedCampaignSave* Auto1 = Cast<UGeneratedCampaignSave>(UGameplayStatics::LoadGameFromSlot(Slot + TEXT(".Auto01.B"), 0));
	UGeneratedCampaignSave* Auto2 = Cast<UGeneratedCampaignSave>(UGameplayStatics::LoadGameFromSlot(Slot + TEXT(".Auto02.B"), 0));
	UGeneratedCampaignSave* Auto3 = Cast<UGeneratedCampaignSave>(UGameplayStatics::LoadGameFromSlot(Slot + TEXT(".Auto03.A"), 0));
	TestTrue(TEXT("Fourth autosave replaces oldest while retaining next two"), Auto1 && Auto2 && Auto3 && Auto1->Validate(Error) && Auto2->Validate(Error) && Auto3->Validate(Error) &&
		Auto1->Sequence == 4 && Auto1->Gold == GoldBeforeAutosaves + 3 && Auto2->Sequence == 2 && Auto2->Gold == GoldBeforeAutosaves + 1 && Auto3->Sequence == 3 && Auto3->Gold == GoldBeforeAutosaves + 2);
	if (!Auto2) { return false; }
	FString SaveDescription;
	TestTrue(TEXT("Describe occupied autosave"), Mode->DescribeSaveSlot(true, 2, SaveDescription) && SaveDescription.Contains(TEXT("mission 1 base 1")) && SaveDescription.Contains(TEXT("generation 2")));
	UGeneratedCampaignSave* ChangedAuto = DuplicateObject<UGeneratedCampaignSave>(Auto2, GetTransientPackage()); ChangedAuto->Gold += 1;
	if (!TestTrue(TEXT("Seal modified autosave"), ChangedAuto->Seal(Error)) || !TestTrue(TEXT("Write external autosave change"), UGameplayStatics::SaveGameToSlot(ChangedAuto, Slot + TEXT(".Auto02.B"), 0))) { return false; }
	TestFalse(TEXT("Changed autosave selection reports conflict"), Mode->DescribeSaveSlot(true, 2, SaveDescription));
	TestTrue(TEXT("Selection explains external change"), SaveDescription.Contains(TEXT("changed externally")));
	AddExpectedError(TEXT("Checkpoint changed externally or is incompatible"), EAutomationExpectedErrorFlags::Contains, 2);
	TestFalse(TEXT("Changed autosave prevents rotation"), Mode->SaveAutosave());
	TestFalse(TEXT("Changed autosave cannot be loaded"), Mode->LoadAutosave(2));
	if (!TestTrue(TEXT("Restore test-owned autosave"), UGameplayStatics::SaveGameToSlot(Auto2, Slot + TEXT(".Auto02.B"), 0))) { return false; }
	AddExpectedError(TEXT("Autosave restore requires a ready standalone campaign and slot 1-3"), EAutomationExpectedErrorFlags::Contains, 2);
	TestFalse(TEXT("Autosave slot zero rejected"), Mode->LoadAutosave(0));
	TestFalse(TEXT("Autosave slot four rejected"), Mode->LoadAutosave(4));
	Mode->Gold = GoldBeforeAutosaves;
	AddExpectedError(TEXT("Manual save requires a ready standalone campaign and slot 1-10"), EAutomationExpectedErrorFlags::Contains, 2);
	TestFalse(TEXT("Manual slot zero rejected"), Mode->SaveManualCampaign(0));
	TestFalse(TEXT("Manual slot eleven rejected"), Mode->SaveManualCampaign(11));
	AddExpectedError(TEXT("No manual save exists in that slot"), EAutomationExpectedErrorFlags::Contains, 1);
	TestFalse(TEXT("Empty manual slot rejected"), Mode->LoadManualCampaign(4));
	if (!TestTrue(TEXT("Manual slot ten accepted"), Mode->SaveManualCampaign(10))) { AddError(Mode->LastError); return false; }
	const int32 OriginalGold = Mode->Gold;
	Mode->Gold -= 11;
	if (!TestTrue(TEXT("Save first manual generation"), Mode->SaveManualCampaign(1))) { AddError(Mode->LastError); return false; }
	Mode->Gold = OriginalGold;
	if (!TestTrue(TEXT("Overwrite manual slot with alternate generation"), Mode->SaveManualCampaign(1))) { AddError(Mode->LastError); return false; }
	UGeneratedCampaignSave* OriginalManual = Cast<UGeneratedCampaignSave>(UGameplayStatics::LoadGameFromSlot(Slot + TEXT(".Manual01.B"), 0));
	if (!TestNotNull(TEXT("Read latest manual generation"), OriginalManual)) { return false; }
	UCampaignSaveBrowser* Browser = CreateWidget<UCampaignSaveBrowser>(World, UCampaignSaveBrowser::StaticClass());
	if (!TestNotNull(TEXT("Create native save browser"), Browser)) { return false; }
	Browser->InitializeBrowser(PC); TSharedPtr<SWidget> BrowserRoot = Browser->TakeWidget();
	if (!TestTrue(TEXT("Browser builds Slate root"), BrowserRoot.IsValid()) || !TestNotNull(TEXT("Browser builds UMG root"), Browser->WidgetTree->RootWidget.Get())) { return false; }
	TArray<UWidget*> BrowserWidgets; Browser->WidgetTree->GetAllWidgets(BrowserWidgets);
	UComboBoxString* BrowserSlots = nullptr;
	for (UWidget* Widget : BrowserWidgets) { if (UComboBoxString* Combo = Cast<UComboBoxString>(Widget)) { BrowserSlots = Combo; break; } }
	if (!TestNotNull(TEXT("Browser slot selector"), BrowserSlots) || !TestEqual(TEXT("Ten manual and three autosave choices"), BrowserSlots->GetOptionCount(), 13)) { return false; }
	auto ClickBrowser = [&](const TCHAR* Caption)
	{
		for (UWidget* Widget : BrowserWidgets)
		{
			UButton* Button = Cast<UButton>(Widget); UTextBlock* Label = Button ? Cast<UTextBlock>(Button->GetContent()) : nullptr;
			if (Label && Label->GetText().ToString() == Caption) { Button->OnClicked.Broadcast(); return true; }
		}
		AddError(FString::Printf(TEXT("Missing browser button: %s"), Caption)); return false;
	};
	BrowserSlots->SetSelectedIndex(3); ClickBrowser(TEXT("Save selected"));
	TestFalse(TEXT("First save click does not write"), UGameplayStatics::DoesSaveGameExist(Slot + TEXT(".Manual04.A"), 0));
	BrowserSlots->SetSelectedIndex(4); BrowserSlots->SetSelectedIndex(3); ClickBrowser(TEXT("Save selected"));
	TestFalse(TEXT("Changing selection clears save confirmation"), UGameplayStatics::DoesSaveGameExist(Slot + TEXT(".Manual04.A"), 0));
	ClickBrowser(TEXT("Save selected"));
	TestTrue(TEXT("Confirmed browser save writes selected slot"), UGameplayStatics::DoesSaveGameExist(Slot + TEXT(".Manual04.A"), 0));
	BrowserSlots->SetSelectedIndex(10); ClickBrowser(TEXT("Save selected")); ClickBrowser(TEXT("Save selected"));
	UGeneratedCampaignSave* AutoAfterBrowser = Cast<UGeneratedCampaignSave>(UGameplayStatics::LoadGameFromSlot(Slot + TEXT(".Auto01.B"), 0));
	TestTrue(TEXT("Browser cannot manually overwrite autosaves"), AutoAfterBrowser && AutoAfterBrowser->Sequence == 4 && AutoAfterBrowser->Checksum == Auto1->Checksum);
	BrowserSlots->SetSelectedIndex(11); ClickBrowser(TEXT("Restore selected"));
	if (!TestTrue(TEXT("Autosave rotates while browser remains open"), Mode->SaveAutosave())) { AddError(Mode->LastError); return false; }
	ClickBrowser(TEXT("Restore selected"));
	bool ReportedChanged = false;
	for (UWidget* Widget : BrowserWidgets) { if (UTextBlock* Text = Cast<UTextBlock>(Widget)) { ReportedChanged |= Text->GetText().ToString().Contains(TEXT("Slot changed; review")); } }
	TestTrue(TEXT("Rotated autosave invalidates pending restore"), ReportedChanged && !Mode->IsLoading());
	BrowserSlots->SetSelectedIndex(0); ClickBrowser(TEXT("Restore selected"));
	UGeneratedCampaignSave* ChangedManual = DuplicateObject<UGeneratedCampaignSave>(OriginalManual, GetTransientPackage());
	ChangedManual->Gold += 1;
	if (!TestTrue(TEXT("Seal externally changed fixture"), ChangedManual->Seal(Error)) || !TestTrue(TEXT("Write external change"), UGameplayStatics::SaveGameToSlot(ChangedManual, Slot + TEXT(".Manual01.B"), 0))) { return false; }
	ClickBrowser(TEXT("Restore selected"));
	bool ReportedExternalChange = false;
	for (UWidget* Widget : BrowserWidgets) { if (UTextBlock* Text = Cast<UTextBlock>(Widget)) { ReportedExternalChange |= Text->GetText().ToString().Contains(TEXT("changed externally")); } }
	TestTrue(TEXT("Externally changed slot is reported and not restored"), ReportedExternalChange && !Mode->IsLoading());
	AddExpectedError(TEXT("Checkpoint changed externally or is incompatible"), EAutomationExpectedErrorFlags::Contains, 2);
	TestFalse(TEXT("Externally changed manual slot not overwritten"), Mode->SaveManualCampaign(1));
	TestFalse(TEXT("Externally changed manual slot not loaded"), Mode->LoadManualCampaign(1));
	if (!TestTrue(TEXT("Restore test-owned original manual generation"), UGameplayStatics::SaveGameToSlot(OriginalManual, Slot + TEXT(".Manual01.B"), 0))) { return false; }
	UGeneratedCampaignSave* Foreign = Cast<UGeneratedCampaignSave>(UGameplayStatics::LoadGameFromSlot(Slot + TEXT(".Manual01.A"), 0));
	if (!TestNotNull(TEXT("Read manual fixture"), Foreign)) { return false; }
	Foreign->CampaignId = FGuid::NewGuid();
	if (!TestTrue(TEXT("Seal foreign fixture"), Foreign->Seal(Error)) || !TestTrue(TEXT("Write foreign fixture"), UGameplayStatics::SaveGameToSlot(Foreign, Slot + TEXT(".Manual02.A"), 0))) { return false; }
	AddExpectedError(TEXT("Manual slot belongs to a different campaign"), EAutomationExpectedErrorFlags::Contains, 2);
	TestFalse(TEXT("Foreign manual slot not overwritten"), Mode->SaveManualCampaign(2));
	TestFalse(TEXT("Foreign manual slot not loaded"), Mode->LoadManualCampaign(2));
	UGeneratedCampaignSave* ForeignAfter = Cast<UGeneratedCampaignSave>(UGameplayStatics::LoadGameFromSlot(Slot + TEXT(".Manual02.A"), 0));
	TestTrue(TEXT("Foreign manual slot retained"), ForeignAfter && ForeignAfter->CampaignId == Foreign->CampaignId && ForeignAfter->Checksum == Foreign->Checksum);
	UGeneratedCampaignSave* Corrupt = NewObject<UGeneratedCampaignSave>();
	if (!TestTrue(TEXT("Write corrupt manual fixture"), UGameplayStatics::SaveGameToSlot(Corrupt, Slot + TEXT(".Manual03.A"), 0))) { return false; }
	AddExpectedError(TEXT("Unsupported or invalid campaign save schema/state"), EAutomationExpectedErrorFlags::Contains, 2);
	TestFalse(TEXT("Corrupt manual slot not overwritten"), Mode->SaveManualCampaign(3));
	TestTrue(TEXT("Corrupt manual file retained"), UGameplayStatics::DoesSaveGameExist(Slot + TEXT(".Manual03.A"), 0));
	Mode->Gold += 7;
	if (!TestTrue(TEXT("Save later loop checkpoint"), Mode->SaveCampaign())) { AddError(Mode->LastError); return false; }
	const int32 SequenceBeforeEscape = Mode->SaveSequence;
	const float ElapsedBeforeEscape = Mode->AutosaveElapsed;
	Droid = Cast<AGeneratedCampaignPlayer>(PC->GetPawn()); Level = Mode->Builder->CurrentLevel;
	if (!TestNotNull(TEXT("Droid for planting transaction"), Droid)) { return false; }
	Droid->Bag->Inventory[0] = Charge;
	Droid->SetActorLocation(Level->GetActorTransform().TransformPosition(FVector(Level->Layout.Rooms[3].Center) + FVector(0, 0, 90)), false, nullptr, ETeleportType::TeleportPhysics);
	const int32 ActorsBeforePlant = Level->GameplayActors.Num();
	TestFalse(TEXT("Stale placement request fails"), Mode->PlantDemolitionCharge(PC, Droid->DroidId, 0, FGuid::NewGuid(), 30, Error));
	TestFalse(TEXT("Invalid planting timer fails"), Mode->PlantDemolitionCharge(PC, Droid->DroidId, 0, Charge.Instance.Identity, 121, Error));
	TestTrue(TEXT("Failed placement retains exact item and world"), UItemisationLibrary::SameItem(Droid->Bag->Inventory[0], Charge) && Level->GameplayActors.Num() == ActorsBeforePlant && !Mode->IsEscapeArmed());
	TestTrue(TEXT("Unarmed campaign has no demolition HUD"), Mode->DemolitionCountdownText().IsEmpty());
	TArray<FGuid> Present; Present.Add(Droid->DroidId);
	AGeneratedLevel* PreparedLevel = Level; UGeneratedCampaignSave* PreparedCheckpoint = nullptr;
	TestFalse(TEXT("Unarmed evacuation preflight rejected"), Mode->CheckDemolitionEvacuationReady(Error));
	TestFalse(TEXT("Unarmed evacuation candidate rejected"), Mode->PrepareLossFreeEvacuation(PreparedLevel, PreparedCheckpoint, Error));
	TestTrue(TEXT("Rejected candidate preserves outputs"), PreparedLevel == Level && !PreparedCheckpoint && !Error.IsEmpty());
	TestFalse(TEXT("Entrance assessment requires planted charge"), Mode->AssessEntrancePresence(Present, Error));
	TestTrue(TEXT("Rejected unarmed assessment preserves output"), Present.Num() == 1 && Present[0] == Droid->DroidId);
	if (!TestTrue(TEXT("Plant exact charge transaction"), Mode->PlantDemolitionCharge(PC, Droid->DroidId, 0, Charge.Instance.Identity, 30, Error))) { AddError(Error); return false; }
	TWeakObjectPtr<AActor> Planted = Mode->PlantedDemolitionActor;
	TestTrue(TEXT("Plant consumes exact bag slot and keeps exact planted item"), Droid->Bag->Inventory[0].ID.IsNone() && UItemisationLibrary::SameItem(Mode->PlantedDemolitionCharge, Charge));
	TestTrue(TEXT("Plant creates owned visual and arms countdown"), Planted.IsValid() && Planted->GetOwner() == Level && Level->GameplayActors.Contains(Planted.Get()) && Level->GameplayActors.Num() == ActorsBeforePlant + 1 && Mode->EscapeCountdown.GetRemaining() == 30);
	TestEqual(TEXT("Planted HUD shows full countdown"), Mode->DemolitionCountdownText(), FString(TEXT("DETONATION IN 00:30 - REACH THE ENTRANCE")));
	const FBaseEscapeCountdown PlantedCountdown = Mode->EscapeCountdown;
	Mode->EscapeCountdown = FBaseEscapeCountdown();
	if (!Mode->EscapeCountdown.Arm(120, Error)) { AddError(Error); return false; }
	TestEqual(TEXT("HUD formats maximum timer"), Mode->DemolitionCountdownText(), FString(TEXT("DETONATION IN 02:00 - REACH THE ENTRANCE")));
	if (!Mode->EscapeCountdown.Advance(1, Error)) { AddError(Error); return false; }
	TestEqual(TEXT("HUD formats minute rollover"), Mode->DemolitionCountdownText(), FString(TEXT("DETONATION IN 01:59 - REACH THE ENTRANCE")));
	Mode->EscapeCountdown = PlantedCountdown;
	UStaticMeshComponent* PlantedVisual = Planted.IsValid() ? Planted->FindComponentByClass<UStaticMeshComponent>() : nullptr;
	TestTrue(TEXT("Plant visual uses charge mesh above generator floor"), PlantedVisual && PlantedVisual->IsRegistered() && PlantedVisual->GetCollisionEnabled() == ECollisionEnabled::NoCollision && PlantedVisual->GetStaticMesh() == Charge.WorldMesh && FMath::IsNearlyEqual(PlantedVisual->GetComponentLocation().Z, Level->GetActorLocation().Z + Level->Layout.Rooms[3].Center.Z + 10));
	TestFalse(TEXT("Charge cannot be planted twice"), Mode->PlantDemolitionCharge(PC, Droid->DroidId, 0, Charge.Instance.Identity, 30, Error));
	TArray<FTransform> BeforePresence;
	for (AGeneratedCampaignPlayer* Member : Mode->Squad) { BeforePresence.Add(Member->GetActorTransform()); }
	const FLevelRoom& EntranceRoom = Level->Layout.Rooms[0];
	for (int32 Index = 0; Index < 4; ++Index)
	{
		const FVector Local = FVector(EntranceRoom.Center) + FVector(Index * 100, 0, 90);
		Mode->Squad[Index]->SetActorLocation(Level->GetActorTransform().TransformPosition(Local), false, nullptr, ETeleportType::TeleportPhysics);
	}
	const int32 FlagsBeforeEvacuation = Level->ProgressFlags;
	Level->ProgressFlags &= ~8;
	TestFalse(TEXT("Evacuation preflight requires objective"), Mode->CheckDemolitionEvacuationReady(Error));
	TestTrue(TEXT("Missing objective explains rejection"), Error.Contains(TEXT("objective")));
	Level->ProgressFlags |= 8;
	TestTrue(TEXT("Complete squad at entrance passes evacuation preflight"), Mode->CheckDemolitionEvacuationReady(Error));
	TestTrue(TEXT("Successful preflight does not arm escape completion or unlock saves"), Error.IsEmpty() && Mode->IsEscapeArmed() && !Mode->EscapeCountdown.CanSave() && Mode->EscapeCountdown.GetRemaining() == 30);
	TestNull(TEXT("Ordinary capture cannot bypass armed save lock"), Mode->CaptureSnapshot(Level, true, false));
	TestNull(TEXT("Current level cannot be staged as evacuation destination"), Mode->CaptureSnapshot(Level, true, true));
	const int32 SequenceBeforePreparation = Mode->SaveSequence; const FString ChecksumBeforePreparation = Mode->SaveChecksum;
	PreparedLevel = nullptr; PreparedCheckpoint = nullptr;
	if (!TestTrue(TEXT("Prepare loss-free evacuation candidate"), Mode->PrepareLossFreeEvacuation(PreparedLevel, PreparedCheckpoint, Error))) { AddError(Error); return false; }
	TestTrue(TEXT("Prepared checkpoint is sealed and valid"), PreparedLevel && PreparedCheckpoint && PreparedCheckpoint->Validate(Error));
	if (!PreparedLevel || !PreparedCheckpoint) { return false; }
	TestTrue(TEXT("Candidate is approved next base"), PreparedLevel != Level && PreparedLevel->Layout.Hash == Mode->Approved[Level->Layout.Recipe.Base].Hash && PreparedCheckpoint->LayoutHash == PreparedLevel->Layout.Hash);
	TestTrue(TEXT("Preparation leaves current level, charge and save generation unchanged"), Mode->Builder->CurrentLevel == Level && Planted.IsValid() && Mode->IsEscapeArmed() && !Mode->EscapeCountdown.CanSave() && Mode->EscapeCountdown.GetRemaining() == 30 && Mode->SaveSequence == SequenceBeforePreparation && Mode->SaveChecksum == ChecksumBeforePreparation);
	TestEqual(TEXT("Prepared checkpoint retains full squad"), PreparedCheckpoint->Squad.Num(), Mode->Squad.Num());
	for (int32 Index = 0; Index < PreparedCheckpoint->Squad.Num() && Index < Mode->Squad.Num(); ++Index)
	{
		TestEqual(TEXT("Prepared squad identity retained"), PreparedCheckpoint->Squad[Index].DroidId, Mode->Squad[Index]->DroidId);
		TestEqual(TEXT("Prepared squad bag size retained"), PreparedCheckpoint->Squad[Index].Inventory.Num(), Mode->Squad[Index]->Bag->Inventory.Num());
		for (int32 SlotIndex = 0; SlotIndex < PreparedCheckpoint->Squad[Index].Inventory.Num(); ++SlotIndex)
		{ TestTrue(TEXT("Prepared bag item retained exactly"), UItemisationLibrary::SameItem(PreparedCheckpoint->Squad[Index].Inventory[SlotIndex], Mode->Squad[Index]->Bag->Inventory[SlotIndex])); }
	}
	TestTrue(TEXT("Prepared equipment retains exact instance"), UItemisationLibrary::SameItem(PreparedCheckpoint->Squad[3].Equipment[WeaponSlot], Mode->Squad[3]->Items->Equipment[WeaponSlot]));
	PreparedLevel->Destroy(); PreparedLevel = Level; PreparedCheckpoint = nullptr;
	auto CountOwnedLevels = [&]() { int32 Count = 0; for (TActorIterator<AGeneratedLevel> It(World); It; ++It) { if (IsValid(*It) && It->GetOwner() == Mode->Builder) { ++Count; } } return Count; };
	const int32 LevelsBeforeFailure = CountOwnedLevels();
	const TSubclassOf<AGeneratedLevelControl> SavedControlClass = Mode->ControlClass; Mode->ControlClass = nullptr;
	TestFalse(TEXT("Failed candidate population is rejected"), Mode->PrepareLossFreeEvacuation(PreparedLevel, PreparedCheckpoint, Error));
	Mode->ControlClass = SavedControlClass;
	TestTrue(TEXT("Failed population destroys candidate and preserves live state"), !Error.IsEmpty() && CountOwnedLevels() == LevelsBeforeFailure && PreparedLevel == Level && !PreparedCheckpoint && Mode->Builder->CurrentLevel == Level && Mode->SaveSequence == SequenceBeforePreparation && Mode->IsEscapeArmed());
	Mode->SaveChecksum = TEXT("changed externally");
	TestFalse(TEXT("Evacuation refuses a changed checkpoint generation"), Mode->CompleteLossFreeEvacuation(Error));
	Mode->SaveChecksum = ChecksumBeforePreparation;
	TestTrue(TEXT("Failed evacuation preserves level, charge and save lock"), !Error.IsEmpty() && CountOwnedLevels() == LevelsBeforeFailure && Mode->Builder->CurrentLevel == Level && Planted.IsValid() && Mode->SaveSequence == SequenceBeforePreparation && Mode->IsEscapeArmed() && !Mode->EscapeCountdown.CanSave());
	Mode->FailEvacuationReadBackForTest = true;
	TestFalse(TEXT("Unverified evacuation checkpoint does not commit"), Mode->CompleteLossFreeEvacuation(Error));
	Mode->FailEvacuationReadBackForTest = false;
	TestTrue(TEXT("Unverified evacuation retains intent marker and live level"), Error.Contains(TEXT("recovery")) && UGameplayStatics::DoesSaveGameExist(Slot + TEXT(".EvacuationPending"), 0) && Mode->Builder->CurrentLevel == Level && Planted.IsValid() && Mode->IsEscapeArmed() && Mode->SaveSequence == SequenceBeforePreparation);
	FEvacuationRecoveryInspection Inspection;
	TestTrue(TEXT("Inspect interrupted evacuation"), AGeneratedCampaignGameMode::InspectPendingEvacuation(Slot, Inspection, Error));
	TestTrue(TEXT("Intent anchors exact prior and proposed checkpoints"), Inspection.PreviousMatches && Inspection.DestinationPresent && Inspection.DestinationMatches);
	TestTrue(TEXT("Stage previous evacuation checkpoint"), Mode->CheckPendingEvacuationCandidate(false, Error));
	TestTrue(TEXT("Stage destination evacuation checkpoint"), Mode->CheckPendingEvacuationCandidate(true, Error));
	TestTrue(TEXT("Recovery staging leaves live level and lock intact"), CountOwnedLevels() == LevelsBeforeFailure && Mode->Builder->CurrentLevel == Level && Planted.IsValid() && Mode->IsEscapeArmed() && Mode->SaveSequence == SequenceBeforePreparation && Mode->SaveChecksum == ChecksumBeforePreparation);
	TestTrue(TEXT("Recovery staging leaves both checkpoint identities unchanged"), AGeneratedCampaignGameMode::InspectPendingEvacuation(Slot, Inspection, Error) && Inspection.PreviousMatches && Inspection.DestinationMatches);
	TestFalse(TEXT("Inspection rejects invalid campaign slot"), AGeneratedCampaignGameMode::InspectPendingEvacuation(TEXT("../other"), Inspection, Error));
	TestTrue(TEXT("Invalid slot leaves inspection unchanged"), Inspection.PreviousMatches && Inspection.DestinationPresent && Inspection.DestinationMatches && !Error.IsEmpty());
	UGeneratedEvacuationIntent* Intent = Cast<UGeneratedEvacuationIntent>(UGameplayStatics::LoadGameFromSlot(Slot + TEXT(".EvacuationPending"), 0));
	if (!TestNotNull(TEXT("Versioned intent marker"), Intent)) { return false; }
	TestTrue(TEXT("Intent retains previous identity"), Intent->PreviousSequence == SequenceBeforePreparation && Intent->PreviousChecksum == ChecksumBeforePreparation && Intent->CampaignId == Mode->CampaignId);
	TestEqual(TEXT("Inspection identifies its validated intent"), Inspection.IntentChecksum, Intent->Checksum);
	const FString OriginalPreviousChecksum = Intent->PreviousChecksum;
	Intent->PreviousChecksum = FString::ChrN(40, TEXT('0'));
	if (!TestTrue(TEXT("Write corrupt test marker"), UGameplayStatics::SaveGameToSlot(Intent, Slot + TEXT(".EvacuationPending"), 0))) { return false; }
	TestFalse(TEXT("Corrupt intent cannot be inspected"), AGeneratedCampaignGameMode::InspectPendingEvacuation(Slot, Inspection, Error));
	TestTrue(TEXT("Failed inspection preserves output"), Inspection.IntentChecksum == Intent->Checksum && Inspection.PreviousMatches && Inspection.DestinationPresent && Inspection.DestinationMatches && !Error.IsEmpty());
	Intent->PreviousChecksum = OriginalPreviousChecksum;
	if (!TestTrue(TEXT("Restore test intent marker"), UGameplayStatics::SaveGameToSlot(Intent, Slot + TEXT(".EvacuationPending"), 0))) { return false; }
	AddExpectedError(TEXT("unresolved write"), EAutomationExpectedErrorFlags::Contains, 1);
	TestFalse(TEXT("Unresolved evacuation prevents checkpoint restore"), Mode->LoadCampaign());
	TestTrue(TEXT("Unresolved evacuation reports recovery"), Mode->LastError.Contains(TEXT("unresolved write")));
	TestFalse(TEXT("Unresolved evacuation prevents fresh slot reuse"), AGeneratedCampaignGameMode::ValidateFreshCampaignSlot(Slot, Error));
	const FString UnverifiedSlot = Slot + ((SequenceBeforePreparation + 1) % 2 ? TEXT(".A") : TEXT(".B"));
	const FString PreviousSlot = Slot + (SequenceBeforePreparation % 2 ? TEXT(".A") : TEXT(".B"));
	UGeneratedCampaignSave* Previous = Cast<UGeneratedCampaignSave>(UGameplayStatics::LoadGameFromSlot(PreviousSlot, 0));
	UGeneratedCampaignSave* Destination = Cast<UGeneratedCampaignSave>(UGameplayStatics::LoadGameFromSlot(UnverifiedSlot, 0));
	if (!TestNotNull(TEXT("Previous recovery checkpoint"), Previous) || !TestNotNull(TEXT("Destination recovery checkpoint"), Destination)) { return false; }
	UGeneratedEvacuationIntent* ReplacementIntent = DuplicateObject<UGeneratedEvacuationIntent>(Intent, Mode);
	ReplacementIntent->DestinationChecksum = FString::ChrN(40, TEXT('0'));
	if (!TestTrue(TEXT("Seal replacement intent"), ReplacementIntent->Seal(Error))) { return false; }
	bool ChangedDuringInspection = false;
	Mode->EvacuationAfterInspectionForTest = [&]() { ChangedDuringInspection = UGameplayStatics::SaveGameToSlot(ReplacementIntent, Slot + TEXT(".EvacuationPending"), 0); };
	TestFalse(TEXT("Valid intent replaced after inspection is rejected"), Mode->CheckPendingEvacuationCandidate(false, Error));
	Mode->EvacuationAfterInspectionForTest = nullptr;
	UGeneratedEvacuationIntent* RetainedReplacement = Cast<UGeneratedEvacuationIntent>(UGameplayStatics::LoadGameFromSlot(Slot + TEXT(".EvacuationPending"), 0));
	TestTrue(TEXT("Replacement intent remains and live level is intact"), ChangedDuringInspection && RetainedReplacement && RetainedReplacement->Checksum == ReplacementIntent->Checksum && Error.Contains(TEXT("changed after inspection")) && CountOwnedLevels() == LevelsBeforeFailure && Mode->Builder->CurrentLevel == Level && Planted.IsValid() && Mode->IsEscapeArmed() && Mode->SaveSequence == SequenceBeforePreparation);
	if (!TestTrue(TEXT("Restore intent after inspection race"), UGameplayStatics::SaveGameToSlot(Intent, Slot + TEXT(".EvacuationPending"), 0))) { return false; }
	bool ChangedDuringStaging = false;
	Mode->EvacuationAfterStagingForTest = [&]() { ChangedDuringStaging = UGameplayStatics::SaveGameToSlot(Previous, UnverifiedSlot, 0); };
	TestFalse(TEXT("Checkpoint changed during staging is rejected"), Mode->CheckPendingEvacuationCandidate(true, Error));
	Mode->EvacuationAfterStagingForTest = nullptr;
	TestTrue(TEXT("Changed checkpoint remains intact and candidate is cleaned"), ChangedDuringStaging && Error.Contains(TEXT("changed during staging")) && CountOwnedLevels() == LevelsBeforeFailure && Mode->Builder->CurrentLevel == Level && Planted.IsValid() && Mode->IsEscapeArmed());
	if (!TestTrue(TEXT("Restore destination after staging race"), UGameplayStatics::SaveGameToSlot(Destination, UnverifiedSlot, 0))) { return false; }
	Mode->EvacuationAfterStagingForTest = [&]() { ChangedDuringStaging = UGameplayStatics::SaveGameToSlot(Previous, Slot + TEXT(".EvacuationPending"), 0); };
	TestFalse(TEXT("Intent changed during staging is rejected"), Mode->CheckPendingEvacuationCandidate(true, Error));
	Mode->EvacuationAfterStagingForTest = nullptr;
	TestTrue(TEXT("Changed intent remains and live level is intact"), ChangedDuringStaging && Error.Contains(TEXT("changed during staging")) && CountOwnedLevels() == LevelsBeforeFailure && Mode->Builder->CurrentLevel == Level && Planted.IsValid() && Mode->IsEscapeArmed());
	if (!TestTrue(TEXT("Restore intent after staging race"), UGameplayStatics::SaveGameToSlot(Intent, Slot + TEXT(".EvacuationPending"), 0))) { return false; }
	UGeneratedCampaignSave* Incompatible = DuplicateObject<UGeneratedCampaignSave>(Destination, Mode);
	Incompatible->LayoutHash = FString::ChrN(40, TEXT('0'));
	if (!TestTrue(TEXT("Seal content-incompatible checkpoint"), Incompatible->Seal(Error) && Incompatible->Validate(Error))) { AddError(Error); return false; }
	const FString OriginalDestinationChecksum = Intent->DestinationChecksum;
	Intent->DestinationChecksum = Incompatible->Checksum;
	if (!TestTrue(TEXT("Write incompatible recovery fixture"), Intent->Seal(Error) && UGameplayStatics::SaveGameToSlot(Intent, Slot + TEXT(".EvacuationPending"), 0) && UGameplayStatics::SaveGameToSlot(Incompatible, UnverifiedSlot, 0))) { return false; }
	TestTrue(TEXT("Incompatible checkpoint matches its intent"), AGeneratedCampaignGameMode::InspectPendingEvacuation(Slot, Inspection, Error) && Inspection.DestinationMatches);
	TestFalse(TEXT("Content-incompatible recovery candidate is rejected"), Mode->CheckPendingEvacuationCandidate(true, Error));
	TestTrue(TEXT("Incompatible recovery explains rejection and retains live state"), Error.Contains(TEXT("layout hash")) && CountOwnedLevels() == LevelsBeforeFailure && Mode->Builder->CurrentLevel == Level && Planted.IsValid() && Mode->IsEscapeArmed());
	UGeneratedCampaignSave* BadEntity = DuplicateObject<UGeneratedCampaignSave>(Destination, Mode);
	FGeneratedEntitySave* EnemyState = BadEntity->Entities.FindByPredicate([](const FGeneratedEntitySave& Entity) { return Entity.Type == 2; });
	if (!TestNotNull(TEXT("Recovery fixture has an enemy"), EnemyState)) { return false; }
	EnemyState->Id = 8999;
	if (!TestTrue(TEXT("Seal mismatched entity checkpoint"), BadEntity->Seal(Error) && BadEntity->Validate(Error))) { AddError(Error); return false; }
	Intent->DestinationChecksum = BadEntity->Checksum;
	if (!TestTrue(TEXT("Write mismatched entity fixture"), Intent->Seal(Error) && UGameplayStatics::SaveGameToSlot(Intent, Slot + TEXT(".EvacuationPending"), 0) && UGameplayStatics::SaveGameToSlot(BadEntity, UnverifiedSlot, 0))) { return false; }
	TestFalse(TEXT("Unrestorable saved entity is rejected"), Mode->CheckPendingEvacuationCandidate(true, Error));
	TestTrue(TEXT("Failed entity restoration cleans candidate and preserves live level"), Error.Contains(TEXT("Missing saved entity")) && CountOwnedLevels() == LevelsBeforeFailure && Mode->Builder->CurrentLevel == Level && Planted.IsValid() && Mode->IsEscapeArmed());
	Intent->DestinationChecksum = OriginalDestinationChecksum;
	if (!TestTrue(TEXT("Restore valid recovery fixture"), Intent->Seal(Error) && UGameplayStatics::SaveGameToSlot(Intent, Slot + TEXT(".EvacuationPending"), 0) && UGameplayStatics::SaveGameToSlot(Destination, UnverifiedSlot, 0))) { return false; }
	if (!TestTrue(TEXT("Replace only test previous checkpoint with destination"), UGameplayStatics::SaveGameToSlot(Destination, PreviousSlot, 0))) { return false; }
	TestTrue(TEXT("Inspect changed previous checkpoint"), AGeneratedCampaignGameMode::InspectPendingEvacuation(Slot, Inspection, Error));
	TestTrue(TEXT("Changed previous checkpoint cannot match intent"), !Inspection.PreviousMatches && Inspection.DestinationPresent && Inspection.DestinationMatches);
	TestFalse(TEXT("Changed previous checkpoint cannot be staged"), Mode->CheckPendingEvacuationCandidate(false, Error));
	if (!TestTrue(TEXT("Restore test previous checkpoint"), UGameplayStatics::SaveGameToSlot(Previous, PreviousSlot, 0))) { return false; }
	if (!TestTrue(TEXT("Replace only test destination with previous checkpoint"), UGameplayStatics::SaveGameToSlot(Previous, UnverifiedSlot, 0))) { return false; }
	TestTrue(TEXT("Inspect changed destination"), AGeneratedCampaignGameMode::InspectPendingEvacuation(Slot, Inspection, Error));
	TestTrue(TEXT("Changed destination cannot match intent"), Inspection.PreviousMatches && Inspection.DestinationPresent && !Inspection.DestinationMatches);
	TestFalse(TEXT("Changed destination cannot be staged"), Mode->CheckPendingEvacuationCandidate(true, Error));
	if (!TestTrue(TEXT("Remove unverified test-owned checkpoint"), UGameplayStatics::DeleteGameInSlot(UnverifiedSlot, 0))) { return false; }
	TestTrue(TEXT("Inspect missing destination"), AGeneratedCampaignGameMode::InspectPendingEvacuation(Slot, Inspection, Error));
	TestTrue(TEXT("Missing destination is distinguished"), Inspection.PreviousMatches && !Inspection.DestinationPresent && !Inspection.DestinationMatches);
	if (!TestTrue(TEXT("Remove test-owned intent marker"), UGameplayStatics::DeleteGameInSlot(Slot + TEXT(".EvacuationPending"), 0))) { return false; }
	bool ReplacedMarker = false;
	Mode->EvacuationAfterWriteForTest = [&]()
	{
		UGeneratedCampaignSave* Replacement = NewObject<UGeneratedCampaignSave>(); Replacement->Sequence = 42;
		ReplacedMarker = UGameplayStatics::SaveGameToSlot(Replacement, Slot + TEXT(".EvacuationPending"), 0);
	};
	TestFalse(TEXT("Changed evacuation marker prevents commit"), Mode->CompleteLossFreeEvacuation(Error));
	Mode->EvacuationAfterWriteForTest = nullptr;
	UGeneratedCampaignSave* Replaced = Cast<UGeneratedCampaignSave>(UGameplayStatics::LoadGameFromSlot(Slot + TEXT(".EvacuationPending"), 0));
	TestTrue(TEXT("Changed marker is preserved and live state is unchanged"), ReplacedMarker && Replaced && Replaced->Sequence == 42 && Error.Contains(TEXT("marker changed")) && Mode->Builder->CurrentLevel == Level && Planted.IsValid() && Mode->IsEscapeArmed() && Mode->SaveSequence == SequenceBeforePreparation && Mode->SaveChecksum == ChecksumBeforePreparation);
	if (!TestTrue(TEXT("Remove changed test-owned checkpoint"), UGameplayStatics::DeleteGameInSlot(UnverifiedSlot, 0)) ||
		!TestTrue(TEXT("Remove changed test-owned marker"), UGameplayStatics::DeleteGameInSlot(Slot + TEXT(".EvacuationPending"), 0))) { return false; }
	const float ControlledHealth = Droid->Health; Droid->Health = 0;
	TestFalse(TEXT("Disabled controlled droid cannot lead evacuation"), Mode->CheckDemolitionEvacuationReady(Error));
	TestFalse(TEXT("Stale readiness cannot prepare a candidate"), Mode->PrepareLossFreeEvacuation(PreparedLevel, PreparedCheckpoint, Error));
	TestTrue(TEXT("Rejected stale readiness preserves output and live state"), PreparedLevel == Level && !PreparedCheckpoint && Mode->SaveSequence == SequenceBeforePreparation && Mode->Builder->CurrentLevel == Level && Mode->IsEscapeArmed());
	Droid->Health = ControlledHealth;
	const float DisabledHealth = Mode->Squad[3]->Health; Mode->Squad[3]->Health = 0;
	TestTrue(TEXT("Disabled squadmate inside entrance counts as present"), Mode->CheckDemolitionEvacuationReady(Error));
	Mode->Squad[3]->Health = DisabledHealth;
	FActorSpawnParameters LiftSpawn; LiftSpawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ALevelLiftLink* TestLift = World->SpawnActor<ALevelLiftLink>(FVector::ZeroVector, FRotator::ZeroRotator, LiftSpawn);
	if (!TestNotNull(TEXT("Evacuation lift fixture"), TestLift)) { return false; }
	Level->GameplayActors.Add(TestLift); TestLift->Passenger = Mode->Squad[1];
	TestFalse(TEXT("Active lift passenger blocks evacuation"), Mode->CheckDemolitionEvacuationReady(Error));
	TestTrue(TEXT("Lift rejection is explicit"), Error.Contains(TEXT("lift transfers")));
	TestLift->Passenger = nullptr; FLevelLiftTicket Ticket; Ticket.Character = Mode->Squad[1]; TestLift->Waiting.Add(Ticket);
	TestFalse(TEXT("Queued lift passenger blocks evacuation"), Mode->CheckDemolitionEvacuationReady(Error));
	TestLift->Waiting.Empty(); Level->GameplayActors.Remove(TestLift); TestLift->Destroy();
	TestTrue(TEXT("Evacuation preflight recovers after lift clears"), Mode->CheckDemolitionEvacuationReady(Error));
	ALevelMechanism* TestPlatform = World->SpawnActor<ALevelMechanism>(FVector::ZeroVector, FRotator::ZeroRotator, LiftSpawn);
	if (!TestNotNull(TEXT("Evacuation platform fixture"), TestPlatform)) { return false; }
	TestPlatform->bLift = true; Level->Mechanisms.Add(TestPlatform); Mode->Squad[1]->SetBase(TestPlatform->Mesh);
	TestFalse(TEXT("Droid based on lift blocks evacuation"), Mode->CheckDemolitionEvacuationReady(Error));
	TestTrue(TEXT("Lift base rejection is explicit"), Error.Contains(TEXT("Leave the lift")));
	Mode->Squad[1]->SetBase(nullptr); Level->Mechanisms.Remove(TestPlatform); TestPlatform->Destroy();
	TestTrue(TEXT("Evacuation preflight recovers after leaving lift"), Mode->CheckDemolitionEvacuationReady(Error));
	Level->ProgressFlags = FlagsBeforeEvacuation;
	AGeneratedCampaignPlayer* EdgeDroid = Mode->Squad[1];
	const double Radius = EdgeDroid->GetCapsuleComponent()->GetScaledCapsuleRadius();
	const FVector Edge = Level->GetActorTransform().TransformPosition(FVector(EntranceRoom.Center) + FVector(EntranceRoom.HalfSize.X - Radius, 0, 90));
	EdgeDroid->SetActorLocation(Edge, false, nullptr, ETeleportType::TeleportPhysics);
	Mode->Squad[2]->SetActorLocation(Level->GetActorTransform().TransformPosition(FVector(Level->Layout.Rooms[3].Center) + FVector(0, 0, 90)), false, nullptr, ETeleportType::TeleportPhysics);
	const float PreviousHealth = Mode->Squad[3]->Health; Mode->Squad[3]->Health = 0;
	TestTrue(TEXT("Assess squad entrance presence"), Mode->AssessEntrancePresence(Present, Error));
	TestTrue(TEXT("Boundary includes fully contained and disabled droids only"), Present.Num() == 3 && Present.Contains(Mode->Squad[0]->DroidId) && Present.Contains(EdgeDroid->DroidId) && Present.Contains(Mode->Squad[3]->DroidId) && !Present.Contains(Mode->Squad[2]->DroidId));
	Level->ProgressFlags |= 8;
	TestFalse(TEXT("Outside squadmate blocks loss-free evacuation"), Mode->CheckDemolitionEvacuationReady(Error));
	TestTrue(TEXT("Outside squadmate explains rejection"), Error.Contains(TEXT("fully inside")));
	Level->ProgressFlags = FlagsBeforeEvacuation;
	EdgeDroid->SetActorLocation(Edge + FVector(1, 0, 0), false, nullptr, ETeleportType::TeleportPhysics);
	TestTrue(TEXT("Assess partially outside droid"), Mode->AssessEntrancePresence(Present, Error));
	TestTrue(TEXT("Straddling capsule is not fully within entrance"), Present.Num() == 2 && !Present.Contains(EdgeDroid->DroidId));
	const TArray<FGuid> PreviousPresence = Present;
	const FGuid PreviousId = Mode->Squad[2]->DroidId; Mode->Squad[2]->DroidId = Mode->Squad[0]->DroidId;
	TestFalse(TEXT("Duplicate droid identity rejects assessment"), Mode->AssessEntrancePresence(Present, Error));
	TestTrue(TEXT("Failed assessment preserves output and countdown"), !Error.IsEmpty() && Present == PreviousPresence && Mode->EscapeCountdown.GetRemaining() == 30 && Mode->IsEscapeArmed());
	Mode->Squad[2]->DroidId = PreviousId; Mode->Squad[3]->Health = PreviousHealth;
	for (AGeneratedCampaignPlayer* Member : Mode->Squad)
	{ Member->SetActorLocation(Level->GetActorTransform().TransformPosition(FVector(Level->Layout.Rooms[3].Center) + FVector(0, 0, 90)), false, nullptr, ETeleportType::TeleportPhysics); }
	TestTrue(TEXT("Assess when no droid is in the entrance"), Mode->AssessEntrancePresence(Present, Error));
	TestTrue(TEXT("Empty presence is a successful result"), Present.IsEmpty() && Error.IsEmpty());
	for (int32 Index = 0; Index < 4; ++Index) { Mode->Squad[Index]->SetActorTransform(BeforePresence[Index], false, nullptr, ETeleportType::TeleportPhysics); }
	AddExpectedError(TEXT("Cannot save while the explosive countdown"), EAutomationExpectedErrorFlags::Contains, 5);
	AddExpectedError(TEXT("Cannot advance while the explosive countdown"), EAutomationExpectedErrorFlags::Contains, 1);
	TestFalse(TEXT("Active checkpoint blocked while armed"), Mode->SaveCampaign());
	TestTrue(TEXT("Active checkpoint explains lock"), Mode->LastError.Contains(TEXT("Cannot save while the explosive countdown")));
	TestFalse(TEXT("Manual save blocked while armed"), Mode->SaveManualCampaign(5));
	TestTrue(TEXT("Manual save explains lock"), Mode->LastError.Contains(TEXT("Cannot save while the explosive countdown")));
	TestFalse(TEXT("Autosave blocked while armed"), Mode->SaveAutosave());
	TestTrue(TEXT("Autosave explains lock"), Mode->LastError.Contains(TEXT("Cannot save while the explosive countdown")));
	BrowserSlots->SetSelectedIndex(4); ClickBrowser(TEXT("Save selected")); ClickBrowser(TEXT("Save selected"));
	TestFalse(TEXT("Browser cannot save while armed"), UGameplayStatics::DoesSaveGameExist(Slot + TEXT(".Manual05.A"), 0));
	TestTrue(TEXT("Browser save explains lock"), Mode->LastError.Contains(TEXT("Cannot save while the explosive countdown")));
	Mode->Tick(0.f);
	TestEqual(TEXT("Zero elapsed game time leaves countdown unchanged"), Mode->EscapeCountdown.GetRemaining(), 30.0);
	Mode->Tick(1.25f);
	TestEqual(TEXT("Planted countdown advances with game time"), Mode->EscapeCountdown.GetRemaining(), 28.75);
	TestEqual(TEXT("HUD rounds remaining time up"), Mode->DemolitionCountdownText(), FString(TEXT("DETONATION IN 00:29 - REACH THE ENTRANCE")));
	TestEqual(TEXT("Autosave scheduler pauses during escape"), Mode->AutosaveElapsed, ElapsedBeforeEscape);
	TestEqual(TEXT("Blocked saves do not advance active sequence"), Mode->SaveSequence, SequenceBeforeEscape);
	TestFalse(TEXT("Cannot bypass escape with normal exit"), Mode->AdvanceBase());
	TestTrue(TEXT("Exit explains lock"), Mode->LastError.Contains(TEXT("Cannot advance while the explosive countdown")));
	TestTrue(TEXT("Capture expected entrance positions before expiry"), Mode->AssessEntrancePresence(Present, Error));
	Mode->Tick(28.75f);
	TestEqual(TEXT("Planted countdown reaches detonation at expiry"), Mode->EscapeCountdown.GetState(), EBaseEscapeCountdownState::Detonated);
	TestEqual(TEXT("Expired countdown clamps to zero"), Mode->EscapeCountdown.GetRemaining(), 0.0);
	TestEqual(TEXT("Detonated HUD requires recovery"), Mode->DemolitionCountdownText(), FString(TEXT("DETONATED - RESTORE CHECKPOINT (PROTOTYPE)")));
	TestFalse(TEXT("Detonated countdown cannot pass evacuation preflight"), Mode->CheckDemolitionEvacuationReady(Error));
	TestTrue(TEXT("Detonation freezes exact entrance identities and controlled state"), Mode->HasDetonationPresence && Mode->EntrancePresenceAtDetonation == Present && Mode->ControlledDroidAtDetonation == Droid->DroidId && Mode->ControlledHealthAtDetonation == Droid->Health);
	TArray<FGuid> ExpectedSquad;
	for (const AGeneratedCampaignPlayer* Member : Mode->Squad) { ExpectedSquad.Add(Member->DroidId); }
	TestTrue(TEXT("Detonation freezes every droid identity in squad order"), Mode->SquadAtDetonation == ExpectedSquad);
	TArray<FGuid> ExpectedOutside;
	for (const FGuid& Id : ExpectedSquad) { if (!Present.Contains(Id)) { ExpectedOutside.Add(Id); } }
	TestTrue(TEXT("Detonation assessment matches frozen identities"), Mode->DetonationAssessment.OutsideEntrance == ExpectedOutside && Mode->DetonationAssessment.ControlledRequiresRestore == (!Present.Contains(Droid->DroidId) || Droid->Health <= 0));
	const TArray<FGuid> Captured = Mode->EntrancePresenceAtDetonation;
	Mode->Squad[0]->SetActorLocation(Level->GetActorTransform().TransformPosition(FVector(Level->Layout.Rooms[3].Center) + FVector(0, 0, 90)), false, nullptr, ETeleportType::TeleportPhysics);
	const FGuid CapturedId = Mode->Squad[0]->DroidId; Mode->Squad[0]->DroidId = FGuid::NewGuid();
	TestTrue(TEXT("Later movement and identity changes cannot alter the snapshot"), Mode->EntrancePresenceAtDetonation == Captured && Mode->SquadAtDetonation == ExpectedSquad && Mode->DetonationAssessment.OutsideEntrance == ExpectedOutside);
	Mode->Squad[0]->DroidId = CapturedId;
	const bool RequiresRestore = Mode->DetonationAssessment.ControlledRequiresRestore;
	TestFalse(TEXT("Failed restore cannot unlock escape"), Mode->LoadManualCampaign(3));
	TestTrue(TEXT("Failed restore retains assessment and save lock"), !Mode->EscapeCountdown.CanSave() && Mode->HasDetonationPresence && Mode->DetonationAssessment.OutsideEntrance == ExpectedOutside && Mode->DetonationAssessment.ControlledRequiresRestore == RequiresRestore);
	Mode->EscapeCountdown = FBaseEscapeCountdown();
	if (!Mode->EscapeCountdown.Arm(30, Error)) { AddError(Error); return false; }
	const FGuid ValidId = Mode->Squad[2]->DroidId; Mode->Squad[2]->DroidId = Mode->Squad[1]->DroidId;
	AddExpectedError(TEXT("Cannot assess entrance at detonation"), EAutomationExpectedErrorFlags::Contains, 1);
	Mode->Tick(30.f);
	Mode->Squad[2]->DroidId = ValidId;
	TestTrue(TEXT("Invalid detonation assessment reports failure without a stale snapshot"), !Mode->HasDetonationPresence && Mode->SquadAtDetonation.IsEmpty() && Mode->EntrancePresenceAtDetonation.IsEmpty() && !Mode->ControlledDroidAtDetonation.IsValid() && Mode->DetonationAssessment.OutsideEntrance.IsEmpty() && !Mode->DetonationAssessment.ControlledRequiresRestore && Mode->EscapeCountdown.GetState() == EBaseEscapeCountdownState::Detonated);
	TestFalse(TEXT("Save remains blocked after detonation"), Mode->SaveCampaign());
	TestTrue(TEXT("Detonated save explains lock"), Mode->LastError.Contains(TEXT("Cannot save while the explosive countdown")));
	Mode->EscapeCountdown = FBaseEscapeCountdown();
	if (!Mode->EscapeCountdown.Arm(30, Error)) { AddError(Error); return false; }
	Mode->Tick(30.f);
	TestTrue(TEXT("Valid detonation restores the captured roster before checkpoint restore"), Mode->HasDetonationPresence && Mode->SquadAtDetonation == ExpectedSquad);
	BrowserSlots->SetSelectedIndex(0); ClickBrowser(TEXT("Restore selected"));
	TestEqual(TEXT("First restore click leaves live state intact"), Mode->Gold, OriginalGold + 7);
	ClickBrowser(TEXT("Restore selected"));
	TestTrue(TEXT("Verified restore clears escape lock"), Mode->EscapeCountdown.CanSave());
	TestTrue(TEXT("Verified restore clears planted charge and owned visual"), !Planted.IsValid() && !Mode->PlantedDemolitionActor.IsValid() && Mode->PlantedDemolitionCharge.ID.IsNone());
	TestTrue(TEXT("Verified restore clears detonation presence"), !Mode->HasDetonationPresence && Mode->SquadAtDetonation.IsEmpty() && Mode->EntrancePresenceAtDetonation.IsEmpty() && !Mode->ControlledDroidAtDetonation.IsValid() && Mode->DetonationAssessment.OutsideEntrance.IsEmpty() && !Mode->DetonationAssessment.ControlledRequiresRestore);
	TestFalse(TEXT("Restored campaign has no planted entrance assessment"), Mode->AssessEntrancePresence(Present, Error));
	TestTrue(TEXT("Restore removes demolition HUD"), Mode->DemolitionCountdownText().IsEmpty());
	TestEqual(TEXT("Confirmed browser restore uses latest manual generation"), Mode->Gold, OriginalGold);
	UGeneratedCampaignSave* ActiveA = Cast<UGeneratedCampaignSave>(UGameplayStatics::LoadGameFromSlot(Slot + TEXT(".A"), 0));
	UGeneratedCampaignSave* ActiveB = Cast<UGeneratedCampaignSave>(UGameplayStatics::LoadGameFromSlot(Slot + TEXT(".B"), 0));
	UGeneratedCampaignSave* Active = ActiveA && ActiveB ? (ActiveA->Sequence > ActiveB->Sequence ? ActiveA : ActiveB) : (ActiveA ? ActiveA : ActiveB);
	TestTrue(TEXT("Manual rollback persisted as latest valid active checkpoint"), Active && Active->Validate(Error) && Active->Gold == OriginalGold && UItemisationLibrary::SameItem(Active->Squad[3].Equipment[WeaponSlot], SavedPistolItem));
	if (TestEqual(TEXT("Restored squad count"), Mode->Squad.Num(), 4))
	{
		AGeneratedCampaignPlayer* RestoredDroid = Mode->Squad[3];
		RestoredDroid->RefreshArmourVisuals();
		TestTrue(TEXT("Restored equipped pistol retains identity and ammunition"), UItemisationLibrary::SameItem(RestoredDroid->Items->Equipment[WeaponSlot], SavedPistolItem));
		TestTrue(TEXT("Restored equipped pistol retains mapped mesh"), RestoredDroid->RolledWeaponVisual->GetSkeletalMeshAsset() == PistolMesh);
	}
	Level = Mode->Builder->CurrentLevel; Shop = nullptr; Enemy = nullptr; Chest = nullptr; Drops = 0; int32 Consumed = 0;
	TestEqual(TEXT("Restored campaign retains generator version"), Level->Layout.Recipe.GeneratorVersion, 2);
	TestEqual(TEXT("Restored campaign retains generator identity"), Level->Layout.Rooms[3].Role, ELevelRoomRole::Generator);
	for (AActor* Actor : Level->GameplayActors)
	{
		if (AGeneratedChest* Candidate = Cast<AGeneratedChest>(Actor); Candidate && Candidate->StableId == ChestId) { Chest = Candidate; }
		if (AGeneratedShopTerminal* Terminal = Cast<AGeneratedShopTerminal>(Actor)) { Shop = Terminal; }
		if (AGeneratedLevelEnemy* Candidate = Cast<AGeneratedLevelEnemy>(Actor); Candidate && Candidate->StableId == EnemyId) { Enemy = Candidate; }
		if (AGeneratedLevelLoot* Loot = Cast<AGeneratedLevelLoot>(Actor))
		{
			if (Loot->InventoryItem.Instance.Identity == Unclaimed.Instance.Identity && !Loot->bWasUsed)
			{ ++Drops; TestTrue(TEXT("Restored drop uses configured class"), Loot->GetClass() == Mode->LootClass); TestTrue(TEXT("Restored drop keeps exact item and mapped mesh"), UItemisationLibrary::SameItem(Loot->InventoryItem, Unclaimed) && Loot->StaticMesh->GetStaticMesh() == PistolPickup); }
			if (Loot->InventoryItem.Instance.Identity == DropId && Loot->bWasUsed) { ++Consumed; }
		}
	}
	if (!TestNotNull(TEXT("Restored shop"), Shop) || !TestNotNull(TEXT("Restored enemy"), Enemy) || !TestNotNull(TEXT("Restored chest"), Chest)) { return false; }
	TestEqual(TEXT("Chest loot identity restored"), Chest->ContainerInventoryComponent->Inventory[0].Instance.Identity, ChestLoot);
	TestEqual(TEXT("Wallet restored"), Mode->Gold, ExpectedGoldBeforeKill + Reward);
	TestEqual(TEXT("Dead enemy stays dead"), Enemy->Health, 0.f);
	TestEqual(TEXT("Unclaimed item restored once"), Drops, 1);
	TestEqual(TEXT("Collected death reward remains consumed"), Consumed, 1);
	TestTrue(TEXT("Buyback restored exact identity"), Shop->Stock.ContainsByPredicate([&](const FGeneratedShopEntry& Entry) { return Entry.Buyback && Entry.Item.Instance.Identity == Purchased && Entry.Price == Price / 2; }));
	World->Tick(LEVELTICK_All, 1.f / 60);
	if (UNavigationSystemV1* Navigation = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World)) { Navigation->Build(); }
	Mode->Tick(1.f / 60);
	if (!TestFalse(TEXT("Restored base ready for evacuation fixture"), Mode->IsLoading())) { return false; }
	Droid = Cast<AGeneratedCampaignPlayer>(PC->GetPawn()); Level = Mode->Builder->CurrentLevel;
	if (!TestNotNull(TEXT("Restored controlled droid"), Droid)) { return false; }
	int32 ChargeSlot = INDEX_NONE; bool FoundChargeSlot = false;
	Droid->Bag->GetEmptyInventorySpace(ChargeSlot, FoundChargeSlot);
	if (!TestTrue(TEXT("Prepare second exact charge"), FoundChargeSlot && Droid->Bag->SetInventoryItem(ChargeSlot, Charge))) { return false; }
	Droid->SetActorLocation(Level->GetActorTransform().TransformPosition(FVector(Level->Layout.Rooms[3].Center) + FVector(0, 0, 90)), false, nullptr, ETeleportType::TeleportPhysics);
	if (!TestTrue(TEXT("Plant second exact charge"), Mode->PlantDemolitionCharge(PC, Droid->DroidId, ChargeSlot, Charge.Instance.Identity, 30, Error))) { AddError(Error); return false; }
	TWeakObjectPtr<AActor> SecondCharge = Mode->PlantedDemolitionActor;
	Level->ProgressFlags |= 8;
	for (int32 Index = 0; Index < Mode->Squad.Num(); ++Index)
	{ Mode->Squad[Index]->SetActorLocation(Level->GetActorTransform().TransformPosition(FVector(Level->Layout.Rooms[0].Center) + FVector(Index * 100, 0, 90)), false, nullptr, ETeleportType::TeleportPhysics); }
	const int32 SequenceBeforeCommit = Mode->SaveSequence;
	const FGuid DroidBeforeCommit = Droid->DroidId;
	const F_InventoryItem WeaponBeforeCommit = Mode->Squad[3]->Items->Equipment[WeaponSlot];
	const int32 ControlledIndex = Mode->Squad.IndexOfByKey(Droid);
	if (!TestTrue(TEXT("Controlled droid belongs to evacuation squad"), ControlledIndex != INDEX_NONE)) { return false; }
	const int32 DisabledIndex = (ControlledIndex + 1) % Mode->Squad.Num();
	const FGuid DisabledId = Mode->Squad[DisabledIndex]->DroidId;
	Mode->Squad[DisabledIndex]->Health = 0;
	TWeakObjectPtr<AGeneratedLevel> OldLevel = Level;
	if (!TestTrue(TEXT("Complete loss-free evacuation transaction"), Mode->CompleteLossFreeEvacuation(Error))) { AddError(Error); return false; }
	TestTrue(TEXT("Successful evacuation commits next base and destroys old charge"), !OldLevel.IsValid() && !SecondCharge.IsValid() && Mode->Builder->CurrentLevel->Layout.Recipe.Base == 2 && Mode->IsLoading());
	TestTrue(TEXT("Evacuation clears escape state after verified checkpoint"), Mode->EscapeCountdown.CanSave() && !Mode->PlantedDemolitionActor.IsValid() && Mode->PlantedDemolitionCharge.ID.IsNone() && Mode->SaveSequence == SequenceBeforeCommit + 1);
	TestFalse(TEXT("Verified evacuation clears its intent marker"), UGameplayStatics::DoesSaveGameExist(Slot + TEXT(".EvacuationPending"), 0));
	const FString WrittenSlot = Slot + (Mode->SaveSequence % 2 ? TEXT(".A") : TEXT(".B"));
	UGeneratedCampaignSave* EvacuationSave = Cast<UGeneratedCampaignSave>(UGameplayStatics::LoadGameFromSlot(WrittenSlot, 0));
	TestTrue(TEXT("Committed evacuation checkpoint validates and retains exact squad"), EvacuationSave && EvacuationSave->Validate(Error) && EvacuationSave->Recipe.Base == 2 && EvacuationSave->Squad[EvacuationSave->ControlledSlot].DroidId == DroidBeforeCommit && UItemisationLibrary::SameItem(EvacuationSave->Squad[3].Equipment[WeaponSlot], WeaponBeforeCommit));
	TestTrue(TEXT("Evacuation checkpoint preserves disabled squadmate"), EvacuationSave && EvacuationSave->Squad.IsValidIndex(DisabledIndex) && EvacuationSave->Squad[DisabledIndex].DroidId == DisabledId && EvacuationSave->Squad[DisabledIndex].Health == 0);
	World->Tick(LEVELTICK_All, 1.f / 60);
	if (UNavigationSystemV1* Navigation = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World)) { Navigation->Build(); }
	Mode->Tick(1.f / 60);
	TestFalse(TEXT("Evacuation destination becomes ready"), Mode->IsLoading());
	TestTrue(TEXT("Evacuation restores controlled droid and exact equipment"), Cast<AGeneratedCampaignPlayer>(PC->GetPawn()) && Cast<AGeneratedCampaignPlayer>(PC->GetPawn())->DroidId == DroidBeforeCommit && UItemisationLibrary::SameItem(Mode->Squad[3]->Items->Equipment[WeaponSlot], WeaponBeforeCommit));
	TestTrue(TEXT("Evacuation restores disabled squadmate without rebuilding"), IsValid(Mode->Squad[DisabledIndex]) && Mode->Squad[DisabledIndex]->DroidId == DisabledId && Mode->Squad[DisabledIndex]->Health == 0);
	return !HasAnyErrors();
}
#endif
