#include "DroidGuestTransfer.h"
#include "Itemisation.h"

namespace
{
	bool CheckItem(const F_InventoryItem& Item, const UItemCatalog& Catalog, TSet<FGuid>& Ids, FString& Error)
	{
		if (Item.ID.IsNone())
		{
			if (Item.Instance.Version || Item.Instance.Identity.IsValid() || !Item.Instance.Program.Rules.IsEmpty() || Item.Instance.Program.Version != 1)
			{ Error = TEXT("An empty guest slot cannot carry item state."); return false; }
			return true;
		}
		if (!Item.Icon || Item.Amount < 1 || Item.Amount > Item.MaxStackSize || !UItemisationLibrary::ValidateItem(Item, Catalog, Error))
		{ if (Error.IsEmpty()) { Error = TEXT("Invalid guest item metadata."); } return false; }
		if (!Item.Instance.Version)
		{
			const FString Id = Item.ID.ToString();
			if ((Id != TEXT("GeneratedSupplies") && Id != TEXT("GeneratedSupplies0") && Id != TEXT("GeneratedSupplies1") && Id != TEXT("GeneratedSupplies2")) ||
				Item.ItemType != E_ItemType::IT_Misc || Item.Amount != 1)
			{ Error = TEXT("Unknown or invalid legacy guest item."); return false; }
		}
		else if (Ids.Contains(Item.Instance.Identity)) { Error = TEXT("Duplicate active, parked or world item identity."); return false; }
		else { Ids.Add(Item.Instance.Identity); }
		return true;
	}

	bool ValidateState(const TArray<FGeneratedDroidSave>& Active, const TArray<FDroidGuestTransfer>& Transfers,
		const TArray<FDroidReturnReceipt>& Receipts, const TArray<F_InventoryItem>& WorldItems,
		const UItemCatalog& Catalog, TSet<FGuid>& ItemIds, TSet<FGuid>& DroidIds, FString& Error)
	{
		if (Active.Num() != 4 || Transfers.Num() > 4 || Receipts.Num() > 256 || WorldItems.Num() > 10000)
		{ Error = TEXT("Invalid bounded guest ledger size."); return false; }
		TSet<FGuid> TransferIds, ProfileIds;
		TSet<int32> Slots;
		for (int32 Slot = 0; Slot < Active.Num(); ++Slot)
		{
			const FGeneratedDroidSave& Droid = Active[Slot];
			if (Droid.Slot != Slot || DroidIds.Contains(Droid.DroidId) || !FDroidGuestTransferRules::ValidateDroid(Droid, Catalog, ItemIds, Error))
			{ if (Error.IsEmpty()) { Error = TEXT("Invalid active squad identity or slot."); } return false; }
			DroidIds.Add(Droid.DroidId);
		}
		for (const FDroidGuestTransfer& Transfer : Transfers)
		{
			if (!Transfer.TransferId.IsValid() || !Transfer.ProfileId.IsValid() || TransferIds.Contains(Transfer.TransferId) ||
				ProfileIds.Contains(Transfer.ProfileId) || !Active.IsValidIndex(Transfer.Slot) || Slots.Contains(Transfer.Slot) ||
				Transfer.GuestDroidId != Active[Transfer.Slot].DroidId || Transfer.Parked.Slot != Transfer.Slot || DroidIds.Contains(Transfer.Parked.DroidId) ||
				!FDroidGuestTransferRules::ValidateDroid(Transfer.Parked, Catalog, ItemIds, Error))
			{ if (Error.IsEmpty()) { Error = TEXT("Invalid or conflicting guest reservation."); } return false; }
			TransferIds.Add(Transfer.TransferId); ProfileIds.Add(Transfer.ProfileId); Slots.Add(Transfer.Slot); DroidIds.Add(Transfer.Parked.DroidId);
		}
		for (const FDroidReturnReceipt& Receipt : Receipts)
		{
			TSet<FGuid> ReceiptItems;
			if (!Receipt.TransferId.IsValid() || !Receipt.ProfileId.IsValid() || TransferIds.Contains(Receipt.TransferId) ||
				!FDroidGuestTransferRules::ValidateDroid(Receipt.Returned, Catalog, ReceiptItems, Error))
			{ if (Error.IsEmpty()) { Error = TEXT("Invalid or duplicate return receipt."); } return false; }
			TransferIds.Add(Receipt.TransferId);
		}
		for (const F_InventoryItem& Item : WorldItems) { if (!CheckItem(Item, Catalog, ItemIds, Error)) { return false; } }
		return true;
	}
}

