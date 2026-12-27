#include "GeneratedCampaign.h"
#include "BaseInventoryComponent.h"
#include "DroidGuestProfile.h"
#include "DroidInstructions.h"
#include "GeneratedLevel.h"
#include "LevelBuilder.h"
#include "LevelNavigation.h"
#include "AI/NavigationSystemConfig.h"
#include "Components/CapsuleComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/WorldSettings.h"
#include "HAL/PlatformProcess.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "NavigationSystem.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDroidAIExecutionTest, "Adventure.Squad.InstructionExecution",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FDroidAIExecutionTest::RunTest(const FString& Parameters)
{
	UWorld::InitializationValues Settings; Settings.CreateNavigation(false);
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr, true, ERHIFeatureLevel::Num, &Settings);
	GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
	UGameInstance* Instance = NewObject<UGameInstance>(GEngine); World->SetGameInstance(Instance);
	World->GetWorldSettings()->DefaultGameMode = AGeneratedCampaignGameMode::StaticClass();
	UNavigationSystemConfig* Config = NewObject<UNavigationSystemConfig>(World->GetWorldSettings());
	Config->NavigationSystemClass = FSoftClassPath(ULevelNavigationSystem::StaticClass()); Config->DefaultAgentName = TEXT("GeneratedDroid");
	FNavigationSystem::AddNavigationSystemToWorld(*World, FNavigationSystemRunMode::GameMode, Config);
	const FString Slot = TEXT("SquadAI_") + FGuid::NewGuid().ToString(EGuidFormats::Digits);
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
	for (int32 I = 0; I < 3000 && Mode->IsLoading(); ++I)
	{ World->Tick(LEVELTICK_All, 1.f / 60); FPlatformProcess::SleepNoStats(.001f); }
	if (!TestFalse(TEXT("Campaign navigation ready"), Mode->IsLoading()) || !TestEqual(TEXT("Four spawned droids"), Mode->Squad.Num(), 4)) { return false; }
	AGeneratedCampaignPlayer* Droid = Mode->Squad[1];
	const FVector Center = Mode->Builder->CurrentLevel->GetActorTransform().TransformPosition(FVector(Mode->Builder->CurrentLevel->Layout.Rooms[0].Center) + FVector(0, 0, 90));
	Droid->SetActorLocation(Center + FVector(-100, 0, 0), false, nullptr, ETeleportType::TeleportPhysics);
	for (int32 I : {0, 2, 3}) { Mode->Squad[I]->SetActorLocation(Center + FVector(0, 250 + I * 90, 0), false, nullptr, ETeleportType::TeleportPhysics); }
	FActorSpawnParameters Spawn; Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AGeneratedLevelEnemy* Enemy = World->SpawnActor<AGeneratedLevelEnemy>(Center + FVector(20, 0, 0), FRotator::ZeroRotator, Spawn);
	Enemy->GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block); Enemy->Health = 100;
	Droid->Items->AttackWait = Droid->Items->ReloadWait = 0;
	Droid->Tick(.21f);
	TestTrue(TEXT("Starter instruction attacks a visible enemy"), Enemy->Health < 100);
	Enemy->RestoreHealth(0);
	F_InventoryItem& Chip = Droid->Items->Equipment[int32(E_EquipmentSlot::ES_Accessory)];
	FDroidProgram Program; FDroidInstruction Rule;
	Rule.Condition = EDroidCondition::HealthBelow; Rule.Target = EDroidTarget::Self; Rule.Action = EDroidAction::Supply; Rule.Threshold = 75;
	Program.Rules.Add(Rule); FString Error;
	if (!TestTrue(TEXT("Install supply rule"), UDroidInstructions::SetProgram(Chip, Program, Error))) { AddError(Error); return false; }
	AGeneratedLevelLoot* Supplies = World->SpawnActor<AGeneratedLevelLoot>(Center + FVector(600, 0, 0), FRotator::ZeroRotator, Spawn);
	Supplies->Configure(0); Droid->Bag->Inventory[0] = Supplies->InventoryItem; Droid->Health = 60;
	Droid->Tick(.21f);
	TestEqual(TEXT("Supply rule heals exactly once"), Droid->Health, 85.f);
	TestTrue(TEXT("Supply consumed from own bag"), Droid->Bag->Inventory[0].ID.IsNone());
	F_InventoryItem Weapon;
	if (!UItemisationLibrary::RollItem(Mode->ItemCatalog, TEXT("Weapon.Pistol"), 501, 6, E_Quality::Q_Common, Weapon, Error)) { AddError(Error); return false; }
	Weapon.Instance.Ammo = 0; Weapon.Instance.Reserve = 5; Droid->Items->Equipment[int32(E_EquipmentSlot::ES_Weapon)] = Weapon;
	Droid->Items->AttackWait = Droid->Items->ReloadWait = 0;
	Rule.Condition = EDroidCondition::MagazineEmpty; Rule.Action = EDroidAction::Reload; Program.Rules[0] = Rule;
	if (!UDroidInstructions::SetProgram(Chip, Program, Error)) { AddError(Error); return false; }
	Droid->Tick(.21f);
	TestEqual(TEXT("Reload spends reserve"), Droid->Items->Equipment[int32(E_EquipmentSlot::ES_Weapon)].Instance.Reserve, 0);
	TestEqual(TEXT("Reload fills magazine"), Droid->Items->Equipment[int32(E_EquipmentSlot::ES_Weapon)].Instance.Ammo, 5);
	F_InventoryItem& CurrentWeapon = Droid->Items->Equipment[int32(E_EquipmentSlot::ES_Weapon)];
	CurrentWeapon.Instance.Ammo = 0; CurrentWeapon.Instance.Reserve = 0;
	Droid->Items->ReloadWait = 1; Droid->Bag->Inventory[0] = Supplies->InventoryItem; Droid->Health = 50;
	Rule.Action = EDroidAction::Supply; Program.Rules[0] = Rule;
	if (!UDroidInstructions::SetProgram(Chip, Program, Error)) { AddError(Error); return false; }
	Droid->Tick(.21f);
	TestEqual(TEXT("Empty magazine without reserve supplies despite reload cooldown"), Droid->Health, 75.f);
	TestTrue(TEXT("Empty magazine supply consumes pack"), Droid->Bag->Inventory[0].ID.IsNone());
	CurrentWeapon.Instance.Ammo = 1; CurrentWeapon.Instance.Reserve = 5;
	Droid->Items->AttackWait = Droid->Items->ReloadWait = 0; Droid->Bag->Inventory[0] = Supplies->InventoryItem; Droid->Health = 50;
	Droid->Tick(.21f);
	TestEqual(TEXT("Partially loaded magazine does not match empty condition"), Droid->Health, 50.f);
	TestFalse(TEXT("Partially loaded magazine preserves supplies"), Droid->Bag->Inventory[0].ID.IsNone());
	Rule.Condition = EDroidCondition::Always; Rule.Action = EDroidAction::Reload; Program.Rules[0] = Rule;
	if (!UDroidInstructions::SetProgram(Chip, Program, Error)) { AddError(Error); return false; }
	Droid->Tick(.21f);
	TestTrue(TEXT("Partially loaded weapon can execute reload"), CurrentWeapon.Instance.Ammo > 1);
	ALevelLiftLink* Link = World->SpawnActor<ALevelLiftLink>(Center, FRotator::ZeroRotator, Spawn);
	Mode->Builder->CurrentLevel->GameplayActors.Add(Link);
	FLevelLiftTicket Ticket; Ticket.Character = Mode->Squad[3]; Link->Waiting.Add(Ticket);
	UGameplayStatics::ApplyDamage(Mode->Squad[3], 1000, nullptr, Enemy, nullptr);
	TestEqual(TEXT("Disabled droid releases its queued lift ticket"), Link->Waiting.Num(), 0);
	Ticket.Character = Droid; Link->Waiting.Add(Ticket);
	if (!TestTrue(TEXT("Possess AI droid"), Mode->SwitchDroid(PC, 1))) { return false; }
	TestEqual(TEXT("Possession releases queued lift ticket"), Link->Waiting.Num(), 0);
	Rule.Condition = EDroidCondition::HealthBelow; Rule.Action = EDroidAction::Supply; Program.Rules[0] = Rule;
	if (!UDroidInstructions::SetProgram(Chip, Program, Error)) { AddError(Error); return false; }
	Droid->Bag->Inventory[0] = Supplies->InventoryItem; Droid->Health = 30;
	Droid->Tick(.21f);
	TestEqual(TEXT("Direct control suspends autonomous supplies"), Droid->Health, 30.f);
	TestFalse(TEXT("Direct control does not consume supplies"), Droid->Bag->Inventory[0].ID.IsNone());
	AGeneratedCampaignWorldState* State = World->GetGameState<AGeneratedCampaignWorldState>();
	if (!TestNotNull(TEXT("Campaign world state"), State)) { return false; }
	State->WorldDescriptor.Epoch = 1;
	const FGuid CurrentId = Droid->DroidId;
	PC->ServerDroidAction_Implementation(0, CurrentId, EDroidRemoteAction::Consume, 0, Supplies->InventoryItem.ID, FGuid());
	PC->ServerDroidAction_Implementation(1, FGuid::NewGuid(), EDroidRemoteAction::Consume, 0, Supplies->InventoryItem.ID, FGuid());
	PC->ServerDroidAction_Implementation(1, CurrentId, EDroidRemoteAction::Consume, 0, TEXT("WrongItem"), FGuid());
	TestEqual(TEXT("Stale epoch, droid, or item never consumes"), Droid->Health, 30.f);
	TestFalse(TEXT("Rejected actions preserve supplies"), Droid->Bag->Inventory[0].ID.IsNone());
	World->Tick(LEVELTICK_All, .1f);
	PC->ServerDroidAction_Implementation(1, CurrentId, EDroidRemoteAction::Consume, 0, Supplies->InventoryItem.ID, FGuid());
	TestEqual(TEXT("Valid authority action consumes one supply"), Droid->Health, 55.f);
	TestTrue(TEXT("Valid authority action empties selected slot"), Droid->Bag->Inventory[0].ID.IsNone());
	FDroidProgram Changed = Program; Changed.Rules[0].Threshold = 12;
	const FGuid ChipId = Chip.Instance.Identity;
	AddExpectedError(TEXT("Generated campaign: Program rejected: world, controlled droid or exact processor changed."), EAutomationExpectedErrorFlags::Contains, 3);
	PC->ServerCommitProgram_Implementation(0, CurrentId, ChipId, Changed);
	PC->ServerCommitProgram_Implementation(1, FGuid::NewGuid(), ChipId, Changed);
	PC->ServerCommitProgram_Implementation(1, CurrentId, FGuid::NewGuid(), Changed);
	TestEqual(TEXT("Stale program submissions preserve chip"), Chip.Instance.Program.Rules[0].Threshold, 75.f);
	PC->ServerCommitProgram_Implementation(1, CurrentId, ChipId, Changed);
	TestEqual(TEXT("Valid exact-chip submission persists"), Chip.Instance.Program.Rules[0].Threshold, 12.f);
	AGeneratedCampaignController* Other = World->SpawnActor<AGeneratedCampaignController>();
	AController* PreviousController = Mode->Squad[0]->GetController();
	if (PreviousController) { PreviousController->UnPossess(); PreviousController->Destroy(); }
	Other->Possess(Mode->Squad[0]);
	PC->ServerClaimDroid_Implementation(1, CurrentId, 0);
	TestTrue(TEXT("Occupied target rejects competing claim"), PC->GetPawn() == Droid && Other->GetPawn() == Mode->Squad[0].Get());
	Other->UnPossess(); Mode->Squad[0]->SpawnDefaultController(); Other->Destroy();
	PC->ServerClaimDroid_Implementation(0, CurrentId, 0);
	PC->ServerClaimDroid_Implementation(1, FGuid::NewGuid(), 0);
	TestTrue(TEXT("Stale epoch or droid claim preserves possession"), PC->GetPawn() == Droid);
	PC->ServerClaimDroid_Implementation(1, CurrentId, 0);
	TestTrue(TEXT("Valid authority claim switches possession"), PC->GetPawn() == Mode->Squad[0].Get());
	PC->ServerClaimDroid_Implementation(1, CurrentId, 2);
	TestTrue(TEXT("Delayed claim from prior droid is rejected"), PC->GetPawn() == Mode->Squad[0].Get());
	for (int32 SlotIndex = 0; SlotIndex < 4; ++SlotIndex)
	{ Mode->Squad[SlotIndex]->SetActorLocation(Center + FVector((SlotIndex % 2) * 140 - 70, (SlotIndex / 2) * 140 - 70, 0), false, nullptr, ETeleportType::TeleportPhysics); }
	if (!Mode->EnsureCampaignIdentity(Error)) { AddError(Error); return false; }
	AGeneratedCampaignController* GuestPC = World->SpawnActor<AGeneratedCampaignController>();
	GuestPC->SetAsLocalPlayerController();
	AController* GuestAI = Mode->Squad[2]->GetController();
	if (GuestAI) { GuestAI->UnPossess(); GuestAI->Destroy(); }
	GuestPC->Possess(Mode->Squad[2]);
	UGeneratedDroidProfile* Profile = NewObject<UGeneratedDroidProfile>();
	Profile->ProfileId = FGuid::NewGuid(); Profile->ItemCatalogHash = Mode->ItemCatalog->Fingerprint();
	Profile->Droid.DroidId = FGuid::NewGuid(); Profile->Droid.Inventory.SetNum(64);
	Profile->Droid.Equipment.SetNum(int32(E_EquipmentSlot::ES_TotalCount)); Profile->Droid.Energy = 0;
	const FString ProfilePrefix = FString::Printf(TEXT("DroidGuest_%s_"), *Profile->ProfileId.ToString(EGuidFormats::Digits));
	const FString ProfileA = ProfilePrefix + TEXT("0"), ProfileB = ProfilePrefix + TEXT("1");
	if (UGameplayStatics::DoesSaveGameExist(ProfileA, 0) || UGameplayStatics::DoesSaveGameExist(ProfileB, 0)) { AddError(TEXT("Generated profile test slots already exist.")); return false; }
	ON_SCOPE_EXIT { UGameplayStatics::DeleteGameInSlot(ProfileA, 0); UGameplayStatics::DeleteGameInSlot(ProfileB, 0); };
	const FGuid Transfer = FGuid::NewGuid();
	if (!Profile->Seal(Error) || !FDroidGuestProfileStore::Write(Profile, 0, FString(), Error)) { AddError(Error); return false; }
	const FString InitialChecksum = Profile->Checksum;
	if (!Profile->LockForTransfer(Transfer, Error) || !FDroidGuestProfileStore::Write(Profile, 1, InitialChecksum, Error)) { AddError(Error); return false; }
	const FString PreDispatchChecksum = Profile->Checksum;
	if (!Profile->PrepareBoundDispatch(Mode->CampaignId, Error) || !FDroidGuestProfileStore::Write(Profile, 2, PreDispatchChecksum, Error)) { AddError(Error); return false; }
	GuestPC->LocalOfferedProfile = Profile->ProfileId; GuestPC->LocalOfferedTransfer = Transfer;
	FDroidReturnReceipt Unexpected; Unexpected.ProfileId = Profile->ProfileId; Unexpected.TransferId = FGuid::NewGuid(); Unexpected.Returned = Profile->Droid;
	GuestPC->ClientGuestReceipt_Implementation(Unexpected);
	UGeneratedDroidProfile* Checked = nullptr;
	if (!FDroidGuestProfileStore::Load(Profile->ProfileId, Checked, Error) || !Checked) { AddError(Error); return false; }
	TestEqual(TEXT("Mismatched receipt cannot release local profile"), Checked->PendingTransfer, Transfer);
	const FGuid GuestCurrent = Mode->Squad[2]->DroidId;
	GuestPC->ServerOfferGuest_Implementation(0, GuestCurrent, Profile->ProfileId, Transfer, false, Mode->CampaignId, Profile->ItemCatalogHash, Profile->Droid);
	TestFalse(TEXT("Stale offer cannot be approved"), Mode->ApproveGuestOffer(PC, GuestPC, 1, Error));
	GuestPC->ServerOfferGuest_Implementation(1, FGuid::NewGuid(), Profile->ProfileId, Transfer, false, Mode->CampaignId, Profile->ItemCatalogHash, Profile->Droid);
	TestFalse(TEXT("Offer from wrong possession cannot be approved"), Mode->ApproveGuestOffer(PC, GuestPC, 1, Error));
	FGeneratedDroidSave Malformed = Profile->Droid; Malformed.Inventory.SetNum(65);
	GuestPC->ServerOfferGuest_Implementation(1, GuestCurrent, Profile->ProfileId, Transfer, false, Mode->CampaignId, Profile->ItemCatalogHash, Malformed);
	TestFalse(TEXT("Oversized offer cannot be approved"), Mode->ApproveGuestOffer(PC, GuestPC, 1, Error));
	GuestPC->ServerOfferGuest_Implementation(1, GuestCurrent, Profile->ProfileId, Transfer, false, Mode->CampaignId, Profile->ItemCatalogHash, Profile->Droid);
	TestFalse(TEXT("Guest cannot approve own offer"), Mode->ApproveGuestOffer(GuestPC, GuestPC, 1, Error));
	State->WorldDescriptor.Epoch = 2;
	TestFalse(TEXT("Offer cannot cross epoch"), Mode->ApproveGuestOffer(PC, GuestPC, 1, Error));
	State->WorldDescriptor.Epoch = 1;
	Mode->Squad[2]->DroidId = FGuid::NewGuid();
	TestFalse(TEXT("Offer cannot outlive changed possession identity"), Mode->ApproveGuestOffer(PC, GuestPC, 1, Error));
	Mode->Squad[2]->DroidId = GuestCurrent;
	const float GuestHealth = Mode->Squad[2]->Health; Mode->Squad[2]->Health = 0;
	TestFalse(TEXT("Disabled requester cannot be approved"), Mode->ApproveGuestOffer(PC, GuestPC, 1, Error));
	Mode->Squad[2]->Health = GuestHealth;
	if (!TestTrue(TEXT("Host commits valid offer"), Mode->ApproveGuestOffer(PC, GuestPC, 1, Error))) { AddError(Error); return false; }
	TestEqual(TEXT("Approved guest replaces parked droid"), Mode->Squad[1]->DroidId, Profile->Droid.DroidId);
	TestTrue(TEXT("Approved guest controls reserved droid"), GuestPC->GetPawn() == Mode->Squad[1].Get());
	TestFalse(TEXT("Other controller cannot claim reserved droid"), Mode->SwitchDroid(PC, 1));
	TestFalse(TEXT("Approved offer cannot be reused"), Mode->ApproveGuestOffer(PC, GuestPC, 3, Error));
	TestFalse(TEXT("Possessed guest cannot be replaced for return"), Mode->DeliverGuestReturn(PC, GuestPC, Error));
	Mode->AwaitingNavigation = true;
	AddExpectedError(TEXT("Generated campaign: Level is not ready for checkpointing."), EAutomationExpectedErrorFlags::Contains, 1);
	GuestPC->PawnLeavingGame();
	Mode->AwaitingNavigation = false;
	TestTrue(TEXT("Disconnect leaves guest reservation intact"), Mode->GuestTransfers.Num() == 1 && IsValid(Mode->Squad[1]) && Mode->Squad[1]->DroidId == Profile->Droid.DroidId);
	TestTrue(TEXT("Disconnect revokes authorization and returns droid to AI"), !GuestPC->AcceptedGuestTransfer.IsValid() && !GuestPC->GetPawn() && Mode->Squad[1]->GetController() && !Mode->Squad[1]->GetController()->IsPlayerController());
	TestFalse(TEXT("Unapproved reconnect cannot claim reserved droid"), Mode->SwitchDroid(GuestPC, 1));
	GuestPC->ServerOfferGuest_Implementation(1, FGuid(), Profile->ProfileId, Transfer, true, Mode->CampaignId, Profile->ItemCatalogHash, Profile->Droid);
	TestFalse(TEXT("Resume must select its original slot"), Mode->ApproveGuestOffer(PC, GuestPC, 3, Error));
	if (!TestTrue(TEXT("Host reapproves unpossessed reconnect"), Mode->ApproveGuestOffer(PC, GuestPC, 1, Error))) { AddError(Error); return false; }
	TestTrue(TEXT("Reapproved guest controls original reserved droid"), GuestPC->GetPawn() == Mode->Squad[1].Get());
	AGeneratedCampaignController* Competing = World->SpawnActor<AGeneratedCampaignController>(); Competing->SetAsLocalPlayerController();
	Competing->ServerOfferGuest_Implementation(1, FGuid(), Profile->ProfileId, Transfer, true, Mode->CampaignId, Profile->ItemCatalogHash, Profile->Droid);
	TestFalse(TEXT("Second connection cannot bind an authorized transfer"), Mode->ApproveGuestOffer(PC, Competing, 1, Error));
	Competing->Destroy();
	TestTrue(TEXT("Guest can switch away before return"), Mode->SwitchDroid(GuestPC, 2));
	TestFalse(TEXT("Other controller cannot receive guest return"), Mode->DeliverGuestReturn(PC, PC, Error));
	GuestPC->ServerAcknowledgeReturn_Implementation(Mode->CampaignId, Profile->ProfileId, FGuid::NewGuid());
	GuestPC->ServerAcknowledgeReturn_Implementation(Mode->CampaignId, Profile->ProfileId, Transfer);
	TestEqual(TEXT("Uncommitted or mismatched return acknowledgments cannot clear authorization"), GuestPC->AcceptedGuestTransfer, Transfer);
	if (!TestTrue(TEXT("Host sends committed return to offering controller"), Mode->DeliverGuestReturn(PC, GuestPC, Error))) { AddError(Error); return false; }
	TestEqual(TEXT("Approved return restores parked droid"), Mode->Squad[1]->DroidId, CurrentId);
	if (!TestTrue(TEXT("Read returned local profile"), FDroidGuestProfileStore::Load(Profile->ProfileId, Checked, Error)) || !TestNotNull(TEXT("Returned local profile"), Checked)) { AddError(Error); return false; }
	TestFalse(TEXT("Owner receipt durably releases lock"), Checked->PendingTransfer.IsValid());
	TestEqual(TEXT("Receipt persisted once"), Checked->Sequence, 4);
	TestFalse(TEXT("Acknowledged return clears connection authorization"), GuestPC->AcceptedGuestTransfer.IsValid());
	TestFalse(TEXT("Acknowledged return clears local offer"), GuestPC->LocalOfferedTransfer.IsValid());
	TestFalse(TEXT("Acknowledged return cannot be delivered again without recovery"), Mode->DeliverGuestReturn(PC, GuestPC, Error));
	TestEqual(TEXT("Return does not duplicate receipt"), Mode->GuestReceipts.Num(), 1);
	Mode->ReleaseNetworkGuest(GuestPC);
	GuestPC->LocalOfferedProfile = Profile->ProfileId; GuestPC->LocalOfferedTransfer = Transfer;
	GuestPC->ServerOfferGuest_Implementation(1, FGuid(), Profile->ProfileId, Transfer, true, Mode->CampaignId, Profile->ItemCatalogHash, Profile->Droid);
	if (!TestTrue(TEXT("Host reapproves receipt-only recovery"), Mode->ApproveGuestOffer(PC, GuestPC, 1, Error))) { AddError(Error); return false; }
	TestTrue(TEXT("Receipt-only recovery does not claim a droid"), GuestPC->GetPawn() == nullptr);
	if (!TestTrue(TEXT("Recovered receipt can be resent"), Mode->DeliverGuestReturn(PC, GuestPC, Error))) { AddError(Error); return false; }
	if (!FDroidGuestProfileStore::Load(Profile->ProfileId, Checked, Error) || !Checked) { AddError(Error); return false; }
	TestEqual(TEXT("Recovered receipt replay remains idempotent"), Checked->Sequence, 4);
	Mode->ReleaseNetworkGuest(GuestPC);
	UGeneratedDroidProfile* CancelProfile = NewObject<UGeneratedDroidProfile>();
	CancelProfile->ProfileId = FGuid::NewGuid(); CancelProfile->ItemCatalogHash = Mode->ItemCatalog->Fingerprint();
	CancelProfile->Droid.DroidId = FGuid::NewGuid(); CancelProfile->Droid.Inventory.SetNum(64);
	CancelProfile->Droid.Equipment.SetNum(int32(E_EquipmentSlot::ES_TotalCount)); CancelProfile->Droid.Energy = 0;
	const FString CancelPrefix = FString::Printf(TEXT("DroidGuest_%s_"), *CancelProfile->ProfileId.ToString(EGuidFormats::Digits));
	const FString CancelA = CancelPrefix + TEXT("0"), CancelB = CancelPrefix + TEXT("1");
	if (UGameplayStatics::DoesSaveGameExist(CancelA, 0) || UGameplayStatics::DoesSaveGameExist(CancelB, 0)) { AddError(TEXT("Cancellation test slots already exist.")); return false; }
	ON_SCOPE_EXIT { UGameplayStatics::DeleteGameInSlot(CancelA, 0); UGameplayStatics::DeleteGameInSlot(CancelB, 0); };
	if (!CancelProfile->Seal(Error) || !FDroidGuestProfileStore::Write(CancelProfile, 0, FString(), Error)) { AddError(Error); return false; }
	FString Prior = CancelProfile->Checksum; const FGuid CancelTransfer = FGuid::NewGuid();
	if (!CancelProfile->LockForTransfer(CancelTransfer, Error) || !FDroidGuestProfileStore::Write(CancelProfile, 1, Prior, Error)) { AddError(Error); return false; }
	Prior = CancelProfile->Checksum;
	if (!CancelProfile->PrepareBoundDispatch(Mode->CampaignId, Error) || !FDroidGuestProfileStore::Write(CancelProfile, 2, Prior, Error)) { AddError(Error); return false; }
	GuestPC->LocalOfferedProfile = CancelProfile->ProfileId; GuestPC->LocalOfferedTransfer = CancelTransfer;
	GuestPC->ServerOfferGuest_Implementation(1, FGuid(), CancelProfile->ProfileId, CancelTransfer, true, FGuid::NewGuid(), CancelProfile->ItemCatalogHash, CancelProfile->Droid);
	TestFalse(TEXT("Wrong campaign recovery rejected"), Mode->CancelGuestOffer(PC, GuestPC, Error));
	GuestPC->ServerOfferGuest_Implementation(1, FGuid(), CancelProfile->ProfileId, CancelTransfer, true, Mode->CampaignId, CancelProfile->ItemCatalogHash, CancelProfile->Droid);
	TestFalse(TEXT("Unknown recovery cannot be imported"), Mode->ApproveGuestOffer(PC, GuestPC, 1, Error));
	TestFalse(TEXT("Guest cannot approve own cancellation"), Mode->CancelGuestOffer(GuestPC, GuestPC, Error));
	State->WorldDescriptor.Epoch = 2;
	TestFalse(TEXT("Stale cancellation cannot be approved"), Mode->CancelGuestOffer(PC, GuestPC, Error));
	State->WorldDescriptor.Epoch = 1;
	if (!TestTrue(TEXT("Host commits and sends cancellation"), Mode->CancelGuestOffer(PC, GuestPC, Error))) { AddError(Error); return false; }
	if (!FDroidGuestProfileStore::Load(CancelProfile->ProfileId, Checked, Error) || !Checked) { AddError(Error); return false; }
	TestFalse(TEXT("Cancellation RPC durably unlocks profile"), Checked->PendingTransfer.IsValid());
	TestTrue(TEXT("Cancellation acknowledgment clears offer"), !GuestPC->GuestOfferProfile && !GuestPC->LocalOfferedTransfer.IsValid());
	TestFalse(TEXT("Cancelled stale offer cannot import"), Mode->ImportGuest(PC, *CancelProfile, 1, Error));
	return true;
}
#endif
