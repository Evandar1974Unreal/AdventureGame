#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "GeneratedCampaign.h"
#include "GeneratedShop.h"
#include "GeneratedChest.h"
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
	AGeneratedCampaignController* PC = World->SpawnActor<AGeneratedCampaignController>(); PC->SetAsLocalPlayerController();
	World->BeginPlay();
	for (int32 I = 0; I < 3000 && Mode->IsLoading(); ++I) { World->Tick(LEVELTICK_All, 1.f / 60); FPlatformProcess::SleepNoStats(.001f); }
	if (!TestFalse(TEXT("Campaign ready"), Mode->IsLoading()) || !TestEqual(TEXT("Four droids"), Mode->Squad.Num(), 4)) { return false; }
	AGeneratedLevel* Level = Mode->Builder->CurrentLevel;
	AGeneratedShopTerminal* Shop = nullptr; AGeneratedLevelEnemy* Enemy = nullptr; AGeneratedChest* Chest = nullptr;
	for (AActor* Actor : Level->GameplayActors)
	{
		if (AGeneratedShopTerminal* Terminal = Cast<AGeneratedShopTerminal>(Actor)) { TestNull(TEXT("Only one shop"), Shop); Shop = Terminal; }
		if (!Enemy) { Enemy = Cast<AGeneratedLevelEnemy>(Actor); }
		if (!Chest) { Chest = Cast<AGeneratedChest>(Actor); }
	}
	if (!TestNotNull(TEXT("Shop present"), Shop) || !TestNotNull(TEXT("Enemy present"), Enemy) || !TestNotNull(TEXT("Chest present"), Chest)) { return false; }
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
	TestFalse(TEXT("Reward cannot be collected twice"), RewardDrop->OnActorUsed_Implementation(PC));
	F_InventoryItem Unclaimed;
	if (!FGeneratedEconomy::Roll(Level->Layout.Recipe, Mode->ItemCatalog, TEXT("unclaimed-test"), 0, Unclaimed, Error)) { AddError(Error); return false; }
	FActorSpawnParameters Spawn; Spawn.Owner = Level; Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AGeneratedLevelLoot* Other = World->SpawnActor<AGeneratedLevelLoot>(Droid->GetActorLocation(), FRotator::ZeroRotator, Spawn);
	if (!TestNotNull(TEXT("Unclaimed pickup fixture"), Other)) { return false; }
	Other->StableId = 9001; Other->InventoryItem = Unclaimed; Level->GameplayActors.Add(Other);
	if (!TestTrue(TEXT("Save loop checkpoint"), Mode->SaveCampaign())) { AddError(Mode->LastError); return false; }
	if (!TestTrue(TEXT("Reload loop checkpoint"), Mode->LoadCampaign())) { AddError(Mode->LastError); return false; }
	Level = Mode->Builder->CurrentLevel; Shop = nullptr; Enemy = nullptr; Chest = nullptr; Drops = 0; int32 Consumed = 0;
	for (AActor* Actor : Level->GameplayActors)
	{
		if (AGeneratedChest* Candidate = Cast<AGeneratedChest>(Actor); Candidate && Candidate->StableId == ChestId) { Chest = Candidate; }
		if (AGeneratedShopTerminal* Terminal = Cast<AGeneratedShopTerminal>(Actor)) { Shop = Terminal; }
		if (AGeneratedLevelEnemy* Candidate = Cast<AGeneratedLevelEnemy>(Actor); Candidate && Candidate->StableId == EnemyId) { Enemy = Candidate; }
		if (AGeneratedLevelLoot* Loot = Cast<AGeneratedLevelLoot>(Actor))
		{
			if (Loot->InventoryItem.Instance.Identity == Unclaimed.Instance.Identity && !Loot->bWasUsed) { ++Drops; }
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