bool FDroidGuestTransferRules::ContainsDemolitionCharge(const FGeneratedDroidSave& Droid)
{
	return Droid.Inventory.ContainsByPredicate(UItemisationLibrary::IsDemolitionCharge) ||
		Droid.Equipment.ContainsByPredicate(UItemisationLibrary::IsDemolitionCharge) ||
		Droid.PowerEquipment.ContainsByPredicate(UItemisationLibrary::IsDemolitionCharge);
}

bool FDroidGuestTransferRules::ValidateDroid(const FGeneratedDroidSave& Droid, const UItemCatalog& Catalog,
	TSet<FGuid>& ItemIds, FString& Error)
{
	if (!Droid.DroidId.IsValid() || Droid.Slot < 0 || Droid.Slot >= 4 || !Droid.Transform.IsValid() ||
		!FMath::IsFinite(Droid.Health) || Droid.Health < 0 || Droid.Health > 100 || Droid.Inventory.Num() != UItemisationLibrary::BagCapacity(Droid.Equipment) ||
		Droid.Equipment.Num() != int32(E_EquipmentSlot::ES_TotalCount) || !FMath::IsFinite(Droid.Energy) ||
		Droid.Energy < 0 || Droid.Energy > (Droid.PowerEquipment.Num() == 2 ? UItemisationLibrary::PowerCapacity(Droid.PowerEquipment[0]) : UItemisationLibrary::EvaluateEquipment(Droid.Equipment).Capacity) ||
		!FMath::IsFinite(Droid.AttackWait) || Droid.AttackWait < 0 || Droid.AttackWait > 5 ||
		!FMath::IsFinite(Droid.ReloadWait) || Droid.ReloadWait < 0 || Droid.ReloadWait > 1.5f)
	{ Error = TEXT("Invalid guest droid state or resources."); return false; }
	for (int32 Slot = 0; Slot < Droid.Equipment.Num(); ++Slot)
	{
		const F_InventoryItem& Item = Droid.Equipment[Slot];
		if (!CheckItem(Item, Catalog, ItemIds, Error) || (!Item.ID.IsNone() && (!Item.Instance.Version || int32(Item.EquipmentSlot) != Slot)))
		{ if (Error.IsEmpty()) { Error = TEXT("Guest equipment occupies an incompatible slot."); } return false; }
	}
	if (!Droid.PowerEquipment.IsEmpty())
	{
		if (Droid.PowerEquipment.Num() != 2 || Droid.Energy != Droid.PowerEquipment[0].Instance.StoredEnergy)
		{ Error = TEXT("Invalid physical power state."); return false; }
		for (int32 Slot = 0; Slot < 2; ++Slot)
		{
			const auto& Item = Droid.PowerEquipment[Slot];
			if (!CheckItem(Item, Catalog, ItemIds, Error) || (!Item.ID.IsNone() && UItemisationLibrary::PowerKind(Item) != Slot))
			{ if (Error.IsEmpty()) { Error = TEXT("Invalid power equipment type."); } return false; }
		}
	}
	for (const F_InventoryItem& Item : Droid.Inventory) { if (!CheckItem(Item, Catalog, ItemIds, Error)) { return false; } }
	return true;
}

bool FDroidGuestTransferRules::ValidateLedger(const TArray<FGeneratedDroidSave>& Active, const TArray<FDroidGuestTransfer>& Transfers,
	const TArray<FDroidReturnReceipt>& Receipts, const TArray<F_InventoryItem>& WorldItems, const UItemCatalog& Catalog, FString& Error)
{
	Error.Empty(); TSet<FGuid> ItemIds, DroidIds;
	return ValidateState(Active, Transfers, Receipts, WorldItems, Catalog, ItemIds, DroidIds, Error);
}

