#include "DroidGuestProfile.h"
#include "GeneratedCampaign.h"
#include "Itemisation.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDroidGuestProfileStoreTest, "Adventure.Squad.GuestProfileStore", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FDroidGuestProfileStoreTest::RunTest(const FString& Parameters)
{
	const FGuid Id = FGuid::NewGuid();
	const FString Prefix = FString::Printf(TEXT("DroidGuest_%s_"), *Id.ToString(EGuidFormats::Digits));
	const FString Slot0 = Prefix + TEXT("0"), Slot1 = Prefix + TEXT("1");
	if (UGameplayStatics::DoesSaveGameExist(Slot0, 0) || UGameplayStatics::DoesSaveGameExist(Slot1, 0))
	{ AddError(TEXT("Generated profile test slots already exist; refusing to overwrite them.")); return false; }
	struct FCleanup
	{
		FString A, B;
		~FCleanup() { UGameplayStatics::DeleteGameInSlot(A, 0); UGameplayStatics::DeleteGameInSlot(B, 0); }
	} Cleanup{Slot0, Slot1};
	FString Error;
	UItemCatalog* Catalog = UItemCatalog::CreateDefault(GetTransientPackage());
	UGeneratedDroidProfile* Profile = NewObject<UGeneratedDroidProfile>();
	Profile->ProfileId = Id; Profile->ItemCatalogHash = Catalog->Fingerprint();
	Profile->Droid.DroidId = FGuid::NewGuid(); Profile->Droid.Energy = 0;
	Profile->Droid.Inventory.SetNum(64); Profile->Droid.Equipment.SetNum(int32(E_EquipmentSlot::ES_TotalCount));
	if (!TestTrue(TEXT("Seal initial profile"), Profile->Seal(Error)) ||
		!TestTrue(TEXT("Write initial profile"), FDroidGuestProfileStore::Write(Profile, 0, FString(), Error)))
	{ AddError(Error); return false; }
	UGeneratedDroidProfile* Loaded = nullptr;
	if (!TestTrue(TEXT("Load initial profile"), FDroidGuestProfileStore::Load(Id, Loaded, Error)) || !TestNotNull(TEXT("Initial profile exists"), Loaded))
	{ AddError(Error); return false; }
	const FString FirstChecksum = Loaded->Checksum;
	const FGuid Transfer = FGuid::NewGuid();
	if (!TestTrue(TEXT("Prepare durable lock"), Loaded->LockForTransfer(Transfer, Error)) ||
		!TestTrue(TEXT("Write durable lock"), FDroidGuestProfileStore::Write(Loaded, 1, FirstChecksum, Error)))
	{ AddError(Error); return false; }
	UGeneratedDroidProfile* Locked = nullptr;
	if (!TestTrue(TEXT("Load durable lock"), FDroidGuestProfileStore::Load(Id, Locked, Error)) || !TestNotNull(TEXT("Locked profile exists"), Locked))
	{ AddError(Error); return false; }
	TestEqual(TEXT("Durable unresolved transfer"), Locked->PendingTransfer, Transfer);
	TestFalse(TEXT("New lock is undispatched"), Locked->DispatchPrepared);
	TestFalse(TEXT("Stale generation rejected"), FDroidGuestProfileStore::Write(Loaded, 1, FirstChecksum, Error));
	UGeneratedDroidProfile* CancelCandidate = DuplicateObject<UGeneratedDroidProfile>(Locked, GetTransientPackage());
	TestTrue(TEXT("Undispatched transfer can be cancelled"), CancelCandidate->CancelRejectedTransfer(Transfer, Error));
	TestFalse(TEXT("Cancelled transfer identity cannot be reused"), CancelCandidate->LockForTransfer(Transfer, Error));
	TestFalse(TEXT("Cancelled candidate did not alter persisted lock"), !Locked->PendingTransfer.IsValid());
	Locked->Droid.Health = 40;
	TestFalse(TEXT("Tampered candidate rejected"), FDroidGuestProfileStore::Write(Locked, 2, Locked->Checksum, Error));
	UGeneratedDroidProfile* StillLocked = nullptr;
	TestTrue(TEXT("Reload after rejected writes"), FDroidGuestProfileStore::Load(Id, StillLocked, Error));
	if (!TestNotNull(TEXT("Previous profile retained"), StillLocked)) { return false; }
	TestEqual(TEXT("Rejected writes do not release lock"), StillLocked->PendingTransfer, Transfer);
	TestEqual(TEXT("Rejected writes do not mutate saved health"), StillLocked->Droid.Health, 100.f);
	const FString BeforeDispatch = StillLocked->Checksum;
	if (!TestTrue(TEXT("Prepare dispatch fence"), StillLocked->PrepareDispatch(Error)) ||
		!TestTrue(TEXT("Persist dispatch fence"), FDroidGuestProfileStore::Write(StillLocked, 2, BeforeDispatch, Error))) { AddError(Error); return false; }
	TestFalse(TEXT("Dispatched transfer cannot be cancelled"), StillLocked->CancelRejectedTransfer(Transfer, Error));
	const FString LockedChecksum = StillLocked->Checksum;
	FDroidReturnReceipt Receipt; Receipt.ProfileId = Id; Receipt.TransferId = Transfer; Receipt.Returned = StillLocked->Droid;
	Receipt.Returned.Health = 45;
	if (!TestTrue(TEXT("Apply return to candidate"), StillLocked->ApplyReturn(Receipt, Error)) ||
		!TestTrue(TEXT("Persist returned profile"), FDroidGuestProfileStore::Write(StillLocked, 3, LockedChecksum, Error)))
	{ AddError(Error); return false; }
	UGeneratedDroidProfile* Returned = nullptr;
	if (!TestTrue(TEXT("Reload returned profile"), FDroidGuestProfileStore::Load(Id, Returned, Error)) || !TestNotNull(TEXT("Returned profile exists"), Returned))
	{ AddError(Error); return false; }
	TestEqual(TEXT("Returned health persisted"), Returned->Droid.Health, 45.f);
	TestFalse(TEXT("Returned profile unlocked"), Returned->PendingTransfer.IsValid());
	TestTrue(TEXT("Persisted receipt remains idempotent"), Returned->ApplyReturn(Receipt, Error));
	TestEqual(TEXT("Receipt retry keeps persisted generation"), Returned->Sequence, 4);
	TestTrue(TEXT("Write incompatible test-owned slot"), UGameplayStatics::SaveGameToSlot(NewObject<UGeneratedCampaignSave>(), Slot0, 0));
	TestFalse(TEXT("Corrupt latest generation cannot roll back to a locked or unlocked prior state"), FDroidGuestProfileStore::Load(Id, Returned, Error));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDroidGuestUnsentRecoveryTest, "Adventure.Squad.GuestUnsentRecovery", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FDroidGuestUnsentRecoveryTest::RunTest(const FString& Parameters)
{
	const FGuid Id = FGuid::NewGuid();
	const FString Prefix = FString::Printf(TEXT("DroidGuest_%s_"), *Id.ToString(EGuidFormats::Digits));
	const FString Slot0 = Prefix + TEXT("0"), Slot1 = Prefix + TEXT("1");
	if (UGameplayStatics::DoesSaveGameExist(Slot0, 0) || UGameplayStatics::DoesSaveGameExist(Slot1, 0)) { AddError(TEXT("Test profile slots already exist.")); return false; }
	struct FCleanup { FString A, B; ~FCleanup() { UGameplayStatics::DeleteGameInSlot(A, 0); UGameplayStatics::DeleteGameInSlot(B, 0); } } Cleanup{Slot0, Slot1};
	FString Error; UItemCatalog* Catalog = UItemCatalog::CreateDefault(GetTransientPackage());
	UGeneratedDroidProfile* Profile = NewObject<UGeneratedDroidProfile>();
	Profile->ProfileId = Id; Profile->ItemCatalogHash = Catalog->Fingerprint(); Profile->Droid.DroidId = FGuid::NewGuid();
	Profile->Droid.Inventory.SetNum(64); Profile->Droid.Equipment.SetNum(int32(E_EquipmentSlot::ES_TotalCount)); Profile->Droid.Energy = 0;
	if (!UItemisationLibrary::RollItem(Catalog, TEXT("Weapon.Pistol"), 499888, 6, E_Quality::Q_Common, Profile->Droid.Inventory[63], Error) ||
		!Profile->Seal(Error) || !FDroidGuestProfileStore::Write(Profile, 0, FString(), Error)) { AddError(Error); return false; }
	const FGuid ItemId = Profile->Droid.Inventory[63].Instance.Identity;
	const FGuid Transfer = FGuid::NewGuid(); const FString InitialChecksum = Profile->Checksum;
	if (!Profile->LockForTransfer(Transfer, Error) || !FDroidGuestProfileStore::Write(Profile, 1, InitialChecksum, Error)) { AddError(Error); return false; }
	UGeneratedDroidProfile* Locked = nullptr;
	if (!FDroidGuestProfileStore::Load(Id, Locked, Error) || !Locked) { AddError(Error); return false; }
	const FString LockChecksum = Locked->Checksum;
	TestFalse(TEXT("Wrong transfer cannot be cancelled"), Locked->CancelRejectedTransfer(FGuid::NewGuid(), Error));
	if (!TestTrue(TEXT("Cancel undispatched lock"), Locked->CancelRejectedTransfer(Transfer, Error)) ||
		!TestTrue(TEXT("Persist cancellation"), FDroidGuestProfileStore::Write(Locked, 2, LockChecksum, Error))) { AddError(Error); return false; }
	UGeneratedDroidProfile* Recovered = nullptr;
	if (!FDroidGuestProfileStore::Load(Id, Recovered, Error) || !Recovered) { AddError(Error); return false; }
	TestFalse(TEXT("Recovered lock is cleared"), Recovered->PendingTransfer.IsValid());
	TestEqual(TEXT("Exact last-slot item survives recovery"), Recovered->Droid.Inventory[63].Instance.Identity, ItemId);
	TestTrue(TEXT("Cancelled ID is fenced"), Recovered->AppliedTransfers.Contains(Transfer));
	TestFalse(TEXT("Stale cancellation cannot overwrite newer profile"), FDroidGuestProfileStore::Write(Locked, 2, LockChecksum, Error));
	UGeneratedDroidProfile* Legacy = DuplicateObject<UGeneratedDroidProfile>(Recovered, GetTransientPackage());
	Legacy->Version = 1; Legacy->PendingTransfer = FGuid::NewGuid(); Legacy->DispatchPrepared = false;
	if (!Legacy->Seal(Error)) { AddError(Error); return false; }
	TestFalse(TEXT("Ambiguous legacy lock cannot be locally cancelled"), Legacy->CancelRejectedTransfer(Legacy->PendingTransfer, Error));
	return true;
}
#endif
