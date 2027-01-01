#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "GeneratedCampaign.h"
#include "CampaignItemPresentation.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Animation/AnimSequenceBase.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GeneratedShop.h"
#include "GeneratedChest.h"
#include "GeneratedChargingPoint.h"
#include "GeneratedLevel.h"
#include "LevelBuilder.h"
#include "LevelNavigation.h"
#include "BaseInventoryComponent.h"
#include "AI/NavigationSystemConfig.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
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
	FURL URL; URL.AddOption(*FString::Printf(TEXT("CampaignSlot=%s"), *Slot));
	ON_SCOPE_EXIT
	{
		UGameplayStatics::DeleteGameInSlot(Slot + TEXT(".A"), 0); UGameplayStatics::DeleteGameInSlot(Slot + TEXT(".B"), 0);
		World->EndPlay(EEndPlayReason::Quit); World->DestroyWorld(false); GEngine->DestroyWorldContext(World);
	};
	if (!TestTrue(TEXT("Install authoritative campaign mode"), World->SetGameMode(URL))) { return false; }
	World->InitializeActorsForPlay(URL);
	AGeneratedCampaignGameMode* Mode = World->GetAuthGameMode<AGeneratedCampaignGameMode>();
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
	for (int32 I = 0; I < 3000 && Mode->IsLoading(); ++I) { World->Tick(LEVELTICK_All, 1.f / 60); FPlatformProcess::SleepNoStats(.001f); }
	if (!TestFalse(TEXT("Campaign ready"), Mode->IsLoading()) || !TestEqual(TEXT("Four droids"), Mode->Squad.Num(), 4)) { return false; }
	for (const AGeneratedCampaignPlayer* Member : Mode->Squad) { TestTrue(TEXT("Every squad member uses configured droid class"), Member && Member->GetClass() == Mode->DefaultPawnClass); }
	AGeneratedLevel* Level = Mode->Builder->CurrentLevel;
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
	if (!TestTrue(TEXT("Save loop checkpoint"), Mode->SaveCampaign())) { AddError(Mode->LastError); return false; }
	if (!TestTrue(TEXT("Reload loop checkpoint"), Mode->LoadCampaign())) { AddError(Mode->LastError); return false; }
	if (TestEqual(TEXT("Restored squad count"), Mode->Squad.Num(), 4))
	{
		AGeneratedCampaignPlayer* RestoredDroid = Mode->Squad[3];
		RestoredDroid->RefreshArmourVisuals();
		TestTrue(TEXT("Restored equipped pistol retains identity and ammunition"), UItemisationLibrary::SameItem(RestoredDroid->Items->Equipment[WeaponSlot], SavedPistolItem));
		TestTrue(TEXT("Restored equipped pistol retains mapped mesh"), RestoredDroid->RolledWeaponVisual->GetSkeletalMeshAsset() == PistolMesh);
	}
	Level = Mode->Builder->CurrentLevel; Shop = nullptr; Enemy = nullptr; Chest = nullptr; Drops = 0; int32 Consumed = 0;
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
	return !HasAnyErrors();
}
#endif