bool FDroidGuestTransferRules::PrepareImport(const TArray<FGeneratedDroidSave>& Active, const TArray<FDroidGuestTransfer>& Transfers,
	const TArray<FDroidReturnReceipt>& Receipts, const TArray<F_InventoryItem>& WorldItems, const FGeneratedDroidSave& Guest,
	const FString& GuestCatalogHash, const FGuid& ProfileId, const FGuid& TransferId, int32 Slot, const UItemCatalog& Catalog,
	TArray<FGeneratedDroidSave>& OutActive, TArray<FDroidGuestTransfer>& OutTransfers, FString& Error)
{
	Error.Empty(); TSet<FGuid> ItemIds, DroidIds;
	if (!ValidateState(Active, Transfers, Receipts, WorldItems, Catalog, ItemIds, DroidIds, Error)) { return false; }
	if (!Catalog.AcceptsFingerprint(GuestCatalogHash)) { Error = TEXT("Guest item catalog is incompatible."); return false; }
	if (ContainsDemolitionCharge(Guest)) { Error = TEXT("Demolition charges are not supported in droid profiles."); return false; }
	if (!ProfileId.IsValid() || !TransferId.IsValid() || !Active.IsValidIndex(Slot) || Guest.Health <= 0 || DroidIds.Contains(Guest.DroidId) ||
		Transfers.ContainsByPredicate([&](const FDroidGuestTransfer& T) { return T.Slot == Slot || T.ProfileId == ProfileId || T.TransferId == TransferId; }) ||
		Receipts.ContainsByPredicate([&](const FDroidReturnReceipt& R) { return R.TransferId == TransferId; }))
	{ Error = TEXT("Guest identity, transfer or slot conflicts with the campaign."); return false; }
	if (!ValidateDroid(Guest, Catalog, ItemIds, Error)) { return false; }
	TArray<FGeneratedDroidSave> NextActive = Active;
	TArray<FDroidGuestTransfer> NextTransfers = Transfers;
	FDroidGuestTransfer Reservation; Reservation.TransferId = TransferId; Reservation.ProfileId = ProfileId;
	Reservation.GuestDroidId = Guest.DroidId; Reservation.Slot = Slot; Reservation.Parked = Active[Slot];
	FGeneratedDroidSave Imported = Guest; Imported.Slot = Slot; Imported.Transform = Active[Slot].Transform;
	NextActive[Slot] = MoveTemp(Imported); NextTransfers.Add(MoveTemp(Reservation));
	OutActive = MoveTemp(NextActive); OutTransfers = MoveTemp(NextTransfers); return true;
}

bool FDroidGuestTransferRules::PrepareReturn(const TArray<FGeneratedDroidSave>& Active, const TArray<FDroidGuestTransfer>& Transfers,
	const TArray<FDroidReturnReceipt>& Receipts, const TArray<F_InventoryItem>& WorldItems, const UItemCatalog& Catalog, const FGuid& TransferId,
	TArray<FGeneratedDroidSave>& OutActive, TArray<FDroidGuestTransfer>& OutTransfers,
	TArray<FDroidReturnReceipt>& OutReceipts, FDroidReturnReceipt& OutReceipt, FString& Error)
{
	Error.Empty(); TSet<FGuid> ItemIds, DroidIds;
	if (!TransferId.IsValid() || !ValidateState(Active, Transfers, Receipts, WorldItems, Catalog, ItemIds, DroidIds, Error))
	{ if (Error.IsEmpty()) { Error = TEXT("Invalid transfer identity."); } return false; }
	if (const FDroidReturnReceipt* Existing = Receipts.FindByPredicate([&](const FDroidReturnReceipt& R) { return R.TransferId == TransferId; }))
	{ OutActive = Active; OutTransfers = Transfers; OutReceipts = Receipts; OutReceipt = *Existing; return true; }
	const int32 Index = Transfers.IndexOfByPredicate([&](const FDroidGuestTransfer& T) { return T.TransferId == TransferId; });
	if (Index == INDEX_NONE || Receipts.Num() >= 256) { Error = TEXT("Unknown transfer or receipt capacity reached."); return false; }
	const FDroidGuestTransfer& Transfer = Transfers[Index];
	if (ContainsDemolitionCharge(Active[Transfer.Slot])) { Error = TEXT("Remove demolition charges before returning a guest droid."); return false; }
	FDroidReturnReceipt Receipt; Receipt.TransferId = Transfer.TransferId; Receipt.ProfileId = Transfer.ProfileId; Receipt.Returned = Active[Transfer.Slot];
	TArray<FGeneratedDroidSave> NextActive = Active; NextActive[Transfer.Slot] = Transfer.Parked;
	NextActive[Transfer.Slot].Transform = Active[Transfer.Slot].Transform;
	TArray<FDroidGuestTransfer> NextTransfers = Transfers; NextTransfers.RemoveAt(Index);
	TArray<FDroidReturnReceipt> NextReceipts = Receipts; NextReceipts.Add(Receipt);
	OutActive = MoveTemp(NextActive); OutTransfers = MoveTemp(NextTransfers); OutReceipts = MoveTemp(NextReceipts); OutReceipt = MoveTemp(Receipt);
	return true;
}
