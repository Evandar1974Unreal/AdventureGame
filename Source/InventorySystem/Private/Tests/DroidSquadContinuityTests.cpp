#include "GeneratedCampaign.h"
#include "BaseInventoryComponent.h"
#include "DroidGuestProfile.h"
#include "GeneratedLevel.h"
#include "LevelBuilder.h"
#include "LevelNavigation.h"
#include "AI/NavigationSystemConfig.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/WorldSettings.h"
#include "HAL/PlatformProcess.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "NavigationSystem.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDroidContinuityTest, "Adventure.Squad.Continuity",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FDroidContinuityTest::RunTest(const FString& Parameters)
{
	UWorld::InitializationValues WorldSettings; WorldSettings.CreateNavigation(false);
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr, true, ERHIFeatureLevel::Num, &WorldSettings);
	GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
	UNavigationSystemConfig* Config = NewObject<UNavigationSystemConfig>(World->GetWorldSettings());
	Config->NavigationSystemClass = FSoftClassPath(ULevelNavigationSystem::StaticClass()); Config->DefaultAgentName = TEXT("GeneratedDroid");
	FNavigationSystem::AddNavigationSystemToWorld(*World, FNavigationSystemRunMode::GameMode, Config);
	World->InitializeActorsForPlay(FURL()); World->BeginPlay();
	World->GetWorldSettings()->NotifyBeginPlay(); World->GetWorldSettings()->NotifyMatchStarted();
	AGeneratedCampaignGameMode* Mode = World->SpawnActor<AGeneratedCampaignGameMode>();
	Mode->SaveSlot = TEXT("SquadContinuity_") + FGuid::NewGuid().ToString(EGuidFormats::Digits);
	ON_SCOPE_EXIT
	{
		UGameplayStatics::DeleteGameInSlot(Mode->SaveSlot + TEXT(".A"), 0);
		UGameplayStatics::DeleteGameInSlot(Mode->SaveSlot + TEXT(".B"), 0);
		World->EndPlay(EEndPlayReason::Quit); World->DestroyWorld(false); GEngine->DestroyWorldContext(World);
	};
	Mode->Catalog = ULevelModuleCatalog::CreatePrototype(Mode);
	Mode->ItemCatalog = UItemCatalog::CreateDefault(Mode);
	Mode->Builder = World->SpawnActor<ALevelBuilder>(); Mode->Builder->Catalog = Mode->Catalog;
	FString Error;
	if (!TestTrue(TEXT("Approve mission"), FLevelArchitect::ApproveMission(1, Mode->Settings, *Mode->Catalog, Mode->Approved, Error))) { AddError(Error); return false; }
	AGeneratedLevel* Level = Mode->Builder->BuildCandidate(Mode->Approved[0]);
	if (!TestNotNull(TEXT("Construct level"), Level) || !TestTrue(TEXT("Populate level"), Mode->Populate(Level))) { AddError(Mode->LastError); return false; }
	Mode->Builder->Commit(Level);
	AGeneratedCampaignController* PC = World->SpawnActor<AGeneratedCampaignController>();
	FActorSpawnParameters Spawn; Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	const FVector Entrance = Level->GetActorTransform().TransformPosition(FVector(Level->Layout.Rooms[0].Center) + FVector(0, 0, 90));
	AGeneratedCampaignPlayer* Leader = World->SpawnActor<AGeneratedCampaignPlayer>(Entrance, FRotator::ZeroRotator, Spawn);
	PC->SetAsLocalPlayerController(); PC->Possess(Leader);
	if (!TestTrue(TEXT("Create four persistent droids"), Mode->EnsureSquad(Leader, *Level))) { AddError(Mode->LastError); return false; }
	TArray<FGuid> Ids;
	for (int32 Slot = 0; Slot < 4; ++Slot)
	{
		AGeneratedCampaignPlayer* Droid = Mode->Squad[Slot]; Ids.Add(Droid->DroidId);
		Droid->Health = Slot == 3 ? 0 : 80 - Slot * 10;
		F_InventoryItem Item;
		if (!UItemisationLibrary::RollItem(Mode->ItemCatalog, TEXT("Internal.1"), 700 + Slot, 1, E_Quality::Q_Common, Item, Error)) { AddError(Error); return false; }
		Droid->Bag->Inventory[63] = Item;
	}
	if (!TestTrue(TEXT("Select third droid"), Mode->SwitchDroid(PC, 2)) || !TestTrue(TEXT("Save entire squad"), Mode->SaveCampaign())) { AddError(Mode->LastError); return false; }
	Mode->Squad[1]->Health = 1; Mode->Squad[1]->Bag->Inventory[63] = F_InventoryItem();
	Mode->SwitchDroid(PC, 0);
	if (!TestTrue(TEXT("Load squad checkpoint"), Mode->LoadCampaign())) { AddError(Mode->LastError); return false; }
	auto FinishLoading = [&]()
	{
		for (int32 I = 0; I < 3000 && Mode->IsLoading(); ++I)
		{
			World->Tick(LEVELTICK_All, 1.f / 60); Mode->Tick(1.f / 60); FPlatformProcess::SleepNoStats(.001f);
		}
		return TestFalse(TEXT("Navigation and squad restore ready"), Mode->IsLoading());
	};
	if (!FinishLoading()) { return false; }
	TestTrue(TEXT("Controlled slot restored"), PC->GetPawn() == Mode->Squad[2].Get());
	for (int32 Base = 1; Base <= 11; ++Base)
	{
		for (int32 Slot = 0; Slot < 4; ++Slot)
		{
			const AGeneratedCampaignPlayer* Droid = Mode->Squad[Slot];
			TestTrue(TEXT("Droid identity preserved"), Droid->DroidId == Ids[Slot]);
			TestEqual(TEXT("Per-droid health preserved"), Droid->Health, float(Slot == 3 ? 0 : 80 - Slot * 10));
			TestEqual(TEXT("Last bag slot retained"), Droid->Bag->Inventory[63].Instance.Seed, int64(700 + Slot));
		}
		for (AActor* Actor : Mode->Builder->CurrentLevel->GameplayActors)
		{
			AGeneratedLevelControl* Control = Cast<AGeneratedLevelControl>(Actor);
			if (Control && !Control->Mechanism && !Control->bWasUsed && Control->Placement.Kind != ELevelFeature::Exit)
			{ if (!TestTrue(TEXT("Progression control"), Control->OnActorUsed_Implementation(PC))) { return false; } }
		}
		if (!TestTrue(TEXT("Advance squad to next base"), Mode->AdvanceBase())) { AddError(Mode->LastError); return false; }
		if (!FinishLoading()) { return false; }
		TestEqual(TEXT("Base number"), Mode->Builder->CurrentLevel->Layout.Recipe.Base, Base == 11 ? 1 : Base + 1);
		TestEqual(TEXT("Mission rollover"), Mode->Builder->CurrentLevel->Layout.Recipe.Mission, Base == 11 ? 2 : 1);
	}
	UGeneratedCampaignSave* A = Cast<UGeneratedCampaignSave>(UGameplayStatics::LoadGameFromSlot(Mode->SaveSlot + TEXT(".A"), 0));
	UGeneratedCampaignSave* B = Cast<UGeneratedCampaignSave>(UGameplayStatics::LoadGameFromSlot(Mode->SaveSlot + TEXT(".B"), 0));
	UGeneratedCampaignSave* Latest = !A || (B && B->Sequence > A->Sequence) ? B : A;
	if (!TestNotNull(TEXT("Find latest owned checkpoint"), Latest) || !TestTrue(TEXT("Select slot to reserve"), Mode->SwitchDroid(PC, 0))) { return false; }
	FDroidGuestTransfer Reservation; Reservation.TransferId = FGuid::NewGuid(); Reservation.ProfileId = FGuid::NewGuid();
	Reservation.Slot = 0; Reservation.Parked = Latest->Squad[0]; Reservation.GuestDroidId = FGuid::NewGuid();
	AGeneratedCampaignPlayer* Guest = Mode->Squad[0]; Guest->DroidId = Reservation.GuestDroidId;
	Guest->Bag->Inventory.Empty(); Guest->Bag->Inventory.SetNum(64);
	Guest->Items->Equipment.Empty(); Guest->Items->Equipment.SetNum(int32(E_EquipmentSlot::ES_TotalCount)); Guest->Items->Energy = 0;
	TestTrue(TEXT("Replacement guest has its own physical power identities"), Guest->Items->InitializePower((int64(Guest->DroidId.A) << 16) ^ Guest->DroidId.D, 0, false));
	Mode->GuestTransfers.Add(Reservation);
	if (!TestTrue(TEXT("Save unresolved guest reservation"), Mode->SaveCampaign()) || !TestTrue(TEXT("Reload unresolved guest reservation"), Mode->LoadCampaign()))
	{ AddError(Mode->LastError); return false; }
	if (!FinishLoading()) { return false; }
	TestEqual(TEXT("Reservation remains after restore"), Mode->GuestTransfers.Num(), 1);
	TestTrue(TEXT("Restore does not control reserved guest"), PC->GetPawn() == Mode->Squad[1].Get());
	TestFalse(TEXT("Restored reservation rejects host claim"), Mode->SwitchDroid(PC, 0));
	FDroidReturnReceipt Receipt;
	if (!TestTrue(TEXT("Commit return before restoring parked droid"), Mode->ReturnGuest(PC, Reservation.TransferId, Receipt, Error))) { AddError(Error); return false; }
	TestEqual(TEXT("Parked droid restored"), Mode->Squad[0]->DroidId, Ids[0]);
	TestEqual(TEXT("Guest captured in receipt"), Receipt.Returned.DroidId, Reservation.GuestDroidId);
	FDroidReturnReceipt Retry;
	TestTrue(TEXT("Repeated return is idempotent"), Mode->ReturnGuest(PC, Reservation.TransferId, Retry, Error));
	TestEqual(TEXT("Repeated return does not add a receipt"), Mode->GuestReceipts.Num(), 1);
	UGeneratedDroidProfile* Profile = NewObject<UGeneratedDroidProfile>();
	Profile->ProfileId = FGuid::NewGuid(); Profile->ItemCatalogHash = Mode->ItemCatalog->Fingerprint();
	Profile->Droid.DroidId = FGuid::NewGuid(); Profile->Droid.Inventory.SetNum(64);
	Profile->Droid.Equipment.SetNum(int32(E_EquipmentSlot::ES_TotalCount)); Profile->Droid.Energy = 0;
	const FString ProfilePrefix = FString::Printf(TEXT("DroidGuest_%s_"), *Profile->ProfileId.ToString(EGuidFormats::Digits));
	const FString ProfileA = ProfilePrefix + TEXT("0"), ProfileB = ProfilePrefix + TEXT("1");
	if (UGameplayStatics::DoesSaveGameExist(ProfileA, 0) || UGameplayStatics::DoesSaveGameExist(ProfileB, 0))
	{ AddError(TEXT("Generated profile test slots already exist.")); return false; }
	ON_SCOPE_EXIT { UGameplayStatics::DeleteGameInSlot(ProfileA, 0); UGameplayStatics::DeleteGameInSlot(ProfileB, 0); };
	const FGuid Transfer = FGuid::NewGuid();
	if (!TestTrue(TEXT("Seal profile"), Profile->Seal(Error)) || !TestTrue(TEXT("Persist initial profile"), FDroidGuestProfileStore::Write(Profile, 0, FString(), Error))) { AddError(Error); return false; }
	const FString InitialChecksum = Profile->Checksum;
	if (!TestTrue(TEXT("Lock profile"), Profile->LockForTransfer(Transfer, Error)) || !TestTrue(TEXT("Persist lock before offer"), FDroidGuestProfileStore::Write(Profile, 1, InitialChecksum, Error))) { AddError(Error); return false; }
	TestFalse(TEXT("Unsent profile cannot be imported"), Mode->ImportGuest(PC, *Profile, 0, Error));
	const FString PreDispatchChecksum = Profile->Checksum;
	if (!TestTrue(TEXT("Fence dispatch"), Profile->PrepareDispatch(Error)) || !TestTrue(TEXT("Persist dispatch fence"), FDroidGuestProfileStore::Write(Profile, 2, PreDispatchChecksum, Error))) { AddError(Error); return false; }
	TestFalse(TEXT("Cannot import over controlled host droid"), Mode->ImportGuest(PC, *Profile, 1, Error));
	TestEqual(TEXT("Failed import leaves parked candidate unchanged"), Mode->Squad[0]->DroidId, Ids[0]);
	if (!TestTrue(TEXT("Commit guest import"), Mode->ImportGuest(PC, *Profile, 0, Error))) { AddError(Error); return false; }
	TestEqual(TEXT("Committed guest occupies slot"), Mode->Squad[0]->DroidId, Profile->Droid.DroidId);
	TestEqual(TEXT("Committed reservation parks exact host"), Mode->GuestTransfers[0].Parked.DroidId, Ids[0]);
	TestFalse(TEXT("Duplicate import rejected"), Mode->ImportGuest(PC, *Profile, 2, Error));
	if (!TestTrue(TEXT("Reload committed guest import"), Mode->LoadCampaign()) || !FinishLoading()) { AddError(Mode->LastError); return false; }
	TestEqual(TEXT("Guest identity survives checkpoint reload"), Mode->Squad[0]->DroidId, Profile->Droid.DroidId);
	if (!TestTrue(TEXT("Commit guest return"), Mode->ReturnGuest(PC, Transfer, Receipt, Error))) { AddError(Error); return false; }
	TestEqual(TEXT("Returned host is exact parked identity"), Mode->Squad[0]->DroidId, Ids[0]);
	TestEqual(TEXT("Returned guest has exact identity"), Receipt.Returned.DroidId, Profile->Droid.DroidId);
	UGeneratedDroidProfile* Locked = nullptr;
	if (!TestTrue(TEXT("Reload locked profile before receipt"), FDroidGuestProfileStore::Load(Profile->ProfileId, Locked, Error)) || !TestNotNull(TEXT("Locked profile exists"), Locked)) { AddError(Error); return false; }
	const FString LockedChecksum = Locked->Checksum;
	if (!TestTrue(TEXT("Apply return receipt"), Locked->ApplyReturn(Receipt, Error)) || !TestTrue(TEXT("Persist returned profile"), FDroidGuestProfileStore::Write(Locked, 3, LockedChecksum, Error))) { AddError(Error); return false; }
	UGeneratedDroidProfile* ReturnedProfile = nullptr;
	if (!TestTrue(TEXT("Reload returned profile"), FDroidGuestProfileStore::Load(Profile->ProfileId, ReturnedProfile, Error)) || !TestNotNull(TEXT("Returned profile exists"), ReturnedProfile)) { AddError(Error); return false; }
	TestFalse(TEXT("Returned profile lock cleared durably"), ReturnedProfile->PendingTransfer.IsValid());
	TestTrue(TEXT("Profile ignores receipt replay"), ReturnedProfile->ApplyReturn(Receipt, Error));
	TestEqual(TEXT("Receipt replay does not advance local generation"), ReturnedProfile->Sequence, 4);
	if (!TestTrue(TEXT("Reload committed return"), Mode->LoadCampaign()) || !FinishLoading()) { AddError(Mode->LastError); return false; }
	TestEqual(TEXT("Parked host restore persists"), Mode->Squad[0]->DroidId, Ids[0]);
	TestTrue(TEXT("Receipt retry survives reload"), Mode->ReturnGuest(PC, Transfer, Retry, Error));
	TestEqual(TEXT("Receipt retry does not duplicate entries"), Mode->GuestReceipts.Num(), 2);

	if (!TestTrue(TEXT("Commit campaign identity"), Mode->EnsureCampaignIdentity(Error))) { AddError(Error); return false; }
	const FGuid BoundId = Mode->CampaignId;
	UGeneratedDroidProfile* Bound = NewObject<UGeneratedDroidProfile>();
	Bound->ProfileId = FGuid::NewGuid(); Bound->ItemCatalogHash = Mode->ItemCatalog->Fingerprint();
	Bound->Droid.DroidId = FGuid::NewGuid(); Bound->Droid.Inventory.SetNum(64);
	Bound->Droid.Equipment.SetNum(int32(E_EquipmentSlot::ES_TotalCount)); Bound->Droid.Energy = 0;
	const FString BoundPrefix = FString::Printf(TEXT("DroidGuest_%s_"), *Bound->ProfileId.ToString(EGuidFormats::Digits));
	const FString BoundA = BoundPrefix + TEXT("0"), BoundB = BoundPrefix + TEXT("1");
	if (UGameplayStatics::DoesSaveGameExist(BoundA, 0) || UGameplayStatics::DoesSaveGameExist(BoundB, 0)) { AddError(TEXT("Bound test profile slots already exist.")); return false; }
	ON_SCOPE_EXIT { UGameplayStatics::DeleteGameInSlot(BoundA, 0); UGameplayStatics::DeleteGameInSlot(BoundB, 0); };
	if (!UItemisationLibrary::RollItem(Mode->ItemCatalog, TEXT("Weapon.Pistol"), 998733, 6, E_Quality::Q_Common, Bound->Droid.Inventory[63], Error) ||
		!Bound->Seal(Error) || !FDroidGuestProfileStore::Write(Bound, 0, FString(), Error)) { AddError(Error); return false; }
	const FGuid BoundItem = Bound->Droid.Inventory[63].Instance.Identity;
	const FGuid BoundTransfer = FGuid::NewGuid(); FString Previous = Bound->Checksum;
	if (!Bound->LockForTransfer(BoundTransfer, Error) || !FDroidGuestProfileStore::Write(Bound, 1, Previous, Error)) { AddError(Error); return false; }
	Previous = Bound->Checksum;
	if (!Bound->PrepareBoundDispatch(BoundId, Error) || !FDroidGuestProfileStore::Write(Bound, 2, Previous, Error)) { AddError(Error); return false; }
	UGeneratedDroidProfile* OtherCampaign = DuplicateObject<UGeneratedDroidProfile>(Bound, GetTransientPackage());
	OtherCampaign->BoundCampaignId = FGuid::NewGuid(); OtherCampaign->Seal(Error);
	FDroidCancellationReceipt Cancelled;
	TestFalse(TEXT("Wrong campaign cannot cancel"), Mode->CancelGuestTransfer(PC, *OtherCampaign, Cancelled, Error));
	AGeneratedCampaignController* NotHost = World->SpawnActor<AGeneratedCampaignController>();
	TestFalse(TEXT("Non-host cannot cancel"), Mode->CancelGuestTransfer(NotHost, *Bound, Cancelled, Error));
	NotHost->Destroy();
	if (!TestTrue(TEXT("Commit cancellation before releasing profile"), Mode->CancelGuestTransfer(PC, *Bound, Cancelled, Error))) { AddError(Error); return false; }
	TestEqual(TEXT("Cancellation leaves host droid intact"), Mode->Squad[0]->DroidId, Ids[0]);
	TestFalse(TEXT("Late initial offer loses cancellation race"), Mode->ImportGuest(PC, *Bound, 0, Error));
	FDroidCancellationReceipt CancelRetry;
	TestTrue(TEXT("Cancellation retry is idempotent"), Mode->CancelGuestTransfer(PC, *Bound, CancelRetry, Error));
	TestEqual(TEXT("One cancellation journal entry"), Mode->GuestCancellations.Num(), 1);
	if (!TestTrue(TEXT("Reload committed cancellation"), Mode->LoadCampaign()) || !FinishLoading()) { AddError(Mode->LastError); return false; }
	TestEqual(TEXT("Campaign binding survives reload"), Mode->CampaignId, BoundId);
	TestEqual(TEXT("Cancellation survives reload"), Mode->GuestCancellations.Num(), 1);
	TestFalse(TEXT("Cancelled transfer stays blocked after reload"), Mode->ImportGuest(PC, *Bound, 0, Error));
	TestTrue(TEXT("Cancellation retry survives reload"), Mode->CancelGuestTransfer(PC, *Bound, CancelRetry, Error));
	AGeneratedCampaignGameMode* Fresh = World->SpawnActor<AGeneratedCampaignGameMode>();
	Fresh->SaveSlot = Mode->SaveSlot; Fresh->Catalog = Mode->Catalog; Fresh->ItemCatalog = Mode->ItemCatalog;
	Fresh->Builder = World->SpawnActor<ALevelBuilder>(); Fresh->Builder->Catalog = Fresh->Catalog; Fresh->Squad = Mode->Squad;
	if (!TestTrue(TEXT("Fresh host instance loads checkpoint"), Fresh->LoadCampaign())) { AddError(Fresh->LastError); return false; }
	for (int32 I = 0; I < 3000 && Fresh->IsLoading(); ++I)
	{ World->Tick(LEVELTICK_All, 1.f / 60); Fresh->Tick(1.f / 60); FPlatformProcess::SleepNoStats(.001f); }
	if (!TestFalse(TEXT("Fresh host completes restore"), Fresh->IsLoading())) { return false; }
	TestEqual(TEXT("Fresh host restores campaign binding"), Fresh->CampaignId, BoundId);
	TestEqual(TEXT("Fresh host restores cancellation"), Fresh->GuestCancellations.Num(), 1);
	TestFalse(TEXT("Fresh host rejects cancelled import"), Fresh->ImportGuest(PC, *Bound, 0, Error));
	TestTrue(TEXT("Fresh host replays cancellation"), Fresh->CancelGuestTransfer(PC, *Bound, CancelRetry, Error));
	Fresh->Builder->ClearGeneratedLevel(); Fresh->Builder->Destroy(); Fresh->Destroy();
	UGeneratedDroidProfile* BoundDisk = nullptr;
	if (!FDroidGuestProfileStore::Load(Bound->ProfileId, BoundDisk, Error) || !BoundDisk) { AddError(Error); return false; }
	FDroidCancellationReceipt Wrong = Cancelled; Wrong.CampaignId = FGuid::NewGuid();
	TestFalse(TEXT("Foreign campaign receipt cannot unlock"), BoundDisk->ApplyCancellation(Wrong, Error));
	Wrong = Cancelled; Wrong.DroidId = FGuid::NewGuid();
	TestFalse(TEXT("Wrong droid receipt cannot unlock"), BoundDisk->ApplyCancellation(Wrong, Error));
	Previous = BoundDisk->Checksum;
	if (!TestTrue(TEXT("Apply durable cancellation"), BoundDisk->ApplyCancellation(Cancelled, Error)) ||
		!TestTrue(TEXT("Persist cancellation locally"), FDroidGuestProfileStore::Write(BoundDisk, 3, Previous, Error))) { AddError(Error); return false; }
	UGeneratedDroidProfile* Recovered = nullptr;
	if (!FDroidGuestProfileStore::Load(Bound->ProfileId, Recovered, Error) || !Recovered) { AddError(Error); return false; }
	TestFalse(TEXT("Cancellation unlocks only after local write"), Recovered->PendingTransfer.IsValid());
	TestEqual(TEXT("Cancellation preserves exact item"), Recovered->Droid.Inventory[63].Instance.Identity, BoundItem);
	TestTrue(TEXT("Cancellation replay is idempotent"), Recovered->ApplyCancellation(Cancelled, Error));
	TestEqual(TEXT("Replay does not advance generation"), Recovered->Sequence, 4);
	TestFalse(TEXT("Stale profile cannot overwrite cancelled generation"), FDroidGuestProfileStore::Write(BoundDisk, 3, Previous, Error));

	UGeneratedDroidProfile* Imported = NewObject<UGeneratedDroidProfile>();
	Imported->ProfileId = FGuid::NewGuid(); Imported->ItemCatalogHash = Mode->ItemCatalog->Fingerprint();
	Imported->Droid.DroidId = FGuid::NewGuid(); Imported->Droid.Inventory.SetNum(64);
	Imported->Droid.Equipment.SetNum(int32(E_EquipmentSlot::ES_TotalCount)); Imported->Droid.Energy = 0;
	if (!Imported->Seal(Error) || !Imported->LockForTransfer(FGuid::NewGuid(), Error) || !Imported->PrepareBoundDispatch(BoundId, Error)) { AddError(Error); return false; }
	if (!TestTrue(TEXT("Import wins race against cancellation"), Mode->ImportGuest(PC, *Imported, 0, Error))) { AddError(Error); return false; }
	TestFalse(TEXT("Cannot cancel committed import"), Mode->CancelGuestTransfer(PC, *Imported, CancelRetry, Error));
	if (!TestTrue(TEXT("Reload committed bound import"), Mode->LoadCampaign()) || !FinishLoading()) { AddError(Mode->LastError); return false; }
	TestFalse(TEXT("Import remains uncancellable after restart"), Mode->CancelGuestTransfer(PC, *Imported, CancelRetry, Error));
	if (!TestTrue(TEXT("Return bound imported guest"), Mode->ReturnGuest(PC, Imported->PendingTransfer, Receipt, Error))) { AddError(Error); return false; }
	TestEqual(TEXT("Bound return identifies campaign"), Receipt.CampaignId, BoundId);
	TestFalse(TEXT("Returned transfer cannot be cancelled"), Mode->CancelGuestTransfer(PC, *Imported, CancelRetry, Error));
	TestTrue(TEXT("Bound return unlocks matching profile"), Imported->ApplyReturn(Receipt, Error));
	TestEqual(TEXT("Host restored after bound return"), Mode->Squad[0]->DroidId, Ids[0]);

	UGeneratedDroidProfile* Second = NewObject<UGeneratedDroidProfile>();
	Second->ProfileId = FGuid::NewGuid(); Second->ItemCatalogHash = Mode->ItemCatalog->Fingerprint();
	Second->Droid.DroidId = FGuid::NewGuid(); Second->Droid.Inventory.SetNum(64);
	Second->Droid.Equipment.SetNum(int32(E_EquipmentSlot::ES_TotalCount)); Second->Droid.Energy = 0;
	if (!Second->Seal(Error) || !Second->LockForTransfer(FGuid::NewGuid(), Error) || !Second->PrepareBoundDispatch(BoundId, Error)) { AddError(Error); return false; }
	A = Cast<UGeneratedCampaignSave>(UGameplayStatics::LoadGameFromSlot(Mode->SaveSlot + TEXT(".A"), 0));
	B = Cast<UGeneratedCampaignSave>(UGameplayStatics::LoadGameFromSlot(Mode->SaveSlot + TEXT(".B"), 0));
	Latest = !A || (B && B->Sequence > A->Sequence) ? B : A;
	if (!TestNotNull(TEXT("Find latest committed return"), Latest)) { return false; }
	const FString NextSlot = Mode->SaveSlot + ((Latest->Sequence + 1) % 2 ? TEXT(".A") : TEXT(".B"));
	if (!TestTrue(TEXT("Write incompatible test-owned older slot"), UGameplayStatics::SaveGameToSlot(NewObject<UGeneratedCampaignSave>(), NextSlot, 0))) { return false; }
	TestFalse(TEXT("Cancellation rejects a checkpoint write conflict"), Mode->CancelGuestTransfer(PC, *Second, CancelRetry, Error));
	TestFalse(TEXT("Conflicting checkpoint cannot reissue tombstone"), Mode->CancelGuestTransfer(PC, *Bound, CancelRetry, Error));
	TestFalse(TEXT("Conflicting checkpoint cannot reissue return"), Mode->ReturnGuest(PC, Receipt.TransferId, Retry, Error));
	TestFalse(TEXT("Conflicting checkpoint cannot reissue identity"), Mode->EnsureCampaignIdentity(Error));
	TestEqual(TEXT("Failed cancellation cannot add tombstone"), Mode->GuestCancellations.Num(), 1);
	TestFalse(TEXT("Import rejects a checkpoint write conflict"), Mode->ImportGuest(PC, *Second, 0, Error));
	TestEqual(TEXT("Failed checkpoint leaves live host untouched"), Mode->Squad[0]->DroidId, Ids[0]);
	TestEqual(TEXT("Failed checkpoint leaves reservations untouched"), Mode->GuestTransfers.Num(), 0);
	TestTrue(TEXT("Failed checkpoint retains locked profile"), Second->PendingTransfer.IsValid());
	UGeneratedCampaignSave* Older = Latest == A ? B : A;
	if (!TestNotNull(TEXT("Find prior test-owned checkpoint"), Older) ||
		!TestTrue(TEXT("Restore prior test-owned checkpoint"), UGameplayStatics::SaveGameToSlot(Older, NextSlot, 0))) { return false; }
	const FString LatestSlot = Mode->SaveSlot + (Latest->Sequence % 2 ? TEXT(".A") : TEXT(".B"));
	if (!TestTrue(TEXT("Remove latest test-owned checkpoint"), UGameplayStatics::DeleteGameInSlot(LatestSlot, 0))) { return false; }
	TestFalse(TEXT("Missing latest checkpoint cannot reissue cancellation"), Mode->CancelGuestTransfer(PC, *Bound, CancelRetry, Error));
	TestFalse(TEXT("Missing latest checkpoint cannot commit import"), Mode->ImportGuest(PC, *Second, 0, Error));
	if (!TestTrue(TEXT("Restore latest test-owned checkpoint"), UGameplayStatics::SaveGameToSlot(Latest, LatestSlot, 0))) { return false; }
	const FGuid OriginalDroid = Mode->Squad[0]->DroidId;
	const FGuid OriginalItem = Mode->Squad[0]->Bag->Inventory[63].Instance.Identity;
	const FGuid OriginalWeapon = Mode->Squad[0]->Items->Equipment[int32(E_EquipmentSlot::ES_Weapon)].Instance.Identity;
	FGuid InterruptedId;
	ON_SCOPE_EXIT
	{
		if (InterruptedId.IsValid())
		{
			const FString Prefix = FString::Printf(TEXT("DroidGuest_%s_"), *InterruptedId.ToString(EGuidFormats::Digits));
			UGameplayStatics::DeleteGameInSlot(Prefix + TEXT("0"), 0); UGameplayStatics::DeleteGameInSlot(Prefix + TEXT("1"), 0);
		}
	};
	bool InjectedConflict = false;
	Mode->ExportAfterStagingForTest = [&]() { InjectedConflict = UGameplayStatics::SaveGameToSlot(NewObject<UGeneratedCampaignSave>(), NextSlot, 0); };
	TestFalse(TEXT("Export rejects conflict after staging"), Mode->ExportSquadMember(PC, 0, InterruptedId, Error));
	Mode->ExportAfterStagingForTest = nullptr;
	if (!TestTrue(TEXT("Injected export checkpoint conflict"), InjectedConflict) || !TestTrue(TEXT("Restore test-owned slot after conflict"), UGameplayStatics::SaveGameToSlot(Older, NextSlot, 0))) { return false; }
	TestTrue(TEXT("Failed export reports staged identity"), InterruptedId.IsValid());
	UGeneratedDroidProfile* StillLocked = nullptr;
	if (!TestTrue(TEXT("Read interrupted export lock"), FDroidGuestProfileStore::Load(InterruptedId, StillLocked, Error)) || !StillLocked) { AddError(Error); return false; }
	TestEqual(TEXT("Uncommitted profile remains staged"), StillLocked->Version, 4);
	const FGuid InterruptedTransfer = StillLocked->PendingTransfer;
	Mode->CampaignId = FGuid::NewGuid();
	TestFalse(TEXT("Wrong campaign cannot reconcile export"), Mode->RecoverSquadExport(PC, InterruptedId, Error));
	Mode->CampaignId = BoundId;
	Mode->ExportAfterRetirementCommitForTest = []() { return false; };
	TestFalse(TEXT("Simulate interruption after retirement checkpoint"), Mode->RecoverSquadExport(PC, InterruptedId, Error));
	Mode->ExportAfterRetirementCommitForTest = nullptr;
	TestTrue(TEXT("Retirement tombstone committed"), Mode->GuestCancellations.ContainsByPredicate([&](const FDroidCancellationReceipt& Entry) { return Entry.TransferId == InterruptedTransfer && Entry.ProfileId == InterruptedId && Entry.DroidId == OriginalDroid; }));
	if (!TestTrue(TEXT("Reload retirement checkpoint"), Mode->LoadCampaign()) || !FinishLoading()) { AddError(Mode->LastError); return false; }
	TestEqual(TEXT("Uncommitted export preserves original droid after reload"), Mode->Squad[0]->DroidId, OriginalDroid);
	TestEqual(TEXT("Original item remains in campaign"), Mode->Squad[0]->Bag->Inventory[63].Instance.Identity, OriginalItem);
	if (!TestTrue(TEXT("Finish retirement after restart"), Mode->RecoverSquadExport(PC, InterruptedId, Error))) { AddError(Error); return false; }
	if (!TestTrue(TEXT("Read retired export"), FDroidGuestProfileStore::Load(InterruptedId, StillLocked, Error)) || !StillLocked) { AddError(Error); return false; }
	TestEqual(TEXT("Uncommitted copy is permanently retired"), StillLocked->Version, 5);
	TestTrue(TEXT("Retired copy remains locked"), StillLocked->PendingTransfer.IsValid());
	TestFalse(TEXT("Retired copy cannot import"), Mode->ImportGuest(PC, *StillLocked, 0, Error));
	FDroidReturnReceipt RetiredReturn; RetiredReturn.ProfileId = InterruptedId; RetiredReturn.TransferId = InterruptedTransfer; RetiredReturn.CampaignId = BoundId; RetiredReturn.Returned = StillLocked->Droid;
	TestFalse(TEXT("Retired copy cannot accept return"), StillLocked->ApplyReturn(RetiredReturn, Error));
	TestFalse(TEXT("Retired copy cannot be newly locked"), StillLocked->LockForTransfer(FGuid::NewGuid(), Error));
	TestTrue(TEXT("Retirement retry is idempotent"), Mode->RecoverSquadExport(PC, InterruptedId, Error));
	FGuid RacingId;
	ON_SCOPE_EXIT
	{
		if (RacingId.IsValid())
		{
			const FString Prefix = FString::Printf(TEXT("DroidGuest_%s_"), *RacingId.ToString(EGuidFormats::Digits));
			UGameplayStatics::DeleteGameInSlot(Prefix + TEXT("0"), 0); UGameplayStatics::DeleteGameInSlot(Prefix + TEXT("1"), 0);
		}
	};
	bool RaceRetired = false;
	Mode->ExportAfterStagingForTest = [&]() { FString RaceError; RaceRetired = Mode->RecoverSquadExport(PC, RacingId, RaceError); };
	TestFalse(TEXT("In-flight export cannot overwrite retirement"), Mode->ExportSquadMember(PC, 0, RacingId, Error));
	Mode->ExportAfterStagingForTest = nullptr;
	TestTrue(TEXT("In-flight retirement committed"), RaceRetired);
	TestEqual(TEXT("Fenced export leaves original active"), Mode->Squad[0]->DroidId, OriginalDroid);
	UGeneratedDroidProfile* Racing = nullptr;
	TestTrue(TEXT("Read retired race profile"), FDroidGuestProfileStore::Load(RacingId, Racing, Error));
	TestTrue(TEXT("Race profile remains retired"), Racing && Racing->Version == 5);
	FGuid ExportId;
	ON_SCOPE_EXIT
	{
		if (ExportId.IsValid())
		{
			const FString Prefix = FString::Printf(TEXT("DroidGuest_%s_"), *ExportId.ToString(EGuidFormats::Digits));
			UGameplayStatics::DeleteGameInSlot(Prefix + TEXT("0"), 0); UGameplayStatics::DeleteGameInSlot(Prefix + TEXT("1"), 0);
		}
	};
	if (!TestTrue(TEXT("Export unpossessed member"), Mode->ExportSquadMember(PC, 0, ExportId, Error))) { AddError(Error); return false; }
	TestNotEqual(TEXT("Campaign slot is replaced"), Mode->Squad[0]->DroidId, OriginalDroid);
	UGeneratedDroidProfile* Exported = nullptr;
	if (!TestTrue(TEXT("Load verified export"), FDroidGuestProfileStore::Load(ExportId, Exported, Error)) || !TestNotNull(TEXT("Export profile exists"), Exported)) { AddError(Error); return false; }
	TestEqual(TEXT("Export retains exact droid"), Exported->Droid.DroidId, OriginalDroid);
	TestEqual(TEXT("Export retains last bag item"), Exported->Droid.Inventory[63].Instance.Identity, OriginalItem);
	TestEqual(TEXT("Export retains exact weapon"), Exported->Droid.Equipment[int32(E_EquipmentSlot::ES_Weapon)].Instance.Identity, OriginalWeapon);
	TestFalse(TEXT("Completed export is unlocked"), Exported->PendingTransfer.IsValid());
	const FString ExportPrefix = FString::Printf(TEXT("DroidGuest_%s_"), *ExportId.ToString(EGuidFormats::Digits));
	if (!TestTrue(TEXT("Simulate interruption before export release"), UGameplayStatics::DeleteGameInSlot(ExportPrefix + TEXT("1"), 0))) { return false; }
	UGeneratedDroidProfile* Staged = nullptr;
	if (!TestTrue(TEXT("Reload staged profile"), FDroidGuestProfileStore::Load(ExportId, Staged, Error)) || !TestNotNull(TEXT("Staged profile exists"), Staged)) { AddError(Error); return false; }
	TestEqual(TEXT("Interrupted profile remains export-locked"), Staged->Version, 4);
	FDroidReturnReceipt Forged; Forged.ProfileId = ExportId; Forged.TransferId = Staged->PendingTransfer; Forged.CampaignId = BoundId; Forged.Returned = Staged->Droid;
	TestFalse(TEXT("Network return cannot unlock local export"), Staged->ApplyReturn(Forged, Error));
	TestFalse(TEXT("Staged export cannot be imported"), Mode->ImportGuest(PC, *Staged, 0, Error));
	if (!TestTrue(TEXT("Reload export checkpoint"), Mode->LoadCampaign()) || !FinishLoading()) { AddError(Mode->LastError); return false; }
	TestNotEqual(TEXT("Replacement survives reload"), Mode->Squad[0]->DroidId, OriginalDroid);
	if (!TestTrue(TEXT("Recover export from committed receipt"), Mode->RecoverSquadExport(PC, ExportId, Error))) { AddError(Error); return false; }
	if (!TestTrue(TEXT("Read recovered export"), FDroidGuestProfileStore::Load(ExportId, Exported, Error)) || !Exported) { AddError(Error); return false; }
	TestFalse(TEXT("Recovered profile unlocked"), Exported->PendingTransfer.IsValid());
	TestEqual(TEXT("Recovery retains exact bag item"), Exported->Droid.Inventory[63].Instance.Identity, OriginalItem);
	TestFalse(TEXT("Completed export cannot be reissued"), Mode->RecoverSquadExport(PC, ExportId, Error));
	return true;
}
#endif
