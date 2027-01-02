#include "GeneratedCampaign.h"
#include "CampaignItemPresentation.h"
#include "CampaignSaveBrowser.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/ComboBoxString.h"
#include "Components/TextBlock.h"
#include "GeneratedChargingPoint.h"
#include "GeneratedChest.h"
#include "DroidPower.h"
#include "DroidGuestProfile.h"
#include "GeneratedLevel.h"
#include "LevelBuilder.h"
#include "LevelMechanism.h"
#include "AIController.h"
#include "BaseInventoryComponent.h"
#include "NavigationSystem.h"
#include "LevelNavigation.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "Engine/OverlapResult.h"
#include "JsonObjectConverter.h"
#include "UObject/TextProperty.h"
#include "UObject/ConstructorHelpers.h"
#include "Serialization/JsonSerializer.h"
#include "Policies/CondensedJsonPrintPolicy.h"
#include "Misc/ScopeExit.h"

namespace
{
	bool ContainsDemolitionCharge(const UGeneratedCampaignSave& Save)
	{
		auto HasCharge = [](const TArray<F_InventoryItem>& Items) { return Items.ContainsByPredicate(UItemisationLibrary::IsDemolitionCharge); };
		auto DroidHasCharge = [&](const FGeneratedDroidSave& Droid) { return HasCharge(Droid.Inventory) || HasCharge(Droid.Equipment) || HasCharge(Droid.PowerEquipment); };
		if (HasCharge(Save.Inventory) || HasCharge(Save.Equipment) || HasCharge(Save.PowerEquipment) || Save.Squad.ContainsByPredicate(DroidHasCharge)) { return true; }
		for (const FDroidGuestTransfer& Transfer : Save.GuestTransfers) { if (DroidHasCharge(Transfer.Parked)) { return true; } }
		for (const FDroidReturnReceipt& Receipt : Save.GuestReceipts) { if (DroidHasCharge(Receipt.Returned)) { return true; } }
		for (const FGeneratedEntitySave& Entity : Save.Entities) { if (UItemisationLibrary::IsDemolitionCharge(Entity.Item)) { return true; } }
		for (const FGeneratedShopEntry& Entry : Save.ShopStock) { if (UItemisationLibrary::IsDemolitionCharge(Entry.Item)) { return true; } }
		for (const FGeneratedChestSave& Chest : Save.Chests) { if (HasCharge(Chest.Items)) { return true; } }
		return false;
	}

	void CanonicalKeys(const TSharedRef<FJsonObject>& Object)
	{
		TArray<FString> Keys; Object->Values.GetKeys(Keys);
		Keys.Sort([](const FString& A, const FString& B) { return A.ToLower() < B.ToLower(); });
		TMap<FString, TSharedPtr<FJsonValue>> Values;
		TFunction<void(const TSharedPtr<FJsonValue>&)> Visit = [&](const TSharedPtr<FJsonValue>& Value)
		{
			if (Value->Type == EJson::Object) { CanonicalKeys(Value->AsObject().ToSharedRef()); }
			else if (Value->Type == EJson::Array) { for (const auto& Entry : Value->AsArray()) { Visit(Entry); } }
		};
		for (const FString& Key : Keys) { const auto Value = Object->Values[Key]; Visit(Value); Values.Add(Key.ToLower(), Value); }
		Object->Values = MoveTemp(Values);
	}

	FString SaveDigest(UGeneratedCampaignSave& Save, FString& Error, int32 LegacyNames = 0)
	{
		const FString Previous = Save.Checksum;
		Save.Checksum.Empty();
		FString Canonical;
		const FJsonObjectConverter::CustomExportCallback ExportState = FJsonObjectConverter::CustomExportCallback::CreateLambda(
			[](FProperty* Property, const void* Value) -> TSharedPtr<FJsonValue>
			{
				if (const FNumericProperty* Number = CastField<FNumericProperty>(Property); Number && Number->IsFloatingPoint())
				{
					const double Numeric = Number->GetFloatingPointPropertyValue(Value);
					// Unreal omits signed-zero defaults when saving.
					return MakeShared<FJsonValueNumber>(Numeric == 0 ? 0.0 : Numeric);
				}
				if (const FTextProperty* Text = CastField<FTextProperty>(Property))
				{
					return MakeShared<FJsonValueString>(Text->GetPropertyValue(Value).BuildSourceString());
				}
				return nullptr;
			});
		TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
		bool Success = FJsonObjectConverter::UStructToJsonObject(Save.GetClass(), &Save, Object, 0, 0, &ExportState);
		if (Success && Save.Schema < 8) { Object->RemoveField(TEXT("chests")); }
		if (Success && Save.Schema < 7) { Object->RemoveField(TEXT("gold")); Object->RemoveField(TEXT("shopStock")); }
		if (Success && Save.Schema < 6) { FDroidPower::StripLegacyFields(MakeShared<FJsonValueObject>(Object)); }
		if (Success && Save.Schema < 5)
		{
			Object->RemoveField(TEXT("campaignId")); Object->RemoveField(TEXT("guestCancellations"));
			const TArray<TSharedPtr<FJsonValue>>* Receipts = nullptr;
			if (Object->TryGetArrayField(TEXT("guestReceipts"), Receipts))
			{
				for (const auto& Value : *Receipts)
				{
					const auto Receipt = Value->AsObject(); TArray<FString> Keys; Receipt->Values.GetKeys(Keys);
					for (const FString& Key : Keys) { if (Key.Equals(TEXT("campaignId"), ESearchCase::IgnoreCase)) { Receipt->RemoveField(Key); } }
				}
			}
		}
		if (Success && Save.Schema < 4)
		{
			Object->RemoveField(TEXT("guestTransfers"));
			Object->RemoveField(TEXT("guestReceipts"));
		}
		if (Success && Save.Schema < 3)
		{
			Object->RemoveField(TEXT("squad"));
			Object->RemoveField(TEXT("controlledSlot"));
			TFunction<void(const TSharedPtr<FJsonValue>&)> StripProgram;
			StripProgram = [&](const TSharedPtr<FJsonValue>& Value)
			{
				if (Value->Type == EJson::Array)
				{
					for (const auto& Child : Value->AsArray()) { StripProgram(Child); }
				}
				else if (Value->Type == EJson::Object)
				{
					const TSharedPtr<FJsonObject> Child = Value->AsObject();
					for (const auto& Pair : Child->Values)
					{
						if (Pair.Key.Equals(TEXT("instance"), ESearchCase::IgnoreCase) && Pair.Value->Type == EJson::Object)
						{
							TSharedPtr<FJsonObject> Instance = Pair.Value->AsObject();
							TArray<FString> Keys; Instance->Values.GetKeys(Keys);
							for (const FString& Key : Keys) { if (Key.Equals(TEXT("program"), ESearchCase::IgnoreCase)) { Instance->RemoveField(Key); } }
						}
						StripProgram(Pair.Value);
					}
				}
			};
			for (const auto& Pair : Object->Values) { StripProgram(Pair.Value); }
		}
		if (Success && Save.Schema == 1)
		{
			// Keep the original schema's property projection for checksum verification.
			for (const TCHAR* Field : {TEXT("itemCatalogHash"), TEXT("equipment"), TEXT("energy"), TEXT("attackWait"), TEXT("reloadWait")}) { Object->RemoveField(Field); }
			for (const TSharedPtr<FJsonValue>& Value : Object->GetArrayField(TEXT("inventory"))) { Value->AsObject()->RemoveField(TEXT("instance")); }
			for (const TSharedPtr<FJsonValue>& Value : Object->GetArrayField(TEXT("entities")))
			{
				const auto Entity = Value->AsObject(); Entity->RemoveField(TEXT("item"));
				if (LegacyNames)
				{
					// Original editor and cooked builds differed only in this FName-backed key.
					TMap<FString, TSharedPtr<FJsonValue>> Values;
					for (const auto& Pair : Entity->Values) { Values.Add(Pair.Key.Equals(TEXT("id"), ESearchCase::IgnoreCase) ? (LegacyNames == 1 ? TEXT("id") : TEXT("iD")) : Pair.Key, Pair.Value); }
					Entity->Values = MoveTemp(Values);
				}
			}
		}
		else if (Success) { CanonicalKeys(Object); }
		if (Success)
		{
			const auto Writer = TJsonWriterFactory<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>::Create(&Canonical);
			Success = FJsonSerializer::Serialize(Object, Writer);
		}
		Save.Checksum = Previous;
		if (!Success) { Error = TEXT("Cannot serialize campaign save."); return FString(); }
		return FLevelArchitect::Digest(Canonical);
	}

	FString EvacuationIntentDigest(const UGeneratedEvacuationIntent& Intent)
	{
		return FLevelArchitect::Digest(FString::Printf(TEXT("%d|%s|%d|%s|%d|%s"), Intent.Version,
			*Intent.CampaignId.ToString(EGuidFormats::Digits), Intent.PreviousSequence, *Intent.PreviousChecksum,
			Intent.DestinationSequence, *Intent.DestinationChecksum));
	}

	bool CheckEvacuationMarker(const FString& Base, FString& Error)
	{
		if (!UGameplayStatics::DoesSaveGameExist(Base + TEXT(".EvacuationPending"), 0)) { return true; }
		Error = TEXT("An evacuation checkpoint has an unresolved write; do not overwrite or delete its files. Recovery is required.");
		FEvacuationRecoveryInspection Inspection; FString InspectionError;
		if (AGeneratedCampaignGameMode::InspectPendingEvacuation(Base, Inspection, InspectionError))
		{
			Error += FString::Printf(TEXT(" Previous checkpoint: %s; destination: %s."),
				Inspection.PreviousMatches ? TEXT("matches intent") : TEXT("not verified"),
				Inspection.DestinationMatches ? TEXT("matches intent") : Inspection.DestinationPresent ? TEXT("not verified") : TEXT("absent"));
		}
		else { Error += TEXT(" Intent cannot be verified."); }
		return false;
	}

	bool VerifyCheckpointGeneration(const FString& SaveSlot, int32 Sequence, const FString& Checksum, FString& Error, bool EvacuationWrite = false)
	{
		if (!EvacuationWrite && !CheckEvacuationMarker(SaveSlot, Error)) { return false; }
		bool FoundLatest = Sequence == 0;
		for (const TCHAR* Suffix : { TEXT(".A"), TEXT(".B") })
		{
			const FString Path = SaveSlot + Suffix;
			if (!UGameplayStatics::DoesSaveGameExist(Path, 0)) { continue; }
			UGeneratedCampaignSave* Existing = Cast<UGeneratedCampaignSave>(UGameplayStatics::LoadGameFromSlot(Path, 0));
			if (!Existing || !Existing->Validate(Error) || Existing->Sequence > Sequence ||
				(Existing->Sequence == Sequence && Existing->Checksum != Checksum))
			{ Error = TEXT("Checkpoint changed externally or is incompatible; refusing to proceed."); return false; }
			FoundLatest |= Existing->Sequence == Sequence;
		}
		if (!FoundLatest) { Error = TEXT("Latest checkpoint disappeared; refusing to proceed."); return false; }
		return true;
	}

	bool ReadCheckpointPair(const FString& Base, UGeneratedCampaignSave*& Latest, FString& Error, const FGuid* ExpectedCampaign = nullptr)
	{
		Latest = nullptr;
		if (!CheckEvacuationMarker(Base, Error)) { return false; }
		for (const TCHAR* Suffix : { TEXT(".A"), TEXT(".B") })
		{
			const FString Slot = Base + Suffix;
			if (!UGameplayStatics::DoesSaveGameExist(Slot, 0)) { continue; }
			UGeneratedCampaignSave* Save = Cast<UGeneratedCampaignSave>(UGameplayStatics::LoadGameFromSlot(Slot, 0));
			if (!Save || !Save->Validate(Error))
			{ if (!Save) { Error = TEXT("Checkpoint is unreadable or belongs to an unsupported class."); } return false; }
			if (ExpectedCampaign && (Save->Schema < 5 || Save->CampaignId != *ExpectedCampaign))
			{ Error = TEXT("Manual slot belongs to a different campaign."); return false; }
			if (Latest && Save->Sequence == Latest->Sequence && Save->Checksum != Latest->Checksum)
			{ Error = TEXT("Conflicting checkpoint generations; refusing to restore."); return false; }
			if (!Latest || Save->Sequence > Latest->Sequence) { Latest = Save; }
		}
		return true;
	}
}

bool UGeneratedEvacuationIntent::Seal(FString& Error)
{
	Checksum = EvacuationIntentDigest(*this);
	return Validate(Error);
}

bool UGeneratedEvacuationIntent::Validate(FString& Error) const
{
	if (Version != 1 || !CampaignId.IsValid() || PreviousSequence < 1 || PreviousSequence == MAX_int32 ||
		DestinationSequence != PreviousSequence + 1 || PreviousChecksum.Len() != 40 || DestinationChecksum.Len() != 40 ||
		Checksum.Len() != 40 || Checksum != EvacuationIntentDigest(*this))
	{ Error = TEXT("Evacuation intent is invalid or unsupported."); return false; }
	Error.Empty(); return true;
}

bool AGeneratedCampaignGameMode::InspectPendingEvacuation(const FString& Slot, FEvacuationRecoveryInspection& Out, FString& Error)
{
	bool ValidSlot = !Slot.IsEmpty() && Slot.Len() <= 80;
	for (TCHAR C : Slot) { ValidSlot &= FChar::IsAlnum(C) || C == TEXT('_'); }
	if (!ValidSlot) { Error = TEXT("Invalid campaign slot for evacuation inspection."); return false; }
	UGeneratedEvacuationIntent* Intent = Cast<UGeneratedEvacuationIntent>(UGameplayStatics::LoadGameFromSlot(Slot + TEXT(".EvacuationPending"), 0));
	if (!Intent || !Intent->Validate(Error))
	{ if (!Intent) { Error = TEXT("Evacuation intent is missing, unreadable or unsupported."); } return false; }
	FEvacuationRecoveryInspection Result;
	const FString PreviousSlot = Slot + (Intent->PreviousSequence % 2 ? TEXT(".A") : TEXT(".B"));
	const FString DestinationSlot = Slot + (Intent->DestinationSequence % 2 ? TEXT(".A") : TEXT(".B"));
	auto Matches = [&](const FString& Path, int32 Sequence, const FString& Checksum)
	{
		UGeneratedCampaignSave* Save = Cast<UGeneratedCampaignSave>(UGameplayStatics::LoadGameFromSlot(Path, 0));
		FString ValidationError;
		return Save && Save->Validate(ValidationError) && Save->Schema >= 5 && Save->CampaignId == Intent->CampaignId &&
			Save->Sequence == Sequence && Save->Checksum == Checksum;
	};
	Result.PreviousMatches = UGameplayStatics::DoesSaveGameExist(PreviousSlot, 0) && Matches(PreviousSlot, Intent->PreviousSequence, Intent->PreviousChecksum);
	Result.DestinationPresent = UGameplayStatics::DoesSaveGameExist(DestinationSlot, 0);
	Result.DestinationMatches = Result.DestinationPresent && Matches(DestinationSlot, Intent->DestinationSequence, Intent->DestinationChecksum);
	UGeneratedEvacuationIntent* Current = Cast<UGeneratedEvacuationIntent>(UGameplayStatics::LoadGameFromSlot(Slot + TEXT(".EvacuationPending"), 0));
	if (!Current || !Current->Validate(Error) || Current->Checksum != Intent->Checksum)
	{ Error = TEXT("The evacuation intent changed during inspection."); return false; }
	Result.IntentChecksum = Intent->Checksum;
	Out = Result; Error.Empty(); return true;
}

UGeneratedCampaignSave::UGeneratedCampaignSave()
{
	Equipment.SetNum(int32(E_EquipmentSlot::ES_TotalCount));
}

bool UGeneratedCampaignSave::Seal(FString& Error)
{
	Checksum = SaveDigest(*this, Error);
	return !Checksum.IsEmpty();
}

bool UGeneratedCampaignSave::Validate(FString& Error)
{
	int32 Seed = 0;
	if ((Schema < 1 || Schema > 9) || Gold < 0 || (Schema < 7 && Gold != 0) || (Schema >= 5 && !CampaignId.IsValid()) || Sequence < 1 || Flags < 0 || Flags > 127 || !Recipe.GetSeed(Seed, Error) ||
		(Schema < 9 && ContainsDemolitionCharge(*this)) || LayoutHash.Len() != 40 || !PlayerTransform.IsValid() || ViewRotation.ContainsNaN() ||
		!FMath::IsFinite(Health) || Health <= 0 || Health > 100 || Inventory.Num() != (Schema == 1 ? 64 : UItemisationLibrary::BagCapacity(Equipment)))
	{
		Error = TEXT("Unsupported or invalid campaign save schema/state.");
		return false;
	}
	UItemCatalog* Catalog = UItemCatalog::CreateDefault(this);
	if (Schema < 6 && !PowerEquipment.IsEmpty()) { Error = TEXT("Power equipment requires save schema 6."); return false; }
	if (Schema >= 6 && (PowerEquipment.Num() != 2 || PowerEquipment[0].Instance.StoredEnergy != Energy))
	{ Error = TEXT("Invalid top-level physical power projection."); return false; }
	const float SavedCapacity = Schema >= 6 && PowerEquipment.Num() == 2 ? UItemisationLibrary::PowerCapacity(PowerEquipment[0]) : UItemisationLibrary::EvaluateEquipment(Equipment).Capacity;
	if (Schema >= 2 && (!Catalog->AcceptsFingerprint(ItemCatalogHash) || Equipment.Num() != int32(E_EquipmentSlot::ES_TotalCount) ||
		!FMath::IsFinite(Energy) || Energy < 0 || Energy > SavedCapacity ||
		!FMath::IsFinite(AttackWait) || AttackWait < 0 || AttackWait > 5 || !FMath::IsFinite(ReloadWait) || ReloadWait < 0 || ReloadWait > 1.5f))
	{ Error = TEXT("Incompatible item catalog, equipment layout or resources."); return false; }
	TSet<FGuid> ItemIds;
	auto CheckItem = [&](const F_InventoryItem& Item) -> bool
	{
		if (Item.ID.IsNone()) { return true; }
		Error.Empty();
		if (!Item.Icon || Item.Amount < 1 || Item.Amount > Item.MaxStackSize || !UItemisationLibrary::ValidateItem(Item, *Catalog, Error))
		{
			if (Error.IsEmpty()) { Error = TEXT("Invalid saved item metadata."); }
			Error = FString::Printf(TEXT("Saved item '%s' (tier %d): %s"), *Item.ID.ToString(), Item.Instance.Tier, *Error);
			return false;
		}
		if (!Item.Instance.Version)
		{
			const FString Id = Item.ID.ToString();
			if (Id != TEXT("GeneratedSupplies") && Id != TEXT("GeneratedSupplies0") && Id != TEXT("GeneratedSupplies1") && Id != TEXT("GeneratedSupplies2"))
			{ Error = TEXT("Unknown legacy item; checkpoint retained without substitution."); return false; }
			if (Item.ItemType != E_ItemType::IT_Misc || Item.Amount != 1) { Error = TEXT("Invalid legacy supply definition."); return false; }
		}
		else if (ItemIds.Contains(Item.Instance.Identity)) { Error = TEXT("Duplicate saved item instance."); return false; }
		else { ItemIds.Add(Item.Instance.Identity); }
		return true;
	};
	if (Schema == 2)
	{
		for (int32 Slot = 0; Slot < Equipment.Num(); ++Slot)
		{
			const F_InventoryItem& Item = Equipment[Slot];
			if (!CheckItem(Item) || (!Item.ID.IsNone() && (!Item.Instance.Version || int32(Item.EquipmentSlot) != Slot)))
			{ if (Error.IsEmpty()) { Error = TEXT("Saved equipment occupies an incompatible slot."); } return false; }
		}
	}
	else if (Schema >= 3)
	{
		if (Squad.Num() != 4 || ControlledSlot < 0 || ControlledSlot >= 4)
		{ Error = TEXT("A checkpoint must contain four droids and a valid controlled slot."); return false; }
		TSet<FGuid> DroidIds;
		for (int32 Index = 0; Index < Squad.Num(); ++Index)
		{
			const FGeneratedDroidSave& Droid = Squad[Index];
			if (Droid.Slot != Index || !Droid.DroidId.IsValid() || DroidIds.Contains(Droid.DroidId) || !Droid.Transform.IsValid() ||
				!FMath::IsFinite(Droid.Health) || Droid.Health < 0 || Droid.Health > 100 ||
				(Index == ControlledSlot && Droid.Health <= 0) || Droid.Inventory.Num() != UItemisationLibrary::BagCapacity(Droid.Equipment) ||
				Droid.Equipment.Num() != int32(E_EquipmentSlot::ES_TotalCount) || !FMath::IsFinite(Droid.Energy) ||
				Droid.Energy < 0 || Droid.Energy > (Schema >= 6 && Droid.PowerEquipment.Num() == 2 ? UItemisationLibrary::PowerCapacity(Droid.PowerEquipment[0]) : UItemisationLibrary::EvaluateEquipment(Droid.Equipment).Capacity) ||
				!FMath::IsFinite(Droid.AttackWait) || Droid.AttackWait < 0 || Droid.AttackWait > 5 ||
				!FMath::IsFinite(Droid.ReloadWait) || Droid.ReloadWait < 0 || Droid.ReloadWait > 1.5f)
			{ Error = TEXT("Invalid droid identity, state, inventory or resources."); return false; }
			DroidIds.Add(Droid.DroidId);
			if (Schema >= 6)
			{
				if (Droid.PowerEquipment.Num() != 2 || Droid.Energy != Droid.PowerEquipment[0].Instance.StoredEnergy)
				{ Error = TEXT("Physical battery state does not match saved droid energy."); return false; }
				for (int32 PowerSlot = 0; PowerSlot < 2; ++PowerSlot)
				{
					const F_InventoryItem& Item = Droid.PowerEquipment[PowerSlot];
					if (!CheckItem(Item) || (!Item.ID.IsNone() && UItemisationLibrary::PowerKind(Item) != PowerSlot))
					{ if (Error.IsEmpty()) { Error = TEXT("Invalid physical power equipment slot."); } return false; }
				}
			}
			else if (!Droid.PowerEquipment.IsEmpty()) { Error = TEXT("Power equipment requires schema 6."); return false; }
			for (int32 Slot = 0; Slot < Droid.Equipment.Num(); ++Slot)
			{
				const F_InventoryItem& Item = Droid.Equipment[Slot];
				if (!CheckItem(Item) || (!Item.ID.IsNone() && (!Item.Instance.Version || int32(Item.EquipmentSlot) != Slot)))
				{ if (Error.IsEmpty()) { Error = TEXT("Droid equipment occupies an incompatible slot."); } return false; }
			}
			for (const F_InventoryItem& Item : Droid.Inventory) { if (!CheckItem(Item)) { return false; } }
		}
	}
	TSet<int32> Ids;
	for (const FGeneratedEntitySave& Entity : Entities)
	{
		const int32 Id = Entity.Type * 10000 + Entity.Id;
		if (Entity.Type < 0 || Entity.Type > (Schema >= 2 ? 4 : 3) || Entity.Id < 0 || Entity.Id >= 10000 || Ids.Contains(Id) ||
			!Entity.Transform.IsValid() || !FMath::IsFinite(Entity.Health) || Entity.Health < 0 || Entity.Health > 100 ||
			!FMath::IsFinite(Entity.Travel) || Entity.Travel < 0 || Entity.Travel > 1 ||
			!FMath::IsFinite(Entity.Target) || Entity.Target < 0 || Entity.Target > 1)
		{
			Error = TEXT("Invalid or duplicate saved entity.");
			return false;
		}
		Ids.Add(Id);
		if (Schema >= 2 && (Entity.Type == 1 || Entity.Type == 4))
		{
			if (Entity.Item.ID.IsNone()) { Error = TEXT("Saved pickup has no definition."); return false; }
			if (!Entity.Used && !CheckItem(Entity.Item)) { return false; }
		}
		if (Schema >= 7 && Entity.Type == 2 && Entity.Health > 0)
		{
			if (!Entity.Item.Instance.Version || !CheckItem(Entity.Item)) { if (Error.IsEmpty()) { Error = TEXT("Live enemy reward is invalid."); } return false; }
		}
	}
	if (Schema < 3) for (const F_InventoryItem& Item : Inventory)
	{
		if (Schema == 1 && Item.Instance.Version) { Error = TEXT("Legacy checkpoint contains unsupported item instances."); return false; }
		if (!CheckItem(Item)) { return false; }
	}
	if ((Schema < 7 && !ShopStock.IsEmpty()) || ShopStock.Num() > 128) { Error = TEXT("Invalid shop stock schema or capacity."); return false; }
	for (const FGeneratedShopEntry& Entry : ShopStock)
	{
		if (!Entry.Item.Instance.Version || Entry.Item.ID.IsNone() || Entry.Price != (Entry.Buyback ? FGeneratedEconomy::BuyPrice(Entry.Item) / 2 : FGeneratedEconomy::BuyPrice(Entry.Item)) || !CheckItem(Entry.Item))
		{ if (Error.IsEmpty()) { Error = TEXT("Invalid shop item or price."); } return false; }
	}
	if ((Schema < 8 && !Chests.IsEmpty()) || Chests.Num() > 64)
	{ Error = TEXT("Invalid chest schema or chest count."); return false; }
	TSet<int32> ChestIds;
	for (const FGeneratedChestSave& Chest : Chests)
	{
		if (Chest.Id < 0 || Chest.Id >= 10000 || ChestIds.Contains(Chest.Id) || Chest.Items.Num() != 16)
		{ Error = TEXT("Invalid chest identity or capacity."); return false; }
		ChestIds.Add(Chest.Id);
		for (const F_InventoryItem& Item : Chest.Items) { if (!CheckItem(Item)) { return false; } }
	}
	if (Schema >= 4)
	{
		TArray<F_InventoryItem> WorldItems;
		for (const FGeneratedEntitySave& Entity : Entities)
		{
			if ((!Entity.Used && (Entity.Type == 1 || Entity.Type == 4)) || (Schema >= 7 && Entity.Type == 2 && Entity.Health > 0)) { WorldItems.Add(Entity.Item); }
		}
		for (const FGeneratedShopEntry& Entry : ShopStock) { WorldItems.Add(Entry.Item); }
		for (const FGeneratedChestSave& Chest : Chests) { WorldItems.Append(Chest.Items); }
		if (!FDroidGuestTransferRules::ValidateLedger(Squad, GuestTransfers, GuestReceipts, WorldItems, *Catalog, Error)) { return false; }
	}
	else if (!GuestTransfers.IsEmpty() || !GuestReceipts.IsEmpty())
	{ Error = TEXT("Unsupported guest journal on legacy checkpoint."); return false; }
	if (Schema < 5 && (CampaignId.IsValid() || !GuestCancellations.IsEmpty()))
	{ Error = TEXT("Unsupported campaign identity on legacy checkpoint."); return false; }
	if (Schema >= 5)
	{
		if (GuestCancellations.Num() > 256) { Error = TEXT("Guest cancellation journal is full."); return false; }
		TSet<FGuid> Cancelled;
		for (const FDroidCancellationReceipt& Entry : GuestCancellations)
		{
			if (Entry.CampaignId != CampaignId || !Entry.ProfileId.IsValid() || !Entry.TransferId.IsValid() || !Entry.DroidId.IsValid() || Cancelled.Contains(Entry.TransferId) ||
				GuestTransfers.ContainsByPredicate([&](const FDroidGuestTransfer& T) { return T.TransferId == Entry.TransferId; }) ||
				GuestReceipts.ContainsByPredicate([&](const FDroidReturnReceipt& R) { return R.TransferId == Entry.TransferId; }))
			{ Error = TEXT("Invalid or conflicting guest cancellation journal."); return false; }
			Cancelled.Add(Entry.TransferId);
		}
		for (const FDroidReturnReceipt& Receipt : GuestReceipts)
		{ if (Receipt.CampaignId.IsValid() && Receipt.CampaignId != CampaignId) { Error = TEXT("Return receipt belongs to a different campaign."); return false; } }
	}
	const FString Digest = SaveDigest(*this, Error);
	const bool LegacyMatch = Schema == 1 && !Digest.IsEmpty() &&
		(Checksum == SaveDigest(*this, Error, 1) || Checksum == SaveDigest(*this, Error, 2));
	if (Digest.IsEmpty() || (Checksum != Digest && !LegacyMatch))
	{
		Error = TEXT("Campaign save checksum failed. The previous save has not been overwritten.");
		return false;
	}
	return true;
}

bool UGeneratedCampaignSave::Migrate(FString& Error)
{
	if (!Validate(Error)) { return false; }
	if (Schema >= 2) { return true; }
	UItemCatalog* Catalog = UItemCatalog::CreateDefault(this);
	F_InventoryItem Starter;
	Error.Empty();
	if (!UItemisationLibrary::RollItem(Catalog, TEXT("Weapon.Knuckle-Duster"), 0, 1, E_Quality::Q_Common, Starter, Error))
	{ Error = TEXT("Legacy starter Weapon.Knuckle-Duster tier 1: ") + Error; return false; }
	Equipment.Init(F_InventoryItem(), int32(E_EquipmentSlot::ES_TotalCount));
	Equipment[int32(E_EquipmentSlot::ES_Weapon)] = Starter;
	ItemCatalogHash = Catalog->Fingerprint(); Energy = 100; AttackWait = ReloadWait = 0;
	// Unused legacy world pickups retain their original supply definitions.
	for (FGeneratedEntitySave& Entity : Entities)
	{
		if (Entity.Type != 1) { continue; }
		Entity.Item.ID = TEXT("GeneratedSupplies0"); Entity.Item.Name = TEXT("Legacy supplies");
		Entity.Item.Icon = Catalog->Definitions[0].Icon; Entity.Item.WorldMesh = Catalog->Definitions[0].Mesh;
	}
	Schema = 2;
	return Seal(Error) && Validate(Error);
}

AGeneratedCampaignGameMode::AGeneratedCampaignGameMode()
{
	PrimaryActorTick.bCanEverTick = true;
	DefaultPawnClass = AGeneratedCampaignPlayer::StaticClass();
	PlayerControllerClass = AGeneratedCampaignController::StaticClass();
	GameStateClass = AGeneratedCampaignWorldState::StaticClass();
	HUDClass = AGeneratedCampaignHUD::StaticClass();
	EnemyClass = AGeneratedLevelEnemy::StaticClass();
	LootClass = AGeneratedLevelLoot::StaticClass();
	ControlClass = AGeneratedLevelControl::StaticClass();
	ChargingPointClass = AGeneratedChargingPoint::StaticClass();
	ShopClass = AGeneratedShopTerminal::StaticClass();
	ChestClass = AGeneratedChest::StaticClass();
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Floor(TEXT("/Game/StarterBundle/ModularScifiHallways/Meshes/SM_Hall_Floor_Main.SM_Hall_Floor_Main"));
	DefaultFloor = Floor.Object;
}

AGeneratedCampaignController* AGeneratedCampaignGameMode::PlayerController() const
{
	return Cast<AGeneratedCampaignController>(UGameplayStatics::GetPlayerController(this, 0));
}

void AGeneratedCampaignGameMode::Report(const FString& Error)
{
	LastError = Error;
	if (AGeneratedCampaignController* PC = PlayerController()) { PC->Message(Error, true); }
	else { UE_LOG(LogTemp, Error, TEXT("Generated campaign: %s"), *Error); }
}

bool AGeneratedCampaignGameMode::CanPublishCandidate(const FLevelLayout& Layout)
{
	if (GetNetMode() == NM_Standalone) { return true; }
	const AGeneratedCampaignWorldState* State = GetWorld()->GetGameState<AGeneratedCampaignWorldState>();
	if (!State || !ItemCatalog || State->WorldDescriptor.Epoch < 0 || State->WorldDescriptor.Epoch == MAX_int32 ||
		Layout.Hash.Len() != 40 || ItemCatalog->Fingerprint().Len() != 40)
	{ LastError = TEXT("Campaign world identity is unavailable or its epoch is exhausted."); return false; }
	return FLevelArchitect::Validate(Layout, LastError);
}

bool AGeneratedCampaignGameMode::PublishCandidate(AGeneratedLevel* Level)
{
	if (!IsValid(Level) || !Level->bReady) { LastError = TEXT("Campaign structural level is not ready."); return false; }
	if (!CanPublishCandidate(Level->Layout)) { return false; }
	if (GetNetMode() == NM_Standalone) { return true; }
	Level->bAlwaysRelevant = true;
	Level->SetReplicates(true);
	AGeneratedCampaignWorldState* State = GetWorld()->GetGameState<AGeneratedCampaignWorldState>();
	if (!State->PublishWorld(Level, ItemCatalog->Fingerprint(), LastError)) { return false; }
	State->WorldDescriptor.CampaignId = CampaignId; State->ForceNetUpdate();
	UpdateNetworkClaims();
	return true;
}

void AGeneratedCampaignGameMode::PreLogin(const FString& Options, const FString& Address, const FUniqueNetIdRepl& UniqueId, FString& ErrorMessage)
{
	Super::PreLogin(Options, Address, UniqueId, ErrorMessage);
	if (ErrorMessage.IsEmpty() && SessionEnding) { ErrorMessage = TEXT("The host is ending this session."); }
	if (ErrorMessage.IsEmpty() && GetNumPlayers() >= 4) { ErrorMessage = TEXT("The four-droid squad is full."); }
}

void AGeneratedCampaignGameMode::ReleaseNetworkGuest(AGeneratedCampaignController* PC)
{
	if (!PC) { return; }
	const bool HadReservation = PC->AcceptedGuestTransfer.IsValid() && GuestTransfers.ContainsByPredicate([PC](const FDroidGuestTransfer& Transfer)
	{ return Transfer.TransferId == PC->AcceptedGuestTransfer && Transfer.ProfileId == PC->AcceptedGuestProfile; });
	PC->GuestOfferProfile = nullptr; PC->GuestOfferControlledDroid.Invalidate(); PC->GuestOfferEpoch = 0; PC->GuestOfferResumeOnly = false;
	PC->AcceptedGuestProfile.Invalidate(); PC->AcceptedGuestTransfer.Invalidate();
	AGeneratedCampaignPlayer* Droid = Cast<AGeneratedCampaignPlayer>(PC->GetPawn());
	if (Droid && Squad.Contains(Droid))
	{
		CancelDroidLift(Droid); Droid->ResetMovement(); PC->UnPossess();
		if (Droid->Health > 0) { Droid->GetCharacterMovement()->SetMovementMode(MOVE_Walking); }
		Droid->SpawnDefaultController();
	}
	if (HadReservation && !SaveCampaign())
	{
		UE_LOG(LogTemp, Warning, TEXT("Guest disconnect checkpoint was not verified; prior checkpoint is retained: %s"), *LastError);
	}
}

void AGeneratedCampaignGameMode::Logout(AController* Exiting)
{
	if (GetNetMode() != NM_Standalone && Exiting)
	{
		if (AGeneratedCampaignController* PC = Cast<AGeneratedCampaignController>(Exiting)) { ReleaseNetworkGuest(PC); }
	}
	Super::Logout(Exiting);
}

void AGeneratedCampaignGameMode::UpdateNetworkClaims()
{
	if (GetNetMode() == NM_Standalone || Squad.Num() != 4) { return; }
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		AGeneratedCampaignController* PC = Cast<AGeneratedCampaignController>(It->Get());
		if (!PC || PC->IsLocalController()) { continue; }
		AGeneratedCampaignPlayer* Droid = Cast<AGeneratedCampaignPlayer>(PC->GetPawn());
		if (PC->LeaveApproved || !PC->IsWorldReady() || AwaitingNavigation)
		{
			if (Droid) { Droid->ResetMovement(); Droid->GetCharacterMovement()->DisableMovement(); }
			continue;
		}
		if (Droid)
		{
			if (Droid->Health > 0 && Droid->GetCharacterMovement()->MovementMode == MOVE_None) { Droid->GetCharacterMovement()->SetMovementMode(MOVE_Walking); }
			continue;
		}
		if (PC->GuestOfferProfile || PC->AcceptedGuestTransfer.IsValid()) { continue; }
		for (int32 Slot = 0; Slot < Squad.Num(); ++Slot)
		{
			const AGeneratedCampaignPlayer* Candidate = Squad[Slot];
			if (Candidate && Candidate->Health > 0 && (!Candidate->GetController() || Candidate->GetController()->IsA<AAIController>()) && SwitchDroid(PC, Slot)) { break; }
		}
	}
}

FTransform AGeneratedCampaignGameMode::Entrance(const AGeneratedLevel& Level) const
{
	return FTransform(FRotator::ZeroRotator, Level.GetActorTransform().TransformPosition(FVector(Level.Layout.Rooms[0].Center) + FVector(0, 0, 90)));
}

bool AGeneratedCampaignGameMode::ValidateFreshCampaignSlot(const FString& Slot, FString& Error)
{
	Error.Empty();
	if (Slot.IsEmpty() || Slot.Len() > 80)
	{
		Error = TEXT("FreshCampaign requires an explicit CampaignSlot of 1-80 letters, digits, or underscores.");
		return false;
	}
	for (TCHAR C : Slot)
	{
		if (!FChar::IsAlnum(C) && C != TEXT('_'))
		{
			Error = TEXT("FreshCampaign requires an explicit CampaignSlot of 1-80 letters, digits, or underscores.");
			return false;
		}
	}
	auto HasPair = [](const FString& Base)
	{ return UGameplayStatics::DoesSaveGameExist(Base + TEXT(".A"), 0) || UGameplayStatics::DoesSaveGameExist(Base + TEXT(".B"), 0) || UGameplayStatics::DoesSaveGameExist(Base + TEXT(".EvacuationPending"), 0); };
	bool Exists = HasPair(Slot);
	for (int32 Index = 1; Index <= 10 && !Exists; ++Index) { Exists = HasPair(Slot + FString::Printf(TEXT(".Manual%02d"), Index)); }
	for (int32 Index = 1; Index <= 3 && !Exists; ++Index) { Exists = HasPair(Slot + FString::Printf(TEXT(".Auto%02d"), Index)); }
	if (Exists)
	{
		Error = TEXT("FreshCampaign refuses an existing checkpoint or save archive; choose a different CampaignSlot.");
		return false;
	}
	return true;
}

void AGeneratedCampaignGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	StartupError.Empty();
	ON_SCOPE_EXIT { StartupError = ErrorMessage; };
	Super::InitGame(MapName, Options, ErrorMessage);
	if (!ErrorMessage.IsEmpty()) { return; }
	const FString Slot = UGameplayStatics::ParseOption(Options, TEXT("CampaignSlot"));
	FreshCampaignRequested = UGameplayStatics::HasOption(Options, TEXT("FreshCampaign"));
	GeneratorRoomPrototype = UGameplayStatics::HasOption(Options, TEXT("GeneratorRoomPrototype"));
	if (GeneratorRoomPrototype && !FreshCampaignRequested) { ErrorMessage = TEXT("GeneratorRoomPrototype requires FreshCampaign and an unused explicit CampaignSlot."); return; }
	if (FreshCampaignRequested || !Slot.IsEmpty()) { SaveSlot = Slot; }
	if (FreshCampaignRequested && !ValidateFreshCampaignSlot(SaveSlot, ErrorMessage)) { return; }
	StartSquadSmoke = UGameplayStatics::HasOption(Options, TEXT("SquadSmoke"));
#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
	AllowListenTest = UGameplayStatics::HasOption(Options, TEXT("SquadListenTest")) && Slot.StartsWith(TEXT("SquadNetTest_")) && Slot.Len() > 13;
	if (UGameplayStatics::HasOption(Options, TEXT("SquadListenTest")) && !AllowListenTest)
	{ ErrorMessage = TEXT("SquadListenTest requires an explicit isolated SquadNetTest_ campaign slot."); return; }
	if (FParse::Param(FCommandLine::Get(), TEXT("EscapeMovementSmoke")) &&
		(!FreshCampaignRequested || !Slot.StartsWith(TEXT("EscapeMovementAcceptance_")) || Slot.Len() <= 25))
	{ ErrorMessage = TEXT("EscapeMovementSmoke requires a fresh isolated EscapeMovementAcceptance_ campaign slot."); UE_LOG(LogTemp, Error, TEXT("EscapeMovementSmoke FAIL: %s"), *ErrorMessage); FPlatformMisc::RequestExit(false); return; }
	const FString PlantSmokePrefix(TEXT("DemPlantSmoke"));
	if (FParse::Param(FCommandLine::Get(), TEXT("DemolitionPlantSmoke")) &&
		(!FreshCampaignRequested || !GeneratorRoomPrototype || !Slot.StartsWith(PlantSmokePrefix) || Slot.Len() <= PlantSmokePrefix.Len()))
	{ ErrorMessage = TEXT("DemolitionPlantSmoke requires a fresh isolated DemPlantSmoke slot and GeneratorRoomPrototype."); UE_LOG(LogTemp, Error, TEXT("DemolitionPlantSmoke FAIL: %s"), *ErrorMessage); FPlatformMisc::RequestExit(false); return; }
	FString EvacuationPhase;
	if (FParse::Value(FCommandLine::Get(), TEXT("EvacuationCommitSmoke="), EvacuationPhase))
	{
		const bool Exists = UGameplayStatics::DoesSaveGameExist(SaveSlot + TEXT(".A"), 0) || UGameplayStatics::DoesSaveGameExist(SaveSlot + TEXT(".B"), 0);
		const bool MarkerExists = UGameplayStatics::DoesSaveGameExist(SaveSlot + TEXT(".EvacuationPending"), 0);
		const bool PlantSmoke = FParse::Param(FCommandLine::Get(), TEXT("DemolitionPlantSmoke"));
		const bool Writing = EvacuationPhase == TEXT("write") || EvacuationPhase == TEXT("pending");
		if (!Slot.StartsWith(PlantSmokePrefix) || Slot.Len() <= PlantSmokePrefix.Len() ||
			(!Writing && EvacuationPhase != TEXT("restore") && EvacuationPhase != TEXT("inspect")) || FParse::Param(FCommandLine::Get(), TEXT("DemolitionPlantExpirySmoke")) ||
			(Writing ? (!FreshCampaignRequested || !GeneratorRoomPrototype || !PlantSmoke || Exists || MarkerExists) :
				(FreshCampaignRequested || PlantSmoke || !Exists || (EvacuationPhase == TEXT("inspect") ? !MarkerExists : MarkerExists))))
		{ ErrorMessage = TEXT("EvacuationCommitSmoke requires an isolated DemPlantSmoke slot and valid phase."); UE_LOG(LogTemp, Error, TEXT("EvacuationCommitSmoke FAIL: %s"), *ErrorMessage); FPlatformMisc::RequestExit(false); return; }
	}
	FString DemolitionPhase;
	if (FParse::Value(FCommandLine::Get(), TEXT("DemolitionItemSmoke="), DemolitionPhase))
	{
		const FString Prefix(TEXT("DemolitionAcceptance_"));
		const bool Exists = UGameplayStatics::DoesSaveGameExist(SaveSlot + TEXT(".A"), 0) || UGameplayStatics::DoesSaveGameExist(SaveSlot + TEXT(".B"), 0);
		if (!Slot.StartsWith(Prefix) || Slot.Len() <= Prefix.Len() || (DemolitionPhase != TEXT("write") && DemolitionPhase != TEXT("restore")) ||
			(DemolitionPhase == TEXT("write") ? (!FreshCampaignRequested || Exists) : (FreshCampaignRequested || !Exists)))
		{ ErrorMessage = TEXT("DemolitionItemSmoke requires an isolated DemolitionAcceptance_ slot, fresh for write and existing for restore."); UE_LOG(LogTemp, Error, TEXT("DemolitionItemSmoke FAIL: %s"), *ErrorMessage); FPlatformMisc::RequestExit(false); return; }
	}
	FString EconomyPhase;
	if (FParse::Value(FCommandLine::Get(), TEXT("EconomySmoke="), EconomyPhase))
	{
		const bool Exists = UGameplayStatics::DoesSaveGameExist(SaveSlot + TEXT(".A"), 0) || UGameplayStatics::DoesSaveGameExist(SaveSlot + TEXT(".B"), 0);
		if (!Slot.StartsWith(TEXT("EconomyAcceptance_")) || Slot.Len() <= 18 || (EconomyPhase != TEXT("write") && EconomyPhase != TEXT("restore")) || (EconomyPhase == TEXT("write") ? Exists : !Exists))
		{ ErrorMessage = TEXT("EconomySmoke requires an explicit unique EconomyAcceptance_ slot: write must be new, restore must exist."); UE_LOG(LogTemp, Error, TEXT("EconomySmoke FAIL: %s"), *ErrorMessage); FPlatformMisc::RequestExit(false); return; }
	}
	FString ManualPhase;
	if (FParse::Value(FCommandLine::Get(), TEXT("ManualSaveSmoke="), ManualPhase))
	{
		const bool Exists = UGameplayStatics::DoesSaveGameExist(SaveSlot + TEXT(".A"), 0) || UGameplayStatics::DoesSaveGameExist(SaveSlot + TEXT(".B"), 0);
		const bool Writing = ManualPhase == TEXT("write") || ManualPhase == TEXT("auto") || ManualPhase == TEXT("browser");
		if (!Slot.StartsWith(TEXT("ManualAcceptance_")) || Slot.Len() <= 17 || (!Writing && ManualPhase != TEXT("restore") && ManualPhase != TEXT("autorestore") && ManualPhase != TEXT("browserrestore")) || (Writing ? Exists : !Exists))
		{ ErrorMessage = TEXT("ManualSaveSmoke requires an isolated ManualAcceptance_ slot and valid phase."); UE_LOG(LogTemp, Error, TEXT("ManualSaveSmoke FAIL: %s"), *ErrorMessage); FPlatformMisc::RequestExit(false); return; }
	}
	FString SettingsPhase;
	if (FParse::Value(FCommandLine::Get(), TEXT("CampaignSettingsSmoke="), SettingsPhase))
	{
		const bool Exists = UGameplayStatics::DoesSaveGameExist(SaveSlot + TEXT(".A"), 0) || UGameplayStatics::DoesSaveGameExist(SaveSlot + TEXT(".B"), 0);
		const FString SettingsSlot = SaveSlot + TEXT(".Settings");
		const bool SettingsExist = UGameplayStatics::DoesSaveGameExist(SettingsSlot + TEXT(".A"), 0) || UGameplayStatics::DoesSaveGameExist(SettingsSlot + TEXT(".B"), 0);
		if (!Slot.StartsWith(TEXT("SettingsAcceptance_")) || Slot.Len() <= 19 || (SettingsPhase != TEXT("write") && SettingsPhase != TEXT("restore")) ||
			(SettingsPhase == TEXT("write") ? (!FreshCampaignRequested || Exists || SettingsExist) : (FreshCampaignRequested || !Exists || !SettingsExist)))
		{ ErrorMessage = TEXT("CampaignSettingsSmoke requires an isolated SettingsAcceptance_ slot and valid phase."); UE_LOG(LogTemp, Error, TEXT("CampaignSettingsSmoke FAIL: %s"), *ErrorMessage); FPlatformMisc::RequestExit(false); return; }
		AutosaveSettings = FCampaignAutosaveSettingsStore(SettingsSlot);
	}
#endif
	bool ValidSlot = !SaveSlot.IsEmpty() && SaveSlot.Len() <= 80;
	for (TCHAR C : SaveSlot) { ValidSlot &= FChar::IsAlnum(C) || C == TEXT('_'); }
	if (!ValidSlot)
	{
		ErrorMessage = TEXT("CampaignSlot must contain 1-80 letters, digits, or underscores.");
	}
}

void AGeneratedCampaignGameMode::StartPlay()
{
	Super::StartPlay();
	if (!StartupError.IsEmpty()) { Report(StartupError); return; }
	if (GetNetMode() != NM_Standalone && !(GetNetMode() == NM_ListenServer && AllowListenTest))
	{
		Report(TEXT("Generated campaign multiplayer is disabled outside the explicit development listen test."));
		return;
	}
	if (GetNetMode() == NM_ListenServer) { UE_LOG(LogTemp, Warning, TEXT("EXPERIMENTAL SquadListenTest enabled; do not use valuable profiles or saves.")); }
	if (FreshCampaignRequested && !ValidateFreshCampaignSlot(SaveSlot, LastError)) { Report(LastError); return; }
#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
	FString EvacuationSmokePhase;
	if (FParse::Value(FCommandLine::Get(), TEXT("EvacuationCommitSmoke="), EvacuationSmokePhase) && EvacuationSmokePhase == TEXT("inspect"))
	{
		FEvacuationRecoveryInspection Inspection; FString Error;
		if (GetNetMode() == NM_Standalone && InspectPendingEvacuation(SaveSlot, Inspection, Error) && Inspection.PreviousMatches && Inspection.DestinationPresent && Inspection.DestinationMatches)
		{ UE_LOG(LogTemp, Display, TEXT("EvacuationCommitSmoke inspect PASS: both checkpoint identities match the intent.")); }
		else { UE_LOG(LogTemp, Error, TEXT("EvacuationCommitSmoke FAIL: pending checkpoint inspection failed: %s"), *Error); }
		FPlatformMisc::RequestExit(false); return;
	}
#endif
	if (!CheckEvacuationMarker(SaveSlot, LastError)) { Report(LastError); return; }
	if (GetNetMode() == NM_Standalone)
	{
		AutosaveMinutes = 10;
		FString SettingsError;
		if (!AutosaveSettings.Load(AutosaveMinutes, SettingsError))
		{
			UE_LOG(LogTemp, Error, TEXT("%s Using the default 10-minute interval for this session."), *SettingsError);
			Report(SettingsError + TEXT(" Using the default 10-minute interval for this session."));
		}
	}
	if (!DefaultPawnClass || !DefaultPawnClass->IsChildOf(AGeneratedCampaignPlayer::StaticClass()) ||
		!EnemyClass || !LootClass || !ControlClass || !ChargingPointClass || !ShopClass || !ChestClass)
	{ Report(TEXT("Campaign actor classes must specify a campaign droid and all generated actor classes.")); return; }
	FActorSpawnParameters Parameters;
	Parameters.Owner = this;
	Builder = GetWorld()->SpawnActor<ALevelBuilder>(Parameters);
	if (!Builder) { Report(TEXT("Cannot create level builder.")); return; }
	if (!Catalog) { Catalog = ULevelModuleCatalog::CreateSciFi(this, DefaultFloor); }
	if (!Catalog) { Report(TEXT("The calibrated sci-fi floor kit is missing or incompatible.")); return; }
	Builder->Catalog = Catalog;
	Builder->Settings = Settings;
	ItemCatalog = UItemCatalog::CreateDefault(this);
	if (!ItemCatalog->Validate(LastError)) { Report(LastError); return; }
	if (ItemPresentation && !ItemPresentation->Validate(*ItemCatalog, LastError)) { Report(LastError); return; }
	if (UGameplayStatics::DoesSaveGameExist(SaveSlot + TEXT(".A"), 0) || UGameplayStatics::DoesSaveGameExist(SaveSlot + TEXT(".B"), 0))
	{
		if (FreshCampaignRequested) { Report(TEXT("FreshCampaign refuses an existing checkpoint; choose a different CampaignSlot.")); return; }
		LoadCampaign();
		return;
	}
	if (!FLevelArchitect::ApproveMission(1, Settings, *Catalog, Approved, LastError, GeneratorRoomPrototype ? 2 : 1)) { Report(LastError); return; }
	AGeneratedLevel* Level = Builder->BuildCandidate(Approved[0]);
	if (!Level) { Report(Builder->LastError); return; }
	if (!Populate(Level)) { Level->Destroy(); Report(LastError); return; }
	if (!PublishCandidate(Level)) { Level->Destroy(); Report(LastError); return; }
	Builder->Commit(Level);
	AwaitingNavigation = true;
}

bool AGeneratedCampaignGameMode::ChangeAutosaveInterval(FString& Error)
{
	if (GetNetMode() != NM_Standalone) { Error = TEXT("Autosave settings require a standalone campaign."); return false; }
	const int32 Next = AutosaveMinutes == 5 ? 10 : AutosaveMinutes == 10 ? 15 : AutosaveMinutes == 15 ? 30 : 5;
	if (!AutosaveSettings.Save(Next, Error)) { return false; }
	AutosaveMinutes = Next;
	return true;
}

void AGeneratedCampaignGameMode::RestartPlayer(AController* Controller)
{
	if (!Builder || !Builder->CurrentLevel || AwaitingNavigation) { return; }
	if (GetNetMode() != NM_Standalone && Controller && !Controller->IsLocalController()) { return; }
	RestartPlayerAtTransform(Controller, Entrance(*Builder->CurrentLevel));
}

void AGeneratedCampaignGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!StartupError.IsEmpty()) { return; }
	UpdateNetworkClaims();
#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
	TickListenSmoke();
	TickEscapeMovementSmoke();
	TickDemolitionPlantSmoke();
#endif
	if (IsEscapeArmed() && !PlantedDemolitionCharge.ID.IsNone() && FMath::IsFinite(DeltaSeconds) && DeltaSeconds > 0)
	{
		FString Error;
		if (!EscapeCountdown.Advance(DeltaSeconds, Error)) { Report(Error); }
		else if (EscapeCountdown.GetState() == EBaseEscapeCountdownState::Detonated)
		{
			SquadAtDetonation.Empty(); EntrancePresenceAtDetonation.Empty(); ControlledDroidAtDetonation.Invalidate(); ControlledHealthAtDetonation = 0; DetonationAssessment = FBaseDetonationAssessment(); HasDetonationPresence = false;
			const AGeneratedCampaignController* PC = PlayerController();
			AGeneratedCampaignPlayer* Controlled = PC ? Cast<AGeneratedCampaignPlayer>(PC->GetPawn()) : nullptr;
			TArray<FGuid> Present, Roster;
			FBaseDetonationAssessment Assessment;
			if (!IsValid(Controlled) || !Squad.Contains(Controlled) || !PC->ControlsDroid(Controlled->DroidId) || !FMath::IsFinite(Controlled->Health))
			{ Error = TEXT("The controlled droid is unavailable or invalid."); }
			else if (AssessEntrancePresence(Present, Error))
			{
				for (const AGeneratedCampaignPlayer* Droid : Squad) { Roster.Add(Droid->DroidId); }
				if (FBaseDetonationAssessment::Evaluate(Roster, Present, Controlled->DroidId, Controlled->Health, Assessment, Error))
				{
					SquadAtDetonation = MoveTemp(Roster); EntrancePresenceAtDetonation = MoveTemp(Present);
					ControlledDroidAtDetonation = Controlled->DroidId; ControlledHealthAtDetonation = Controlled->Health;
					DetonationAssessment = MoveTemp(Assessment); HasDetonationPresence = true;
				}
			}
			if (!HasDetonationPresence) { Report(TEXT("Cannot assess entrance at detonation: ") + Error); }
		}
	}
	if (!IsEscapeArmed()) { EscapeLiftApproaches.Empty(); }
	if (GetNetMode() == NM_Standalone && !AwaitingNavigation && EscapeCountdown.CanSave() && Builder && Builder->CurrentLevel && CampaignId.IsValid() && PlayerController() && FMath::IsFinite(DeltaSeconds) && DeltaSeconds > 0)
	{
		AutosaveElapsed += DeltaSeconds;
		const float Interval = float(AutosaveMinutes * 60);
		if (AutosaveElapsed >= Interval)
		{ AutosaveElapsed = SaveAutosave() ? 0.f : FMath::Max(0.f, Interval - 30.f); }
	}
	if (!AwaitingNavigation || !Builder || !Builder->CurrentLevel) { return; }
	const float PreviousWait = NavigationWait;
	if (FMath::IsFinite(DeltaSeconds) && DeltaSeconds > 0) { NavigationWait += DeltaSeconds; }
	UNavigationSystemV1* Navigation = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	const ALevelNavigationData* NavData = Navigation ? Cast<ALevelNavigationData>(Navigation->GetDefaultNavDataInstance(FNavigationSystem::DontCreate)) : nullptr;
	AGeneratedLevel* CurrentLevel = Builder->CurrentLevel;
	FNavLocation Floor;
	const FVector EntrancePoint = CurrentLevel->Layout.Rooms.IsEmpty() ? FVector::ZeroVector : Entrance(*CurrentLevel).GetLocation();
	const bool Ready = Navigation && NavData && NavData->IsRegistered() && NavData->SupportsRuntimeGeneration() &&
		!Navigation->IsNavigationBuildInProgress() && !CurrentLevel->Layout.Rooms.IsEmpty() &&
		Navigation->ProjectPointToNavigation(EntrancePoint, Floor, FVector(200, 200, 150), NavData) &&
		FMath::Abs(Floor.Location.Z - (EntrancePoint.Z - 90)) <= 20 &&
		CurrentLevel->ContainsUprightCapsule(0, Floor.Location + FVector(0, 0, 88), 34, 88);
	if (!Ready)
	{
		if (PreviousWait <= 60 && NavigationWait > 60)
		{
			Report(TEXT("Navigation initialization timed out: no usable generated entrance floor. Check LevelNavigationSystem and runtime navigation generation."));
		}
		return;
	}
	if (LastError.StartsWith(TEXT("Navigation initialization timed out:"))) { LastError.Empty(); }
	AwaitingNavigation = false;
	NavigationWait = 0;
	AGeneratedCampaignController* PC = PlayerController();
	if (!PC) { Report(TEXT("No campaign player controller.")); return; }
	if (!PC->GetPawn()) { RestartPlayer(PC); }
	AGeneratedCampaignPlayer* Pawn = Cast<AGeneratedCampaignPlayer>(PC->GetPawn());
	if (!Pawn) { Report(TEXT("Cannot create campaign pawn.")); return; }
	if (GetWorld()->GetAuthGameMode() == this && !EnsureSquad(Pawn, *Builder->CurrentLevel)) { Report(LastError); return; }
	if (AGeneratedCampaignWorldState* State = GetWorld()->GetGameState<AGeneratedCampaignWorldState>()) { State->Roster = Squad; State->ForceNetUpdate(); }
	if (!PendingRestore)
	{
		for (AGeneratedCampaignPlayer* Droid : Squad)
		{
			if (!Droid->Items->PhysicalPower && !Droid->Items->InitializePower((int64(Droid->DroidId.A) << 16) ^ Droid->DroidId.D, Droid->Items->Energy, true))
			{ Report(Droid->Items->LastError); return; }
		}
	}
	if (PendingRestore && PendingRestore->Schema >= 3)
	{
		for (int32 Slot = 0; Slot < 4; ++Slot)
		{
			AGeneratedCampaignPlayer* Droid = Squad[Slot];
			const FGeneratedDroidSave& State = PendingRestore->Squad[Slot];
			Droid->ResetMovement();
			Droid->SetBase(nullptr);
			Droid->DroidId = State.DroidId; Droid->SquadSlot = Slot; Droid->HoldPosition = State.Hold; Droid->Rallying = State.Rally;
			Droid->SetActorTransform(State.Transform, false, nullptr, ETeleportType::TeleportPhysics);
			Droid->Health = State.Health; Droid->Bag->Inventory = State.Inventory;
			Droid->Items->Equipment = State.Equipment; Droid->Items->Energy = State.Energy;
			if (PendingRestore->Schema >= 6) { Droid->Items->PowerEquipment = State.PowerEquipment; Droid->Items->PhysicalPower = true; }
			else if (!Droid->Items->InitializePower((int64(State.DroidId.A) << 16) ^ State.DroidId.D, State.Energy, false)) { Report(Droid->Items->LastError); return; }
			Droid->Items->AttackWait = State.AttackWait; Droid->Items->ReloadWait = State.ReloadWait;
			const AGeneratedCampaignController* DroidController = Cast<AGeneratedCampaignController>(Droid->GetController());
			if (State.Health <= 0 || (DroidController && !DroidController->IsLocalController() && !DroidController->IsWorldReady()))
			{ Droid->GetCharacterMovement()->DisableMovement(); }
			else { Droid->GetCharacterMovement()->SetMovementMode(MOVE_Walking); }
		}
		GuestTransfers = PendingRestore->GuestTransfers; GuestReceipts = PendingRestore->GuestReceipts;
		GuestCancellations = PendingRestore->GuestCancellations;
		auto AvailableToHost = [this](int32 Slot)
		{
			return Squad.IsValidIndex(Slot) && Squad[Slot] && Squad[Slot]->Health > 0 &&
				!GuestTransfers.ContainsByPredicate([Slot](const FDroidGuestTransfer& Transfer) { return Transfer.Slot == Slot; });
		};
		int32 ControlledSlot = PendingRestore->ControlledSlot;
		if (!AvailableToHost(ControlledSlot))
		{
			ControlledSlot = INDEX_NONE;
			for (int32 Slot = 0; Slot < Squad.Num(); ++Slot) { if (AvailableToHost(Slot)) { ControlledSlot = Slot; break; } }
		}
		if (ControlledSlot == INDEX_NONE || !SwitchDroid(PC, ControlledSlot))
		{
			PC->UnPossess(); Pawn->SpawnDefaultController();
			Report(TEXT("Cannot restore control: no living unreserved squad member is available.")); return;
		}
		PC->SetControlRotation(PendingRestore->ViewRotation);
		CastChecked<AGeneratedCampaignPlayer>(PC->GetPawn())->EnableInput(PC);
		PC->Message(TEXT("Squad checkpoint restored."));
		PendingRestore = nullptr;
	}
	else if (PendingRestore)
	{
		Pawn->SetActorTransform(PendingRestore->PlayerTransform, false, nullptr, ETeleportType::TeleportPhysics);
		Pawn->Health = PendingRestore->Health;
		Pawn->ResetMovement();
		PC->SetControlRotation(PendingRestore->ViewRotation);
		PC->Inventory->Inventory = PendingRestore->Inventory;
		const F_InventoryItem StarterChip = Pawn->GetProcessorChip();
		Pawn->Items->Equipment = PendingRestore->Equipment;
		const int32 ProcessorSlot = int32(E_EquipmentSlot::ES_Accessory);
		if (Pawn->Items->Equipment.IsValidIndex(ProcessorSlot) && Pawn->Items->Equipment[ProcessorSlot].ID.IsNone())
		{ Pawn->Items->Equipment[ProcessorSlot] = StarterChip; }
		Pawn->Items->Energy = PendingRestore->Energy;
		if (Squad.Num() == 4 && !Pawn->Items->InitializePower((int64(Pawn->DroidId.A) << 16) ^ Pawn->DroidId.D, PendingRestore->Energy, false)) { Report(Pawn->Items->LastError); return; }
		for (AGeneratedCampaignPlayer* Droid : Squad)
		{ if (Droid != Pawn && !Droid->Items->PhysicalPower && !Droid->Items->InitializePower((int64(Droid->DroidId.A) << 16) ^ Droid->DroidId.D, Droid->Items->Energy, false)) { Report(Droid->Items->LastError); return; } }
		Pawn->Items->AttackWait = PendingRestore->AttackWait;
		Pawn->Items->ReloadWait = PendingRestore->ReloadWait;
		Pawn->EnableInput(PC);
		const bool Upgrade = Squad.Num() == 4;
		PendingRestore = nullptr;
		if (Upgrade && !SaveCampaign()) { return; }
		PC->Message(Upgrade ? TEXT("Legacy checkpoint migrated to a verified squad checkpoint.") : TEXT("Campaign restored."));
	}
	else
	{
		if (!SaveCampaign()) { return; }
		PC->Message(TEXT("Base ready. Find the keycard, then the switch, power control, objective and exit."));
	}
	if (GetNetMode() != NM_Standalone)
	{
		FString Error;
		if (!EnsureCampaignIdentity(Error)) { Report(Error); return; }
	}
	if (StartSquadSmoke) { StartSquadSmoke = false; PC->SquadSmoke(); }
#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
	FString DemolitionPhase;
	if (FParse::Value(FCommandLine::Get(), TEXT("DemolitionItemSmoke="), DemolitionPhase))
	{
		FString Error; F_InventoryItem Expected;
		auto FailSmoke = [](const FString& Reason) { UE_LOG(LogTemp, Error, TEXT("DemolitionItemSmoke FAIL: %s"), *Reason); FPlatformMisc::RequestExit(false); };
		if (!Pawn->Bag || !Builder || !Builder->CurrentLevel || !FGeneratedEconomy::DemolitionCharge(Builder->CurrentLevel->Layout.Recipe, TEXT("shop"), 0, Expected, Error))
		{ FailSmoke(Error.IsEmpty() ? TEXT("Cannot prepare charge fixture.") : Error); return; }
		if (DemolitionPhase == TEXT("write"))
		{
			int32 Empty = INDEX_NONE; bool Found = false; Pawn->Bag->GetEmptyInventorySpace(Empty, Found);
			if (!Found || !Pawn->Bag->SetInventoryItem(Empty, Expected) || !SaveCampaign())
			{ FailSmoke(LastError.IsEmpty() ? TEXT("Cannot save exact charge fixture.") : LastError); return; }
		}
		UGeneratedCampaignSave* Saved = nullptr;
		if (!ReadCheckpointPair(SaveSlot, Saved, Error, &CampaignId) || !Saved || Saved->Schema != 9 ||
			!Pawn->Bag->Inventory.ContainsByPredicate([&](const F_InventoryItem& Item) { return UItemisationLibrary::SameItem(Item, Expected); }))
		{ FailSmoke(Error.IsEmpty() ? TEXT("Saved or restored charge does not match the deterministic source.") : Error); return; }
		UE_LOG(LogTemp, Display, TEXT("DemolitionItemSmoke %s PASS: schema=%d charge=%s catalog=%s equipment=%s"), *DemolitionPhase, Saved->Schema,
			*Expected.Instance.Identity.ToString(), *Expected.Instance.CatalogHash, *ItemCatalog->Fingerprint());
		FPlatformMisc::RequestExit(false); return;
	}
	FString EconomyPhase;
	if (FParse::Value(FCommandLine::Get(), TEXT("EconomySmoke="), EconomyPhase)) { PC->EconomySmoke(EconomyPhase); }
	FString SettingsPhase;
	if (FParse::Value(FCommandLine::Get(), TEXT("CampaignSettingsSmoke="), SettingsPhase))
	{
		FString Error;
		const bool Success = SettingsPhase == TEXT("write") ? AutosaveMinutes == 10 && ChangeAutosaveInterval(Error) && AutosaveMinutes == 15 : AutosaveMinutes == 15;
		if (!Success) { UE_LOG(LogTemp, Error, TEXT("CampaignSettingsSmoke FAIL: interval %d: %s"), AutosaveMinutes, *Error); }
		else { UE_LOG(LogTemp, Display, TEXT("CampaignSettingsSmoke %s PASS: interval %d minutes."), *SettingsPhase, AutosaveMinutes); }
		FPlatformMisc::RequestExit(false);
		return;
	}
	FString ManualPhase;
	if (FParse::Value(FCommandLine::Get(), TEXT("ManualSaveSmoke="), ManualPhase))
	{
		auto FailSmoke = [this](const FString& Reason) { UE_LOG(LogTemp, Error, TEXT("ManualSaveSmoke FAIL: %s"), *Reason); FPlatformMisc::RequestExit(false); };
		const bool Auto = ManualPhase == TEXT("auto") || ManualPhase == TEXT("autorestore");
		const bool Browser = ManualPhase == TEXT("browser");
		if ((ManualPhase == TEXT("write") || ManualPhase == TEXT("auto") || Browser) && !ManualSmokeStarted)
		{
			ManualSmokeStarted = true;
			if (Gold != 0) { FailSmoke(TEXT("smoke requires a fresh wallet")); return; }
			auto BrowserAction = [&](bool Saving)
			{
				PC->ToggleSaveBrowser();
				if (!PC->SaveBrowser || !PC->SaveBrowser->IsInViewport() || !PC->SaveBrowser->WidgetTree->RootWidget) { return false; }
				TArray<UWidget*> Widgets; PC->SaveBrowser->WidgetTree->GetAllWidgets(Widgets);
				UButton* Action = nullptr; UComboBoxString* Choices = nullptr;
				for (UWidget* Widget : Widgets)
				{
					if (UComboBoxString* Combo = Cast<UComboBoxString>(Widget)) { Choices = Combo; }
					UButton* Button = Cast<UButton>(Widget); UTextBlock* Label = Button ? Cast<UTextBlock>(Button->GetContent()) : nullptr;
					if (Label && Label->GetText().ToString() == (Saving ? TEXT("Save selected") : TEXT("Restore selected"))) { Action = Button; }
				}
				if (!Choices || Choices->GetOptionCount() != 13 || !Action) { return false; }
				Choices->SetSelectedIndex(0); Action->OnClicked.Broadcast();
				if (AwaitingNavigation || (Saving && UGameplayStatics::DoesSaveGameExist(SaveSlot + TEXT(".Manual01.A"), 0))) { return false; }
				Action->OnClicked.Broadcast();
				if (Saving) { const bool Saved = UGameplayStatics::DoesSaveGameExist(SaveSlot + TEXT(".Manual01.A"), 0); PC->CloseSaveBrowser(); return Saved; }
				return AwaitingNavigation && !PC->SaveBrowser;
			};
			if (Auto)
			{
				for (int32 Index = 0; Index < 4; ++Index) { Gold = Index; if (!SaveAutosave()) { FailSmoke(LastError); return; } }
			}
			else if (!(Browser ? BrowserAction(true) : SaveManualCampaign(1))) { FailSmoke(LastError.IsEmpty() ? TEXT("manual save callback failed") : LastError); return; }
			Gold = 37;
			if (!SaveCampaign() || !(Browser ? BrowserAction(false) : Auto ? LoadAutosave(2) : LoadManualCampaign(1))) { FailSmoke(LastError.IsEmpty() ? TEXT("manual restore callback failed") : LastError); return; }
			return;
		}
		UGeneratedCampaignSave* ManualSave = nullptr;
		AGeneratedCampaignPlayer* Controlled = Cast<AGeneratedCampaignPlayer>(PC->GetPawn());
		if (!ReadCheckpointPair(SaveSlot + (Auto ? TEXT(".Auto02") : TEXT(".Manual01")), ManualSave, LastError, &CampaignId) || !ManualSave || !Controlled ||
			Gold != (Auto ? 1 : 0) || !ManualSave->Squad.IsValidIndex(ManualSave->ControlledSlot) ||
			Controlled->DroidId != ManualSave->Squad[ManualSave->ControlledSlot].DroidId ||
			Controlled->Items->PowerEquipment[0].Instance.Identity != ManualSave->Squad[ManualSave->ControlledSlot].PowerEquipment[0].Instance.Identity)
		{ FailSmoke(LastError.IsEmpty() ? TEXT("restored campaign or exact battery differs") : LastError); return; }
		if (FParse::Param(FCommandLine::Get(), TEXT("GeneratorRoomSmoke")))
		{
			const AGeneratedLevel* Level = Builder ? Builder->CurrentLevel.Get() : nullptr;
			if (!Level || ManualSave->Recipe.GeneratorVersion != 2 || Level->Layout.Recipe.GeneratorVersion != 2 ||
				!Level->Layout.Rooms.IsValidIndex(3) || Level->Layout.Rooms[0].Role != ELevelRoomRole::Entrance ||
				Level->Layout.Rooms[3].Role != ELevelRoomRole::Generator || Level->Layout.Hash != ManualSave->LayoutHash)
			{ FailSmoke(TEXT("versioned room identity differs from saved layout")); return; }
			const FLevelRoom& Room = Level->Layout.Rooms[3];
			const UCapsuleComponent* Capsule = Controlled->GetCapsuleComponent();
			const double Radius = Capsule->GetScaledCapsuleRadius(), Height = Capsule->GetScaledCapsuleHalfHeight();
			const FVector Inside = Level->GetActorTransform().TransformPosition(FVector(Room.Center) + FVector(0, 0, Height));
			const FVector Straddling = Level->GetActorTransform().TransformPosition(FVector(Room.Center) + FVector(Room.HalfSize.X - Radius / 2, 0, Height));
			if (!Level->ContainsUprightCapsule(3, Inside, Radius, Height) || Level->ContainsUprightCapsule(3, Straddling, Radius, Height))
			{ FailSmoke(TEXT("generator room capsule boundaries differ in packaged build")); return; }
			UE_LOG(LogTemp, Display, TEXT("GeneratorRoomSmoke PASS: version two room roles, capsule boundaries and saved layout hash match."));
		}
		if (ManualPhase == TEXT("autorestore"))
		{
			UGeneratedCampaignSave* Rotated = nullptr;
			if (!SaveAutosave() || !ReadCheckpointPair(SaveSlot + TEXT(".Auto02"), Rotated, LastError, &CampaignId) || !Rotated || Rotated->Sequence != 5)
			{ FailSmoke(LastError.IsEmpty() ? TEXT("autosave did not rotate oldest slot after restart") : LastError); return; }
		}
		if (FParse::Param(FCommandLine::Get(), TEXT("EscapeSaveSmoke")))
		{
			if (Auto) { FailSmoke(TEXT("escape save smoke requires the manual smoke fixture")); return; }
			if (!EscapeSaveSmokeStarted)
			{
				EscapeSaveSmokeStarted = true;
				FString Error;
				const int32 Sequence = SaveSequence;
				if (!EscapeCountdown.Arm(30, Error) || SaveCampaign() || SaveManualCampaign(5) || SaveAutosave() ||
					SaveSequence != Sequence || UGameplayStatics::DoesSaveGameExist(SaveSlot + TEXT(".Manual05.A"), 0))
				{ FailSmoke(TEXT("armed escape did not block every save path")); return; }
				if (!LoadManualCampaign(1) || !AwaitingNavigation)
				{ FailSmoke(LastError.IsEmpty() ? TEXT("manual recovery failed") : LastError); return; }
				return;
			}
			if (!EscapeCountdown.CanSave()) { FailSmoke(TEXT("verified recovery did not clear the escape save lock")); return; }
			UE_LOG(LogTemp, Display, TEXT("EscapeSaveSmoke PASS: saves blocked while armed, verified restore unlocked."));
		}
		UE_LOG(LogTemp, Display, TEXT("ManualSaveSmoke %s PASS: restored squad identity, battery and wallet."), *ManualPhase);
		FPlatformMisc::RequestExit(false);
	}
#endif
}

bool AGeneratedCampaignGameMode::Populate(AGeneratedLevel* Level)
{
	const bool EconomyEnabled = GetNetMode() == NM_Standalone && GetWorld()->GetAuthGameMode<AGeneratedCampaignGameMode>() == this;
	if (EconomyEnabled && !ItemCatalog) { ItemCatalog = UItemCatalog::CreateDefault(this); }
	FActorSpawnParameters Parameters;
	Parameters.Owner = Level;
	Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	auto Control = [&](const FVector& Location, ALevelMechanism* Mechanism, bool Upper) -> AGeneratedLevelControl*
	{
		AGeneratedLevelControl* Actor = ControlClass ? GetWorld()->SpawnActor<AGeneratedLevelControl>(ControlClass, Location, FRotator::ZeroRotator, Parameters) : nullptr;
		if (Actor)
		{
			Actor->Level = Level; Actor->Mechanism = Mechanism; Actor->UpperCall = Upper;
			Actor->ActorName = Mechanism && Mechanism->bLift ? TEXT("Lift terminal") : TEXT("Door terminal");
			Level->GameplayActors.Add(Actor);
		}
		return Actor;
	};
	for (const FLevelPlacement& P : Level->Layout.Placements)
	{
		if (P.Kind == ELevelFeature::Enemy)
		{
			AGeneratedLevelEnemy* Enemy = EnemyClass ? GetWorld()->SpawnActor<AGeneratedLevelEnemy>(EnemyClass, Level->PlacementLocation(P), FRotator::ZeroRotator, Parameters) : nullptr;
			if (!Enemy) { LastError = TEXT("Cannot spawn encounter."); return false; }
			Enemy->StableId = P.Id; Enemy->Health = 30 + P.Variant * 10; Enemy->Home = Enemy->GetActorLocation();
			Enemy->OwningLevel = Level; Level->GameplayActors.Add(Enemy);
			if (EconomyEnabled)
			{
				const FString RewardKey = Level->Layout.Recipe.Canonical() + FString::Printf(TEXT("|enemy-gold-v1|%d"), P.Id);
				FLevelRandom Random(FParse::HexNumber(*FLevelArchitect::Digest(RewardKey).Left(8)));
				const int32 Kind = P.Id % 4;
				Enemy->GoldReward = 10 + 15 * Kind + int32(Random.Below(21));
				if (!FGeneratedEconomy::Roll(Level->Layout.Recipe, ItemCatalog, TEXT("enemy"), P.Id, Enemy->DeathItem, LastError)) { return false; }
				if (!Level->Layout.Rooms.IsValidIndex(P.Room)) { LastError = TEXT("Enemy placement has no room."); return false; }
				const float Radii[] = {24, 34, 55, 70};
				const float Heights[] = {64, 88, 110, 130};
				const float Healths[] = {25, 45, 75, 100};
				auto HasClearance = [&](int32 TestKind)
				{
					FVector Local = Level->GetActorTransform().InverseTransformPosition(Enemy->GetActorLocation());
					Local.Z = Level->Layout.Rooms[P.Room].Center.Z + Heights[TestKind] + 1;
					const FVector Center = Level->GetActorTransform().TransformPosition(Local);
					FCollisionQueryParams Query(SCENE_QUERY_STAT(EnemyClearance), false, Enemy);
					TArray<FOverlapResult> Overlaps;
					GetWorld()->OverlapMultiByObjectType(Overlaps, Center, FQuat::Identity, FCollisionObjectQueryParams(ECC_WorldStatic), FCollisionShape::MakeCapsule(Radii[TestKind] - 1, Heights[TestKind] - 1), Query);
					return !Overlaps.ContainsByPredicate([Level](const FOverlapResult& Hit) { return Hit.GetActor() == Level; });
				};
				if (!HasClearance(Kind)) { LastError = FString::Printf(TEXT("Enemy placement %d archetype %d has no measured structural capsule clearance."), P.Id, Kind); return false; }
				FVector Local = Level->GetActorTransform().InverseTransformPosition(Enemy->GetActorLocation());
				Local.Z = Level->Layout.Rooms[P.Room].Center.Z + Heights[Kind] + 1;
				Enemy->SetActorLocation(Level->GetActorTransform().TransformPosition(Local), false, nullptr, ETeleportType::TeleportPhysics);
				Enemy->GetCapsuleComponent()->SetCapsuleSize(Radii[Kind], Heights[Kind]); Enemy->Home = Enemy->GetActorLocation();
				Enemy->Archetype = Kind; Enemy->Health = Healths[Kind];
				Enemy->GetCharacterMovement()->MaxWalkSpeed = Kind == 0 ? 260 : 180;
				if (Kind >= 2) { Enemy->GetCharacterMovement()->DisableMovement(); }
				if (Enemy->PrototypeBody) { Enemy->PrototypeBody->SetRelativeScale3D(FVector(Radii[Kind] / 50.f, Radii[Kind] / 50.f, Heights[Kind] / 50.f)); }
			}
			if (!Enemy->ConfigurePresentation(LastError)) { LastError = FString::Printf(TEXT("Enemy placement %d: %s"), P.Id, *LastError); return false; }
		}
		else if (P.Kind == ELevelFeature::Loot)
		{
			AGeneratedLevelLoot* Loot = LootClass ? GetWorld()->SpawnActor<AGeneratedLevelLoot>(LootClass, Level->PlacementLocation(P), FRotator::ZeroRotator, Parameters) : nullptr;
			if (!Loot) { LastError = TEXT("Cannot spawn pickup."); return false; }
			Loot->StableId = P.Id;
			if (!ItemCatalog) { ItemCatalog = UItemCatalog::CreateDefault(this); }
			if (P.Variant == 0) { Loot->Configure(0); }
			else
			{
				LastError.Empty();
				if (!Loot->ConfigureItem(ItemCatalog, Level->Layout.Recipe, P.Id, LastError))
				{ LastError = FString::Printf(TEXT("Generated loot placement %d: %s"), P.Id, *LastError); Loot->Destroy(); return false; }
			}
			Level->GameplayActors.Add(Loot);
		}
		else
		{
			AGeneratedLevelControl* Actor = Control(Level->PlacementLocation(P), nullptr, false);
			if (!Actor) { LastError = TEXT("Cannot spawn puzzle/objective control."); return false; }
			Actor->Placement = P;
			switch (P.Kind)
			{
			case ELevelFeature::Keycard: Actor->ActorName = TEXT("Keycard"); break;
			case ELevelFeature::Switch: Actor->ActorName = TEXT("Security switch"); break;
			case ELevelFeature::Power:
				Actor->ActorName = P.Variant == 0 ? TEXT("Route source to relay") : P.Variant == 1 ? TEXT("Route relay to security") : TEXT("Route security to lifts");
				break;
			case ELevelFeature::Objective: Actor->ActorName = TEXT("Base objective"); break;
			case ELevelFeature::Exit: Actor->ActorName = TEXT("Exit"); break;
			default: break;
			}
		}
	}
	for (ALevelMechanism* Mechanism : Level->Mechanisms)
	{
		const FLevelLink& Link = Level->Layout.Links[Mechanism->StableId];
		const FVector A = Level->GetActorTransform().TransformPosition(FVector(Link.Start));
		const FVector B = Level->GetActorTransform().TransformPosition(FVector(Link.End));
		const FVector D = FVector(B.X - A.X, B.Y - A.Y, 0).GetSafeNormal();
		const FVector Side(-D.Y, D.X, 0);
		if (!Mechanism->bLift)
		{
			if (!Control(A - D * 100 + Side * 240 + FVector(0, 0, 60), Mechanism, false) ||
				!Control(A + D * 140 + Side * 140 + FVector(0, 0, 60), Mechanism, false))
			{
				LastError = TEXT("Cannot spawn door terminals."); return false;
			}
		}
		else
		{
			const double Walk = (FVector::Dist2D(A, B) - 400) * 0.5;
			if (!Control(A + D * (Walk - 100) + Side * 140 + FVector(0, 0, 60), Mechanism, false) ||
				!Control(B - D * (Walk - 100) + Side * 140 + FVector(0, 0, 60), Mechanism, true))
			{
				LastError = TEXT("Cannot spawn lift landing terminals."); return false;
			}
			AGeneratedLevelControl* Platform = Control(Mechanism->Bottom + Side * 150 + FVector(0, 0, 70), Mechanism, true);
			if (!Platform) { LastError = TEXT("Cannot spawn platform terminal."); return false; }
			Platform->AttachToActor(Mechanism, FAttachmentTransformRules::KeepWorldTransform);
			Platform->SetActorScale3D(FVector(0.5));
			Platform->TravelControl = true;
		}
	}
	if (GetNetMode() == NM_Standalone)
	{
		for (const FLevelRoom& Room : Level->Layout.Rooms)
		{
			const EChargingPointKind Kind = Room.Id % 2 == 0 ? EChargingPointKind::Console : EChargingPointKind::WallSocket;
			FTransform Transform;
			if (!AGeneratedChargingPoint::Placement(Level->Layout, Room, Kind, Transform))
			{ LastError = FString::Printf(TEXT("No safe charging wall segment in room %d."), Room.Id); return false; }
			Transform.SetLocation(Level->GetActorTransform().TransformPosition(Transform.GetLocation()));
			AGeneratedChargingPoint* Point = ChargingPointClass ? GetWorld()->SpawnActor<AGeneratedChargingPoint>(ChargingPointClass, Transform, Parameters) : nullptr;
			if (!Point) { LastError = TEXT("Cannot spawn charging point."); return false; }
			Point->Configure(Kind, Level, Room.Id, Room.RequiredFlags);
			Level->GameplayActors.Add(Point);
		}
		if (EconomyEnabled)
		{
			FTransform ShopTransform;
			if (!AGeneratedShopTerminal::Placement(Level->Layout, ShopTransform)) { LastError = TEXT("No safe shop wall segment."); return false; }
			ShopTransform.SetLocation(Level->GetActorTransform().TransformPosition(ShopTransform.GetLocation()));
			AGeneratedShopTerminal* Shop = ShopClass ? GetWorld()->SpawnActor<AGeneratedShopTerminal>(ShopClass, ShopTransform, Parameters) : nullptr;
			if (!Shop) { LastError = TEXT("Cannot spawn shop terminal."); return false; }
			Shop->Level = Level; Level->GameplayActors.Add(Shop);
			if (!Shop->InitializeStock(ItemCatalog, Level->Layout.Recipe, LastError)) { return false; }

			for (const FLevelRoom& Room : Level->Layout.Rooms)
			{
				bool Placed = false;
				for (const FIntPoint Face : {FIntPoint(1, 0), FIntPoint(0, 1), FIntPoint(-1, 0), FIntPoint(0, -1)})
				{
					const FVector Out(Face.X, Face.Y, 0), Side(-Face.Y, Face.X, 0);
					const double Radius = Face.X ? Room.HalfSize.X : Room.HalfSize.Y;
					const double Width = Face.X ? Room.HalfSize.Y : Room.HalfSize.X;
					if (Radius < 200 || Width < 200) { continue; }
					for (double Fraction : {-0.75, -0.5, 0.0, 0.5, 0.75})
					{
						const FVector Local = FVector(Room.Center) + Out * (Radius - 100) + Side * (Fraction * (Width - 100)) + FVector(0, 0, 40);
						bool Blocked = false;
						for (const FLevelLink& Link : Level->Layout.Links)
						{
							if (Link.A != Room.Id && Link.B != Room.Id) { continue; }
							const FVector Port(Link.A == Room.Id ? Link.Start : Link.End);
							if (FVector::DistSquared2D(Local, Port) < FMath::Square(250.0)) { Blocked = true; break; }
						}
						if (Blocked) { continue; }
						for (const AActor* Existing : Level->GameplayActors)
						{
							if (!IsValid(Existing)) { continue; }
							const FVector Other = Level->GetActorTransform().InverseTransformPosition(Existing->GetActorLocation());
							if (FMath::Abs(Local.Z - Other.Z) < 160 && FVector::DistSquared2D(Local, Other) < FMath::Square(180.0)) { Blocked = true; break; }
						}
						if (Blocked) { continue; }
						FTransform Transform((-Out).Rotation(), Local);
						Transform = Transform * Level->GetActorTransform();
						AGeneratedChest* Chest = ChestClass ? GetWorld()->SpawnActor<AGeneratedChest>(ChestClass, Transform, Parameters) : nullptr;
						if (!Chest || !Chest->ContainerInventoryComponent) { LastError = TEXT("Cannot spawn chest inventory."); return false; }
						Chest->Level = Level; Chest->StableId = Room.Id;
						if (!Chest->ContainerInventoryComponent->InitInventory(16)) { LastError = TEXT("Cannot initialize chest inventory."); return false; }
						for (int32 Slot = 0; Slot < 2; ++Slot)
						{
							F_InventoryItem Item;
							if (!FGeneratedEconomy::Roll(Level->Layout.Recipe, ItemCatalog, TEXT("chest-v1"), Room.Id * 2 + Slot, Item, LastError) || !Chest->ContainerInventoryComponent->SetInventoryItem(Slot, Item))
							{ if (LastError.IsEmpty()) { LastError = TEXT("Cannot populate chest loot."); } return false; }
						}
						Level->GameplayActors.Add(Chest); Placed = true; break;
					}
					if (Placed) { break; }
				}
			}
		}
	}
	return true;
}

bool AGeneratedCampaignGameMode::PrepareDemolitionPlacement(AGeneratedCampaignController* Controller, const FGuid& DroidId,
	int32 BagSlot, const FGuid& ItemId, int32 Seconds, FVector& FloorLocation, FString& Error) const
{
	Error.Empty();
	if (GetNetMode() != NM_Standalone || !HasAuthority() || !Controller || Controller != PlayerController() ||
		!Controller->IsLocalController() || AwaitingNavigation || !Builder || !IsValid(Builder->CurrentLevel) || !ItemCatalog)
	{ Error = TEXT("Demolition placement requires a ready standalone campaign."); return false; }
	AGeneratedCampaignPlayer* Droid = Cast<AGeneratedCampaignPlayer>(Controller->GetPawn());
	if (!IsValid(Droid) || Droid->Health <= 0 || !Controller->ControlsDroid(DroidId) || !Squad.Contains(Droid) ||
		!Droid->Bag || !Droid->Bag->Inventory.IsValidIndex(BagSlot))
	{ Error = TEXT("The controlled droid or source bag slot is unavailable."); return false; }
	const F_InventoryItem& Charge = Droid->Bag->Inventory[BagSlot];
	if (!ItemId.IsValid() || Charge.Instance.Identity != ItemId || !UItemisationLibrary::IsDemolitionCharge(Charge) ||
		!UItemisationLibrary::ValidateItem(Charge, *ItemCatalog, Error))
	{ if (Error.IsEmpty()) { Error = TEXT("The selected demolition charge is invalid or has changed."); } return false; }
	FBaseEscapeCountdown Candidate = EscapeCountdown;
	if (!Candidate.Arm(Seconds, Error)) { return false; }
	const AGeneratedLevel* Level = Builder->CurrentLevel;
	const int32 RoomIndex = Level->Layout.Rooms.IndexOfByPredicate([](const FLevelRoom& Room) { return Room.Role == ELevelRoomRole::Generator; });
	const UCapsuleComponent* Capsule = Droid->GetCapsuleComponent();
	if (Level->Layout.Recipe.GeneratorVersion < 2 || RoomIndex == INDEX_NONE || !Capsule ||
		!Capsule->GetUpVector().Equals(FVector::UpVector) ||
		!Level->ContainsUprightCapsule(RoomIndex, Capsule->GetComponentLocation(), Capsule->GetScaledCapsuleRadius(), Capsule->GetScaledCapsuleHalfHeight()))
	{ Error = TEXT("The droid must be fully inside the generator room."); return false; }
	const FVector Center = Capsule->GetComponentLocation();
	const FVector ExpectedFloor = Center - FVector(0, 0, Capsule->GetScaledCapsuleHalfHeight());
	FHitResult Hit; FCollisionQueryParams Query(SCENE_QUERY_STAT(DemolitionPlacement), false, Droid);
	const UInstancedStaticMeshComponent* Shell = Level->FindComponentByClass<UInstancedStaticMeshComponent>();
	if (!Shell || !GetWorld()->LineTraceSingleByChannel(Hit, ExpectedFloor + FVector(0, 0, 20), ExpectedFloor - FVector(0, 0, 50), ECC_Visibility, Query) ||
		Hit.GetComponent() != Shell || Hit.ImpactNormal.Z < 0.99 || FMath::Abs(Hit.ImpactPoint.Z - ExpectedFloor.Z) > 10 ||
		!Level->ContainsUprightCapsule(RoomIndex, Hit.ImpactPoint + FVector(0, 0, 10), 10, 10) ||
		GetWorld()->OverlapBlockingTestByChannel(Hit.ImpactPoint + FVector(0, 0, 10.5), FQuat::Identity, ECC_Visibility,
			FCollisionShape::MakeBox(FVector(10, 10, 9.5)), Query))
	{ Error = TEXT("A clear generator-room floor is required to place the charge."); return false; }
	FloorLocation = Hit.ImpactPoint;
	return true;
}

bool AGeneratedCampaignGameMode::PlantDemolitionCharge(AGeneratedCampaignController* Controller, const FGuid& DroidId,
	int32 BagSlot, const FGuid& ItemId, int32 Seconds, FString& Error)
{
	FVector Floor;
	if (!PrepareDemolitionPlacement(Controller, DroidId, BagSlot, ItemId, Seconds, Floor, Error)) { return false; }
	FBaseEscapeCountdown Candidate = EscapeCountdown;
	if (!Candidate.Arm(Seconds, Error)) { return false; }
	AGeneratedCampaignPlayer* Droid = CastChecked<AGeneratedCampaignPlayer>(Controller->GetPawn());
	const F_InventoryItem Charge = Droid->Bag->Inventory[BagSlot];
	if (!IsValid(Charge.WorldMesh)) { Error = TEXT("The planted charge mesh is unavailable; the item was retained."); return false; }
	AGeneratedLevel* Level = Builder->CurrentLevel;
	FActorSpawnParameters Parameters; Parameters.Owner = Level;
	AActor* Placed = GetWorld()->SpawnActor<AActor>(AActor::StaticClass(), FTransform(Floor + FVector(0, 0, 10)), Parameters);
	if (!Placed) { Error = TEXT("Could not create the planted charge; the item was retained."); return false; }
	UStaticMeshComponent* Visual = NewObject<UStaticMeshComponent>(Placed);
	if (!Visual) { Placed->Destroy(); Error = TEXT("Could not create the planted charge visual; the item was retained."); return false; }
	Placed->SetRootComponent(Visual); Placed->AddInstanceComponent(Visual);
	if (!Visual->SetStaticMesh(Charge.WorldMesh)) { Placed->Destroy(); Error = TEXT("Could not assign the planted charge mesh; the item was retained."); return false; }
	Visual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Visual->SetWorldLocation(Floor + FVector(0, 0, 10)); Visual->SetWorldScale3D(FVector(0.2)); Visual->RegisterComponent();
	if (!Visual->IsRegistered()) { Placed->Destroy(); Error = TEXT("Could not register the planted charge visual; the item was retained."); return false; }
	if (!Droid->Bag->ClearInventoryItem(BagSlot))
	{ Placed->Destroy(); Error = TEXT("Could not remove the exact charge from the bag; placement was cancelled."); return false; }
	Level->GameplayActors.Add(Placed); PlantedDemolitionCharge = Charge; PlantedDemolitionActor = Placed;
	SquadAtDetonation.Empty(); EntrancePresenceAtDetonation.Empty(); ControlledDroidAtDetonation.Invalidate(); ControlledHealthAtDetonation = 0; DetonationAssessment = FBaseDetonationAssessment(); HasDetonationPresence = false;
	EscapeCountdown = Candidate;
	Error.Empty(); return true;
}

FString AGeneratedCampaignGameMode::DemolitionCountdownText() const
{
	if (GetNetMode() != NM_Standalone || PlantedDemolitionCharge.ID.IsNone()) { return FString(); }
	if (EscapeCountdown.GetState() == EBaseEscapeCountdownState::Armed)
	{
		const int32 Seconds = FMath::CeilToInt(EscapeCountdown.GetRemaining());
		return FString::Printf(TEXT("DETONATION IN %02d:%02d - REACH THE ENTRANCE"), Seconds / 60, Seconds % 60);
	}
	if (EscapeCountdown.GetState() == EBaseEscapeCountdownState::Detonated)
	{ return TEXT("DETONATED - RESTORE CHECKPOINT (PROTOTYPE)"); }
	return FString();
}

bool AGeneratedCampaignGameMode::AssessEntrancePresence(TArray<FGuid>& PresentDroids, FString& Error) const
{
	Error.Empty();
	const EBaseEscapeCountdownState CountdownState = EscapeCountdown.GetState();
	if (GetNetMode() != NM_Standalone || !HasAuthority() || AwaitingNavigation || !Builder ||
		!IsValid(Builder->CurrentLevel) || (CountdownState != EBaseEscapeCountdownState::Armed && CountdownState != EBaseEscapeCountdownState::Detonated) ||
		!IsValid(PlantedDemolitionActor.Get()) || PlantedDemolitionActor->GetOwner() != Builder->CurrentLevel ||
		!Builder->CurrentLevel->GameplayActors.Contains(PlantedDemolitionActor.Get()) || Squad.Num() != 4)
	{ Error = TEXT("Entrance assessment requires a ready standalone planted escape and complete squad."); return false; }
	const AGeneratedLevel* Level = Builder->CurrentLevel;
	const int32 RoomIndex = Level->Layout.Rooms.IndexOfByPredicate([](const FLevelRoom& Room) { return Room.Role == ELevelRoomRole::Entrance; });
	if (Level->Layout.Recipe.GeneratorVersion < 2 || RoomIndex == INDEX_NONE ||
		Level->Layout.Rooms.FilterByPredicate([](const FLevelRoom& Room) { return Room.Role == ELevelRoomRole::Entrance; }).Num() != 1 ||
		Level->GetActorLocation().ContainsNaN() || !Level->GetActorRotation().IsNearlyZero() || !Level->GetActorScale3D().Equals(FVector::OneVector))
	{ Error = TEXT("The generated entrance boundary is unavailable or invalid."); return false; }
	TSet<FGuid> Seen;
	TArray<FGuid> Present;
	for (const AGeneratedCampaignPlayer* Droid : Squad)
	{
		const UCapsuleComponent* Capsule = IsValid(Droid) ? Droid->GetCapsuleComponent() : nullptr;
		if (!IsValid(Droid) || !Droid->DroidId.IsValid() || Seen.Contains(Droid->DroidId) || !IsValid(Capsule) ||
			!Capsule->GetUpVector().Equals(FVector::UpVector) || Capsule->GetComponentLocation().ContainsNaN() ||
			!FMath::IsFinite(Capsule->GetScaledCapsuleRadius()) || !FMath::IsFinite(Capsule->GetScaledCapsuleHalfHeight()) ||
			Capsule->GetScaledCapsuleRadius() <= 0 || Capsule->GetScaledCapsuleHalfHeight() < Capsule->GetScaledCapsuleRadius())
		{ Error = TEXT("A squad droid has an invalid identity or entrance boundary capsule."); return false; }
		Seen.Add(Droid->DroidId);
		if (Level->ContainsUprightCapsule(RoomIndex, Capsule->GetComponentLocation(), Capsule->GetScaledCapsuleRadius(), Capsule->GetScaledCapsuleHalfHeight()))
		{ Present.Add(Droid->DroidId); }
	}
	PresentDroids = MoveTemp(Present);
	return true;
}

bool AGeneratedCampaignGameMode::CheckSquadLiftClear(FString& Error) const
{
	if (!Builder || !IsValid(Builder->CurrentLevel)) { Error = TEXT("The current level is unavailable."); return false; }
	for (const AActor* Actor : Builder->CurrentLevel->GameplayActors)
	{
		if (const ALevelLiftLink* Link = Cast<ALevelLiftLink>(Actor))
		{
			if (Link->Passenger || !Link->Waiting.IsEmpty()) { Error = TEXT("Wait for squad lift transfers to finish."); return false; }
		}
	}
	for (const ALevelMechanism* Mechanism : Builder->CurrentLevel->Mechanisms)
	{
		if (!Mechanism || !Mechanism->bLift) { continue; }
		for (const AGeneratedCampaignPlayer* Droid : Squad)
		{
			if (!IsValid(Droid)) { Error = TEXT("A squad droid is missing."); return false; }
			if (Droid->GetMovementBase() == Mechanism->Mesh) { Error = TEXT("Leave the lift before advancing."); return false; }
		}
	}
	Error.Empty(); return true;
}

bool AGeneratedCampaignGameMode::CheckDemolitionEvacuationReady(FString& Error) const
{
	if (!IsEscapeArmed()) { Error = TEXT("An active explosive countdown is required."); return false; }
	TArray<FGuid> Present;
	if (!AssessEntrancePresence(Present, Error)) { return false; }
	const AGeneratedCampaignController* PC = PlayerController();
	const AGeneratedCampaignPlayer* Controlled = PC ? Cast<AGeneratedCampaignPlayer>(PC->GetPawn()) : nullptr;
	if (!IsValid(Controlled) || !Squad.Contains(Controlled) || !PC->ControlsDroid(Controlled->DroidId) ||
		!FMath::IsFinite(Controlled->Health) || Controlled->Health <= 0)
	{ Error = TEXT("A living controlled droid must reach the entrance."); return false; }
	if (!(Builder->CurrentLevel->ProgressFlags & 8)) { Error = TEXT("Complete the objective before leaving this base."); return false; }
	if (Present.Num() != Squad.Num()) { Error = TEXT("All squad droids must be fully inside the entrance."); return false; }
	return CheckSquadLiftClear(Error);
}

UGeneratedCampaignSave* AGeneratedCampaignGameMode::Snapshot(AGeneratedLevel* Level, bool AtEntrance)
{
	if (!EscapeCountdown.CanSave())
	{
		LastError = TEXT("Cannot save while the explosive countdown is active or after detonation; restore a checkpoint.");
		return nullptr;
	}
	return CaptureSnapshot(Level, AtEntrance, false);
}

UGeneratedCampaignSave* AGeneratedCampaignGameMode::CaptureSnapshot(AGeneratedLevel* Level, bool AtEntrance, bool ForPreparedEvacuation)
{
	if (ForPreparedEvacuation)
	{
		if (!CheckDemolitionEvacuationReady(LastError)) { return nullptr; }
		const FLevelRecipe& Current = Builder->CurrentLevel->Layout.Recipe;
		if (!AtEntrance || !IsValid(Level) || !Level->bReady || Level == Builder->CurrentLevel || Level->GetOwner() != Builder ||
			Current.Base < 1 || Current.Base >= 11 || !Approved.IsValidIndex(Current.Base) ||
			Level->Layout.Hash != Approved[Current.Base].Hash || Level->Layout.Recipe.Mission != Current.Mission ||
			Level->Layout.Recipe.Base != Current.Base + 1 || Level->Layout.Recipe.GeneratorVersion != Current.GeneratorVersion)
		{ LastError = TEXT("The prepared evacuation level is not the approved destination."); return nullptr; }
	}
	else if (!EscapeCountdown.CanSave())
	{ LastError = TEXT("Cannot save while the explosive countdown is active or after detonation; restore a checkpoint."); return nullptr; }
	AGeneratedCampaignController* PC = PlayerController();
	AGeneratedCampaignPlayer* Pawn = PC ? Cast<AGeneratedCampaignPlayer>(PC->GetPawn()) : nullptr;
	if (!PC || !Pawn || Pawn->Health <= 0)
	{
		LastError = TEXT("Cannot checkpoint without a living campaign pawn.");
		return nullptr;
	}
	if (GetWorld()->GetAuthGameMode() == this && Squad.Num() != 4)
	{
		LastError = TEXT("Cannot checkpoint an incomplete squad.");
		return nullptr;
	}
	UGeneratedCampaignSave* Save = NewObject<UGeneratedCampaignSave>(this);
	Save->Schema = 2;
	Save->Recipe = Level->Layout.Recipe; Save->LayoutHash = Level->Layout.Hash; Save->Flags = Level->ProgressFlags;
	Save->Inventory = PC->Inventory->Inventory; Save->Health = Pawn->Health;
	Pawn->Items->SyncPower();
	Save->PowerEquipment = Pawn->Items->PowerEquipment;
	Save->Equipment = Pawn->Items->Equipment; Save->Energy = Pawn->Items->Energy;
	Save->AttackWait = Pawn->Items->AttackWait; Save->ReloadWait = Pawn->Items->ReloadWait;
	Save->ItemCatalogHash = ItemCatalog ? ItemCatalog->Fingerprint() : UItemCatalog::CreateDefault(this)->Fingerprint();
	Save->PlayerTransform = AtEntrance ? Entrance(*Level) : Pawn->GetActorTransform();
	Save->ViewRotation = AtEntrance ? FRotator::ZeroRotator : PC->GetControlRotation();
	if (Squad.Num() == 4)
	{
		const bool EconomyEnabled = GetNetMode() == NM_Standalone && GetWorld()->GetAuthGameMode<AGeneratedCampaignGameMode>() == this;
		Save->Schema = Pawn->Items->PhysicalPower ? (EconomyEnabled ? 8 : 6) : CampaignId.IsValid() ? 5 : (GuestTransfers.IsEmpty() && GuestReceipts.IsEmpty() ? 3 : 4);
		if (Save->Schema >= 6 && !CampaignId.IsValid()) { CampaignId = FGuid::NewGuid(); }
		if (Save->Schema < 7 && Gold != 0) { LastError = TEXT("Wallet requires a standalone physical-power checkpoint."); return nullptr; }
		Save->Gold = Gold;
		Save->GuestTransfers = GuestTransfers; Save->GuestReceipts = GuestReceipts;
		Save->CampaignId = CampaignId; Save->GuestCancellations = GuestCancellations;
		Save->ControlledSlot = Squad.IndexOfByKey(Pawn);
		if (Save->ControlledSlot == INDEX_NONE) { LastError = TEXT("Controlled droid is not in the squad."); return nullptr; }
		for (int32 Slot = 0; Slot < Squad.Num(); ++Slot)
		{
			const AGeneratedCampaignPlayer* Droid = Squad[Slot];
			if (!IsValid(Droid)) { LastError = TEXT("A squad droid is missing."); return nullptr; }
			FGeneratedDroidSave State;
			State.DroidId = Droid->DroidId; State.Slot = Slot; State.Health = Droid->Health;
			Droid->Items->SyncPower(); State.PowerEquipment = Droid->Items->PowerEquipment;
			State.Inventory = Droid->Bag->Inventory; State.Equipment = Droid->Items->Equipment;
			State.Energy = Droid->Items->Energy; State.AttackWait = Droid->Items->AttackWait; State.ReloadWait = Droid->Items->ReloadWait;
			State.Hold = Droid->HoldPosition; State.Rally = Droid->Rallying;
			if (AtEntrance)
			{
				const FVector Offset((Slot % 2) * 140 - 70, (Slot / 2) * 140 - 70, 0);
				State.Transform = FTransform(FRotator::ZeroRotator, Level->GetActorTransform().TransformPosition(FVector(Level->Layout.Rooms[0].Center) + FVector(0, 0, 90) + Offset));
			}
			else { State.Transform = Droid->GetActorTransform(); }
			Save->Squad.Add(MoveTemp(State));
		}
	}
	bool Safe = false;
	const FVector Local = Level->GetActorTransform().InverseTransformPosition(Save->PlayerTransform.GetLocation());
	for (const FLevelRoom& Room : Level->Layout.Rooms)
	{
		Safe |= FMath::Abs(Local.X - Room.Center.X) < Room.HalfSize.X - 100 &&
			FMath::Abs(Local.Y - Room.Center.Y) < Room.HalfSize.Y - 100 &&
			FMath::Abs(Local.Z - Room.Center.Z - 90) < 10 &&
			(Level->ProgressFlags & Room.RequiredFlags) == Room.RequiredFlags;
	}
	if (!Safe) { LastError = TEXT("Checkpoint inside a room, standing on its floor, away from doorways and lifts."); return nullptr; }
	for (const FGeneratedDroidSave& Droid : Save->Squad)
	{
		const FVector Position = Level->GetActorTransform().InverseTransformPosition(Droid.Transform.GetLocation());
		if (!Level->Layout.Rooms.ContainsByPredicate([&](const FLevelRoom& Room)
		{
			return FMath::Abs(Position.X - Room.Center.X) < Room.HalfSize.X - 100 && FMath::Abs(Position.Y - Room.Center.Y) < Room.HalfSize.Y - 100 &&
				FMath::Abs(Position.Z - Room.Center.Z - 90) < 10 && (Level->ProgressFlags & Room.RequiredFlags) == Room.RequiredFlags;
		})) { LastError = TEXT("Every droid must be in a safe reachable room before checkpointing."); return nullptr; }
	}
	for (AActor* Actor : Level->GameplayActors)
	{
		FGeneratedEntitySave Entity;
		Entity.Transform = Actor->GetActorTransform();
		if (AGeneratedLevelControl* Control = Cast<AGeneratedLevelControl>(Actor))
		{
			if (Control->Mechanism) { continue; }
			Entity.Type = 0; Entity.Id = Control->Placement.Id; Entity.Used = Control->bWasUsed;
		}
		else if (AGeneratedLevelLoot* Loot = Cast<AGeneratedLevelLoot>(Actor))
		{
			Entity.Type = Loot->StableId >= 9000 ? 4 : 1; Entity.Id = Loot->StableId; Entity.Used = Loot->bWasUsed; Entity.Item = Loot->InventoryItem;
		}
		else if (AGeneratedLevelEnemy* Enemy = Cast<AGeneratedLevelEnemy>(Actor))
		{
			Entity.Type = 2; Entity.Id = Enemy->StableId; Entity.Health = Enemy->Health;
			if (Save->Schema >= 7 && Enemy->Health > 0) { Entity.Item = Enemy->DeathItem; }
		}
		else if (AGeneratedShopTerminal* Shop = Cast<AGeneratedShopTerminal>(Actor)) { Save->ShopStock = Shop->Stock; continue; }
		else if (AGeneratedChest* Chest = Cast<AGeneratedChest>(Actor))
		{
			if (Save->Schema < 8 || !Chest->ContainerInventoryComponent) { LastError = TEXT("Chest cannot be saved in this campaign schema."); return nullptr; }
			FGeneratedChestSave State; State.Id = Chest->StableId; State.Items = Chest->ContainerInventoryComponent->Inventory;
			Save->Chests.Add(MoveTemp(State)); continue;
		}
		else { continue; }
		Save->Entities.Add(Entity);
	}
	for (ALevelMechanism* Mechanism : Level->Mechanisms)
	{
		FGeneratedEntitySave Entity;
		Entity.Type = 3; Entity.Id = Mechanism->StableId; Entity.Used = Mechanism->bOpen;
		Entity.Travel = Mechanism->Travel; Entity.Target = Mechanism->Target; Entity.Transform = Mechanism->GetActorTransform();
		Save->Entities.Add(Entity);
	}
	if (ContainsDemolitionCharge(*Save))
	{
		if (Save->Schema != 8) { LastError = TEXT("Demolition charges require a standalone physical campaign checkpoint."); return nullptr; }
		Save->Schema = 9;
	}
	return Save;
}

bool AGeneratedCampaignGameMode::PrepareLossFreeEvacuation(AGeneratedLevel*& OutCandidate, UGeneratedCampaignSave*& OutCheckpoint, FString& Error)
{
	if (!CheckDemolitionEvacuationReady(Error)) { return false; }
	const FLevelRecipe& Current = Builder->CurrentLevel->Layout.Recipe;
	if (Current.Base < 1 || Current.Base >= 11 || !Approved.IsValidIndex(Current.Base) || SaveSequence < 1 || SaveSequence == MAX_int32 || !CampaignId.IsValid())
	{ Error = TEXT("Cannot prepare an evacuation destination or checkpoint for this base."); return false; }
	const FLevelLayout& Destination = Approved[Current.Base];
	if (Destination.Recipe.Mission != Current.Mission || Destination.Recipe.Base != Current.Base + 1 || Destination.Recipe.GeneratorVersion != Current.GeneratorVersion)
	{ Error = TEXT("The approved evacuation destination does not follow the current base."); return false; }
	AGeneratedLevel* Candidate = Builder->BuildCandidate(Destination);
	if (!Candidate) { Error = Builder->LastError; return false; }
	if (!Populate(Candidate) || !CanPublishCandidate(Candidate->Layout))
	{ Error = LastError; Candidate->Destroy(); return false; }
	UGeneratedCampaignSave* Checkpoint = CaptureSnapshot(Candidate, true, true);
	if (!Checkpoint) { Error = LastError; Candidate->Destroy(); return false; }
	Checkpoint->Sequence = SaveSequence + 1;
	if (!Checkpoint->Seal(Error) || !Checkpoint->Validate(Error)) { Candidate->Destroy(); return false; }
	OutCandidate = Candidate; OutCheckpoint = Checkpoint; Error.Empty(); return true;
}

bool AGeneratedCampaignGameMode::CompleteLossFreeEvacuation(FString& Error)
{
	AGeneratedLevel* Candidate = nullptr;
	UGeneratedCampaignSave* Checkpoint = nullptr;
	if (!PrepareLossFreeEvacuation(Candidate, Checkpoint, Error)) { return false; }
	if (!CheckDemolitionEvacuationReady(Error)) { Candidate->Destroy(); return false; }
	if (!PublishCandidate(Candidate) || !VerifyCheckpointGeneration(SaveSlot, SaveSequence, SaveChecksum, LastError))
	{ Error = LastError; Candidate->Destroy(); return false; }
	const FString MarkerSlot = SaveSlot + TEXT(".EvacuationPending");
	UGeneratedEvacuationIntent* Intent = NewObject<UGeneratedEvacuationIntent>(this);
	Intent->CampaignId = CampaignId; Intent->PreviousSequence = SaveSequence; Intent->PreviousChecksum = SaveChecksum;
	Intent->DestinationSequence = Checkpoint->Sequence; Intent->DestinationChecksum = Checkpoint->Checksum;
	if (!Intent->Seal(Error)) { Candidate->Destroy(); return false; }
	if (!UGameplayStatics::SaveGameToSlot(Intent, MarkerSlot, 0))
	{ Error = TEXT("Cannot write the evacuation intent marker; recovery may be required."); Candidate->Destroy(); return false; }
	UGeneratedEvacuationIntent* Marker = Cast<UGeneratedEvacuationIntent>(UGameplayStatics::LoadGameFromSlot(MarkerSlot, 0));
	if (!Marker || !Marker->Validate(LastError) || Marker->Checksum != Intent->Checksum)
	{ Error = TEXT("Cannot verify the evacuation intent marker; recovery is required."); Candidate->Destroy(); return false; }
	const int32 PreviousSequence = SaveSequence;
	const FString PreviousChecksum = SaveChecksum;
	if (!WriteSave(Checkpoint, 0, true))
	{ Error = LastError + TEXT(" Evacuation recovery is required."); Candidate->Destroy(); return false; }
#if WITH_DEV_AUTOMATION_TESTS
	if (EvacuationAfterWriteForTest) { EvacuationAfterWriteForTest(); }
#endif
	Marker = Cast<UGeneratedEvacuationIntent>(UGameplayStatics::LoadGameFromSlot(MarkerSlot, 0));
	if (!Marker || !Marker->Validate(LastError) || Marker->Checksum != Intent->Checksum)
	{
		SaveSequence = PreviousSequence; SaveChecksum = PreviousChecksum;
		Error = TEXT("The evacuation intent marker changed or disappeared; recovery is required."); Candidate->Destroy(); return false;
	}
	UGameplayStatics::DeleteGameInSlot(MarkerSlot, 0);
	if (UGameplayStatics::DoesSaveGameExist(MarkerSlot, 0))
	{
		SaveSequence = PreviousSequence; SaveChecksum = PreviousChecksum;
		Error = TEXT("Cannot clear the evacuation intent marker; recovery is required."); Candidate->Destroy(); return false;
	}
	Builder->Commit(Candidate);
	EscapeCountdown = FBaseEscapeCountdown(); PlantedDemolitionCharge = F_InventoryItem(); PlantedDemolitionActor.Reset();
	SquadAtDetonation.Empty(); EntrancePresenceAtDetonation.Empty(); ControlledDroidAtDetonation.Invalidate(); ControlledHealthAtDetonation = 0; DetonationAssessment = FBaseDetonationAssessment(); HasDetonationPresence = false;
	EscapeLiftApproaches.Empty();
	PendingRestore = Checkpoint; AwaitingNavigation = true; NavigationWait = 0;
	if (AGeneratedCampaignController* PC = PlayerController())
	{
		if (AGeneratedCampaignPlayer* Pawn = Cast<AGeneratedCampaignPlayer>(PC->GetPawn())) { Pawn->ResetMovement(); Pawn->DisableInput(PC); }
	}
	Error.Empty(); return true;
}

bool AGeneratedCampaignGameMode::WriteSave(UGeneratedCampaignSave* Save, int32 NextSequence, bool EvacuationWrite)
{
	if (!Save || SaveSequence == MAX_int32 || NextSequence < 0 || (NextSequence && (NextSequence <= SaveSequence || (SaveSequence > 0 && NextSequence % 2 == SaveSequence % 2))))
	{ LastError = TEXT("Invalid checkpoint or save sequence overflow."); return false; }
	Save->Sequence = NextSequence ? NextSequence : SaveSequence + 1;
	if (!Save->Seal(LastError) || !Save->Validate(LastError) || !VerifyCheckpointGeneration(SaveSlot, SaveSequence, SaveChecksum, LastError, EvacuationWrite)) { return false; }
	const FString Slot = SaveSlot + (Save->Sequence % 2 ? TEXT(".A") : TEXT(".B"));
	if (UGameplayStatics::DoesSaveGameExist(Slot, 0))
	{
		UGeneratedCampaignSave* Existing = Cast<UGeneratedCampaignSave>(UGameplayStatics::LoadGameFromSlot(Slot, 0));
		if (!Existing || !Existing->Validate(LastError) || Existing->Sequence > SaveSequence)
		{
			LastError = TEXT("Checkpoint changed externally or is incompatible; refusing to overwrite it.");
			return false;
		}
	}
	if (!UGameplayStatics::SaveGameToSlot(Save, Slot, 0)) { LastError = TEXT("Checkpoint write failed; the previous slot is retained."); return false; }
	UGeneratedCampaignSave* ReadBack = Cast<UGeneratedCampaignSave>(UGameplayStatics::LoadGameFromSlot(Slot, 0));
#if WITH_DEV_AUTOMATION_TESTS
	if (EvacuationWrite && FailEvacuationReadBackForTest) { ReadBack = nullptr; }
#endif
#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
	FString EvacuationSmokePhase;
	if (EvacuationWrite && FParse::Value(FCommandLine::Get(), TEXT("EvacuationCommitSmoke="), EvacuationSmokePhase) && EvacuationSmokePhase == TEXT("pending")) { ReadBack = nullptr; }
#endif
	if (!ReadBack || !ReadBack->Validate(LastError) || ReadBack->Checksum != Save->Checksum)
	{
		LastError = TEXT("Checkpoint verification failed; the previous slot is retained.");
		return false;
	}
	SaveSequence = Save->Sequence; SaveChecksum = Save->Checksum;
	return true;
}

bool AGeneratedCampaignGameMode::EnsureCampaignIdentity(FString& Error)
{
	Error.Empty();
	if (CampaignId.IsValid()) { return VerifyCheckpointGeneration(SaveSlot, SaveSequence, SaveChecksum, Error); }
	if (!Builder || !Builder->CurrentLevel || AwaitingNavigation) { Error = TEXT("Campaign is not ready to bind a guest."); return false; }
	CampaignId = FGuid::NewGuid();
	UGeneratedCampaignSave* Save = Snapshot(Builder->CurrentLevel, false);
	if (!Save || !WriteSave(Save))
	{ CampaignId.Invalidate(); Error = LastError; return false; }
	if (AGeneratedCampaignWorldState* State = GetWorld()->GetGameState<AGeneratedCampaignWorldState>())
	{ State->WorldDescriptor.CampaignId = CampaignId; State->ForceNetUpdate(); }
	return true;
}

bool AGeneratedCampaignGameMode::CreditGold(int32 Amount, FString& Error)
{
	if (GetNetMode() != NM_Standalone || Amount <= 0 || Gold < 0 || Amount > MAX_int32 - Gold)
	{
		Error = TEXT("Gold credit is invalid, exceeds wallet capacity, or is not standalone.");
		if (AGeneratedCampaignController* PC = PlayerController()) { PC->Message(Error, true); }
		return false;
	}
	Gold += Amount;
	if (AGeneratedCampaignController* PC = PlayerController())
	{
		PC->Message(FString::Printf(TEXT("Recovered %d gold; shared balance %d."), Amount, Gold));
		PC->RefreshCampaignInventoryUI();
	}
	return true;
}

bool AGeneratedCampaignGameMode::SaveCampaign()
{
	if (!Builder || !Builder->CurrentLevel || AwaitingNavigation) { Report(TEXT("Level is not ready for checkpointing.")); return false; }
	UGeneratedCampaignSave* Save = Snapshot(Builder->CurrentLevel, false);
	if (!Save || !WriteSave(Save)) { Report(LastError); return false; }
	if (AGeneratedCampaignController* PC = PlayerController()) { PC->Message(TEXT("Checkpoint saved and verified.")); }
	LastError.Empty();
	return true;
}

bool AGeneratedCampaignGameMode::DescribeSaveSlot(bool Automatic, int32 Slot, FString& Description)
{
	if (GetNetMode() != NM_Standalone || !CampaignId.IsValid() || Slot < 1 || Slot > (Automatic ? 3 : 10))
	{ Description = TEXT("Save selection requires a ready standalone campaign and a valid slot."); return false; }
	const FString Base = SaveSlot + (Automatic ? FString::Printf(TEXT(".Auto%02d"), Slot) : FString::Printf(TEXT(".Manual%02d"), Slot));
	UGeneratedCampaignSave* Save = nullptr;
	if (!ReadCheckpointPair(Base, Save, Description, &CampaignId)) { return false; }
	TMap<int32, TPair<int32, FString>>& Generations = Automatic ? AutosaveGenerations : ManualGenerations;
	if (const TPair<int32, FString>* Known = Generations.Find(Slot); Known &&
		(Known->Key != (Save ? Save->Sequence : 0) || Known->Value != (Save ? Save->Checksum : FString())))
	{ Description = TEXT("Save slot changed externally; refusing to proceed."); return false; }
	Generations.FindOrAdd(Slot) = TPair<int32, FString>(Save ? Save->Sequence : 0, Save ? Save->Checksum : FString());
	Description = Save ? FString::Printf(TEXT("%s slot %d: mission %d base %d, generation %d."), Automatic ? TEXT("Autosave") : TEXT("Manual"), Slot, Save->Recipe.Mission, Save->Recipe.Base, Save->Sequence) :
		FString::Printf(TEXT("%s slot %d: empty."), Automatic ? TEXT("Autosave") : TEXT("Manual"), Slot);
	return true;
}

bool AGeneratedCampaignGameMode::SaveManualCampaign(int32 Slot)
{
	if (GetNetMode() != NM_Standalone || Slot < 1 || Slot > 10 || !Builder || !Builder->CurrentLevel || AwaitingNavigation || !CampaignId.IsValid())
	{ Report(TEXT("Manual save requires a ready standalone campaign and slot 1-10.")); return false; }
	if (!VerifyCheckpointGeneration(SaveSlot, SaveSequence, SaveChecksum, LastError)) { Report(LastError); return false; }
	UGeneratedCampaignSave* Save = Snapshot(Builder->CurrentLevel, false);
	if (!Save) { Report(LastError); return false; }
	const FString ManualBase = SaveSlot + FString::Printf(TEXT(".Manual%02d"), Slot);
	if (const TPair<int32, FString>* Known = ManualGenerations.Find(Slot); Known && !VerifyCheckpointGeneration(ManualBase, Known->Key, Known->Value, LastError))
	{ Report(LastError); return false; }
	UGeneratedCampaignSave* Existing = nullptr;
	if (!ReadCheckpointPair(ManualBase, Existing, LastError, &CampaignId)) { Report(LastError); return false; }
	ManualGenerations.FindOrAdd(Slot) = TPair<int32, FString>(Existing ? Existing->Sequence : 0, Existing ? Existing->Checksum : FString());
	const FString PreviousSlot = SaveSlot, PreviousChecksum = SaveChecksum;
	const int32 PreviousSequence = SaveSequence;
	bool Written = false;
	{
		ON_SCOPE_EXIT { SaveSlot = PreviousSlot; SaveSequence = PreviousSequence; SaveChecksum = PreviousChecksum; };
		SaveSlot = ManualBase; SaveSequence = Existing ? Existing->Sequence : 0; SaveChecksum = Existing ? Existing->Checksum : FString();
		Written = WriteSave(Save);
	}
	if (!Written) { Report(LastError); return false; }
	ManualGenerations.FindOrAdd(Slot) = TPair<int32, FString>(Save->Sequence, Save->Checksum);
	if (AGeneratedCampaignController* PC = PlayerController()) { PC->Message(FString::Printf(TEXT("Manual slot %d saved and verified."), Slot)); }
	LastError.Empty(); return true;
}

bool AGeneratedCampaignGameMode::LoadManualCampaign(int32 Slot)
{
	if (GetNetMode() != NM_Standalone || Slot < 1 || Slot > 10 || !Builder || AwaitingNavigation || !CampaignId.IsValid())
	{ Report(TEXT("Manual restore requires a ready standalone campaign and slot 1-10.")); return false; }
	if (!VerifyCheckpointGeneration(SaveSlot, SaveSequence, SaveChecksum, LastError)) { Report(LastError); return false; }
	const FString ManualBase = SaveSlot + FString::Printf(TEXT(".Manual%02d"), Slot);
	if (const TPair<int32, FString>* Known = ManualGenerations.Find(Slot); Known && !VerifyCheckpointGeneration(ManualBase, Known->Key, Known->Value, LastError))
	{ Report(LastError); return false; }
	UGeneratedCampaignSave* Save = nullptr;
	if (!ReadCheckpointPair(ManualBase, Save, LastError, &CampaignId)) { Report(LastError); return false; }
	ManualGenerations.FindOrAdd(Slot) = TPair<int32, FString>(Save ? Save->Sequence : 0, Save ? Save->Checksum : FString());
	if (!Save) { Report(TEXT("No manual save exists in that slot.")); return false; }
	return RestoreCampaign(Save, true);
}

bool AGeneratedCampaignGameMode::SaveAutosave()
{
	if (GetNetMode() != NM_Standalone || !Builder || !Builder->CurrentLevel || AwaitingNavigation || !CampaignId.IsValid())
	{ Report(TEXT("Autosave requires a ready standalone campaign.")); return false; }
	if (!VerifyCheckpointGeneration(SaveSlot, SaveSequence, SaveChecksum, LastError)) { Report(LastError); return false; }
	UGeneratedCampaignSave* SnapshotSave = Snapshot(Builder->CurrentLevel, false);
	if (!SnapshotSave) { Report(LastError); return false; }
	UGeneratedCampaignSave* Slots[3] = {nullptr, nullptr, nullptr};
	int32 Oldest = 0, Highest = 0;
	for (int32 Index = 0; Index < 3; ++Index)
	{
		const FString Base = SaveSlot + FString::Printf(TEXT(".Auto%02d"), Index + 1);
		if (const TPair<int32, FString>* Known = AutosaveGenerations.Find(Index + 1); Known && !VerifyCheckpointGeneration(Base, Known->Key, Known->Value, LastError))
		{ Report(LastError); return false; }
		if (!ReadCheckpointPair(Base, Slots[Index], LastError, &CampaignId)) { Report(LastError); return false; }
		AutosaveGenerations.FindOrAdd(Index + 1) = TPair<int32, FString>(Slots[Index] ? Slots[Index]->Sequence : 0, Slots[Index] ? Slots[Index]->Checksum : FString());
		if (Slots[Index])
		{
			for (int32 Previous = 0; Previous < Index; ++Previous)
			{ if (Slots[Previous] && Slots[Previous]->Sequence == Slots[Index]->Sequence) { Report(TEXT("Autosave generations conflict; refusing to overwrite.")); return false; } }
			Highest = FMath::Max(Highest, Slots[Index]->Sequence);
		}
		if ((Slots[Oldest] && !Slots[Index]) || (Slots[Oldest] && Slots[Index] && Slots[Index]->Sequence < Slots[Oldest]->Sequence)) { Oldest = Index; }
	}
	if (Highest >= MAX_int32 - 1) { Report(TEXT("Autosave sequence overflow.")); return false; }
	int32 NextSequence = Highest + 1;
	if (Slots[Oldest] && NextSequence % 2 == Slots[Oldest]->Sequence % 2) { ++NextSequence; }
	const FString PreviousSlot = SaveSlot, PreviousChecksum = SaveChecksum;
	const int32 PreviousSequence = SaveSequence;
	bool Written = false;
	{
		ON_SCOPE_EXIT { SaveSlot = PreviousSlot; SaveSequence = PreviousSequence; SaveChecksum = PreviousChecksum; };
		SaveSlot = PreviousSlot + FString::Printf(TEXT(".Auto%02d"), Oldest + 1);
		SaveSequence = Slots[Oldest] ? Slots[Oldest]->Sequence : 0;
		SaveChecksum = Slots[Oldest] ? Slots[Oldest]->Checksum : FString();
		Written = WriteSave(SnapshotSave, NextSequence);
	}
	if (!Written) { Report(LastError); return false; }
	AutosaveGenerations.FindOrAdd(Oldest + 1) = TPair<int32, FString>(SnapshotSave->Sequence, SnapshotSave->Checksum);
	if (AGeneratedCampaignController* PC = PlayerController()) { PC->Message(FString::Printf(TEXT("Autosave %d saved and verified."), Oldest + 1)); }
	LastError.Empty(); return true;
}

bool AGeneratedCampaignGameMode::LoadAutosave(int32 Slot)
{
	if (GetNetMode() != NM_Standalone || Slot < 1 || Slot > 3 || !Builder || AwaitingNavigation || !CampaignId.IsValid())
	{ Report(TEXT("Autosave restore requires a ready standalone campaign and slot 1-3.")); return false; }
	if (!VerifyCheckpointGeneration(SaveSlot, SaveSequence, SaveChecksum, LastError)) { Report(LastError); return false; }
	const FString Base = SaveSlot + FString::Printf(TEXT(".Auto%02d"), Slot);
	if (const TPair<int32, FString>* Known = AutosaveGenerations.Find(Slot); Known && !VerifyCheckpointGeneration(Base, Known->Key, Known->Value, LastError))
	{ Report(LastError); return false; }
	UGeneratedCampaignSave* Save = nullptr;
	if (!ReadCheckpointPair(Base, Save, LastError, &CampaignId)) { Report(LastError); return false; }
	AutosaveGenerations.FindOrAdd(Slot) = TPair<int32, FString>(Save ? Save->Sequence : 0, Save ? Save->Checksum : FString());
	if (!Save) { Report(TEXT("No autosave exists in that slot.")); return false; }
	return RestoreCampaign(Save, true);
}

bool AGeneratedCampaignGameMode::PrepareSessionLeave(AGeneratedCampaignController* Guest, int32 Epoch, const FGuid& ExpectedCampaign, const FGuid& ProfileId, const FGuid& TransferId, bool RetainLock, FString& Error)
{
	Error.Empty();
	if (!HasAuthority() || GetNetMode() != NM_ListenServer || SessionEnding || !IsValid(Guest) || Guest->GetWorld() != GetWorld() || Guest->IsLocalController() ||
		!Guest->IsWorldReadyFor(Epoch) || !CampaignId.IsValid() || ExpectedCampaign != CampaignId)
	{ Error = TEXT("Leave request is unauthorized, stale, or the session is ending."); return false; }
	const bool Pending = Guest->GuestOfferProfile != nullptr;
	const bool Accepted = Guest->AcceptedGuestTransfer.IsValid();
	if ((Pending && Accepted) || (Pending && (Guest->GuestOfferProfile->ProfileId != ProfileId || Guest->GuestOfferProfile->PendingTransfer != TransferId)) ||
		(Accepted && (Guest->AcceptedGuestProfile != ProfileId || Guest->AcceptedGuestTransfer != TransferId)) ||
		(!Pending && !Accepted && (ProfileId.IsValid() || TransferId.IsValid())))
	{ Error = TEXT("Leave state changed or does not match the connection; retry or recover the profile."); return false; }
	if ((Pending || Accepted) && !RetainLock)
	{ Error = TEXT("The guest transfer is unresolved. Ask the host to cancel/return it or explicitly leave with the profile locked."); return false; }
	if (!SaveCampaign()) { Error = LastError.IsEmpty() ? TEXT("Host checkpoint failed; leave was not approved.") : LastError; return false; }
	return true;
}

bool AGeneratedCampaignGameMode::PrepareSessionEnd(AGeneratedCampaignController* Host, FString& Error)
{
	Error.Empty();
	if (!HasAuthority() || GetNetMode() != NM_ListenServer || !Host || Host != PlayerController() || !Host->IsLocalController())
	{ Error = TEXT("Only the active listen host can end this session."); return false; }
	if (SessionEnding) { return VerifyCheckpointGeneration(SaveSlot, SaveSequence, SaveChecksum, Error); }
	if (!GuestTransfers.IsEmpty())
	{ Error = TEXT("Guest reservations remain. Return connected guests or keep hosting until disconnected guests reconnect and recover."); return false; }
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		const AGeneratedCampaignController* Guest = Cast<AGeneratedCampaignController>(It->Get());
		if (Guest && Guest != Host)
		{ Error = TEXT("A guest is still connected. Resolve transfers and ask every guest to leave before ending."); return false; }
	}
	if (!UGameplayStatics::SetGamePaused(GetWorld(), true))
	{ Error = TEXT("Could not pause the campaign for its final checkpoint; session remains active."); return false; }
	if (!SaveCampaign())
	{
		UGameplayStatics::SetGamePaused(GetWorld(), false);
		Error = LastError.IsEmpty() ? TEXT("Final host checkpoint failed; session remains active.") : LastError; return false;
	}
	SessionEnding = true;
	return true;
}

void AGeneratedCampaignGameMode::AbortSessionEnd()
{
	SessionEnding = false;
	UGameplayStatics::SetGamePaused(GetWorld(), false);
}

bool AGeneratedCampaignGameMode::GuestSlotReady(AGeneratedCampaignController* Host, int32 Slot, FString& Error) const
{
	if (!HasAuthority() || !Host || Host != PlayerController() || !Host->IsLocalController() || AwaitingNavigation ||
		!Builder || !Builder->CurrentLevel || !ItemCatalog || !Squad.IsValidIndex(Slot) || !IsValid(Squad[Slot]))
	{ Error = TEXT("Host, level or guest slot is unavailable."); return false; }
	const AGeneratedCampaignPlayer* Droid = Squad[Slot];
	if (Droid->GetController() && !Droid->GetController()->IsA<AAIController>())
	{ Error = TEXT("A human-controlled droid cannot be replaced."); return false; }
	for (const AActor* Actor : Builder->CurrentLevel->GameplayActors)
	{
		if (const ALevelLiftLink* Link = Cast<ALevelLiftLink>(Actor))
		{
			if (Link->Passenger == Droid || Link->Waiting.ContainsByPredicate([Droid](const FLevelLiftTicket& Ticket) { return Ticket.Character == Droid; }))
			{ Error = TEXT("A guest slot cannot change while its droid is using a lift."); return false; }
		}
	}
	for (const ALevelMechanism* Mechanism : Builder->CurrentLevel->Mechanisms)
	{
		if (Mechanism && Mechanism->bLift && Droid->GetMovementBase() == Mechanism->Mesh)
		{ Error = TEXT("A guest slot cannot change while its droid is on a lift."); return false; }
	}
	return true;
}

void AGeneratedCampaignGameMode::ApplyGuestSlot(int32 Slot, const FGeneratedDroidSave& State)
{
	AGeneratedCampaignPlayer* Droid = Squad[Slot];
	Droid->ResetMovement(); Droid->SetBase(nullptr);
	Droid->DroidId = State.DroidId; Droid->SquadSlot = Slot; Droid->Health = State.Health;
	Droid->HoldPosition = State.Hold; Droid->Rallying = State.Rally;
	Droid->Bag->Inventory = State.Inventory; Droid->Items->Equipment = State.Equipment;
	Droid->Items->Energy = State.Energy; Droid->Items->AttackWait = State.AttackWait; Droid->Items->ReloadWait = State.ReloadWait;
	Droid->Items->PowerEquipment = State.PowerEquipment; Droid->Items->PhysicalPower = State.PowerEquipment.Num() == 2;
	Droid->SetActorTransform(State.Transform, false, nullptr, ETeleportType::TeleportPhysics);
	if (State.Health > 0) { Droid->GetCharacterMovement()->SetMovementMode(MOVE_Walking); }
	else { Droid->GetCharacterMovement()->DisableMovement(); }
	if (!Droid->GetController()) { Droid->SpawnDefaultController(); }
	Droid->ForceNetUpdate();
}

bool AGeneratedCampaignGameMode::RecoverSquadExport(AGeneratedCampaignController* Host, const FGuid& ProfileId, FString& Error)
{
	Error.Empty();
	if (GetNetMode() != NM_Standalone || !HasAuthority() || !Host || Host != PlayerController() || !Host->IsLocalController() || AwaitingNavigation)
	{ Error = TEXT("Export recovery requires the ready standalone source campaign."); return false; }
	UGeneratedDroidProfile* Profile = nullptr;
	if (!FDroidGuestProfileStore::Load(ProfileId, Profile, Error) || !Profile)
	{ if (Error.IsEmpty()) { Error = TEXT("Export profile not found."); } return false; }
	if ((Profile->Version != 4 && Profile->Version != 5) || !CampaignId.IsValid() || Profile->BoundCampaignId != CampaignId)
	{ Error = TEXT("Profile is not a staged or retired export bound to this campaign."); return false; }
	if (!VerifyCheckpointGeneration(SaveSlot, SaveSequence, SaveChecksum, Error)) { return false; }
	const FDroidReturnReceipt* Receipt = GuestReceipts.FindByPredicate([&](const FDroidReturnReceipt& Entry) { return Entry.TransferId == Profile->PendingTransfer; });
	if (Receipt)
	{
		if (Profile->Version != 4 || Receipt->ProfileId != ProfileId || Receipt->CampaignId != CampaignId || Receipt->Returned.DroidId != Profile->Droid.DroidId)
		{ Error = TEXT("Export receipt conflicts with the staged identity."); return false; }
		const int32 Sequence = Profile->Sequence; const FString Checksum = Profile->Checksum;
		return Profile->CompleteLocalExport(*Receipt, Error) && FDroidGuestProfileStore::Write(Profile, Sequence, Checksum, Error);
	}
	if (GuestTransfers.ContainsByPredicate([&](const FDroidGuestTransfer& Entry) { return Entry.TransferId == Profile->PendingTransfer; }))
	{ Error = TEXT("Export identity conflicts with an active guest transfer."); return false; }
	const FDroidCancellationReceipt* Existing = GuestCancellations.FindByPredicate([&](const FDroidCancellationReceipt& Entry) { return Entry.TransferId == Profile->PendingTransfer; });
	FDroidCancellationReceipt Cancellation;
	if (Existing)
	{
		if (Existing->CampaignId != CampaignId || Existing->ProfileId != ProfileId || Existing->DroidId != Profile->Droid.DroidId)
		{ Error = TEXT("Export retirement record conflicts with the staged identity."); return false; }
		Cancellation = *Existing;
	}
	else
	{
		if (Profile->Version == 5 || GuestCancellations.Num() >= 256 || !Builder || !Builder->CurrentLevel)
		{ Error = TEXT("Export retirement record is missing or the journal is full."); return false; }
		UGeneratedCampaignSave* Candidate = Snapshot(Builder->CurrentLevel, false);
		if (!Candidate || Candidate->Schema < 5) { Error = LastError.IsEmpty() ? TEXT("Source campaign is not ready to record retirement.") : LastError; return false; }
		Cancellation.CampaignId = CampaignId; Cancellation.ProfileId = ProfileId;
		Cancellation.TransferId = Profile->PendingTransfer; Cancellation.DroidId = Profile->Droid.DroidId;
		Candidate->GuestCancellations.Add(Cancellation);
		if (!WriteSave(Candidate)) { Error = LastError; return false; }
		GuestCancellations = Candidate->GuestCancellations;
#if WITH_DEV_AUTOMATION_TESTS
		if (ExportAfterRetirementCommitForTest && !ExportAfterRetirementCommitForTest()) { Error = TEXT("Injected interruption after retirement checkpoint."); return false; }
#endif
	}
	if (Profile->Version == 5) { return true; }
	const int32 Sequence = Profile->Sequence; const FString Checksum = Profile->Checksum;
	return Profile->RetireLocalExport(Cancellation, Error) && FDroidGuestProfileStore::Write(Profile, Sequence, Checksum, Error);
}

bool AGeneratedCampaignGameMode::ExportSquadMember(AGeneratedCampaignController* Host, int32 Slot, FGuid& ProfileId, FString& Error)
{
	Error.Empty(); ProfileId.Invalidate();
	if (GetNetMode() != NM_Standalone || !GuestSlotReady(Host, Slot, Error))
	{ if (Error.IsEmpty()) { Error = TEXT("Squad export requires a ready standalone campaign and unpossessed droid."); } return false; }
	if (GuestTransfers.ContainsByPredicate([Slot](const FDroidGuestTransfer& Transfer) { return Transfer.Slot == Slot; }) ||
		Squad[Slot]->Health <= 0 || GuestReceipts.Num() >= 256)
	{ Error = TEXT("Cannot export a reserved or disabled droid, or export journal is full."); return false; }
	const AGeneratedCampaignPlayer* Droid = Squad[Slot];
	if (!Droid->Bag || !Droid->Items) { Error = TEXT("Droid inventory is unavailable for export."); return false; }
	if (Droid->Bag->Inventory.ContainsByPredicate(UItemisationLibrary::IsDemolitionCharge) ||
		Droid->Items->Equipment.ContainsByPredicate(UItemisationLibrary::IsDemolitionCharge) ||
		Droid->Items->PowerEquipment.ContainsByPredicate(UItemisationLibrary::IsDemolitionCharge))
	{ Error = TEXT("Remove demolition charges before exporting a droid profile."); return false; }
	if (!EnsureCampaignIdentity(Error)) { return false; }
	UGeneratedCampaignSave* Candidate = Snapshot(Builder->CurrentLevel, false);
	if (!Candidate) { Error = LastError; return false; }
	if (FDroidGuestTransferRules::ContainsDemolitionCharge(Candidate->Squad[Slot]))
	{ Error = TEXT("Remove demolition charges before exporting a droid profile."); return false; }
	const int32 SourceSequence = SaveSequence; const FString SourceChecksum = SaveChecksum;
	UGeneratedDroidProfile* Profile = NewObject<UGeneratedDroidProfile>(this);
	Profile->Version = 4; Profile->ProfileId = FGuid::NewGuid(); Profile->ItemCatalogHash = Candidate->ItemCatalogHash;
	Profile->Droid = Candidate->Squad[Slot]; Profile->PendingTransfer = FGuid::NewGuid();
	Profile->DispatchPrepared = true; Profile->BoundCampaignId = CampaignId; ProfileId = Profile->ProfileId;
	if (!Profile->Seal(Error) || !FDroidGuestProfileStore::Write(Profile, 0, FString(), Error))
	{ Error = TEXT("Export staging failed; droid unchanged. Profile may remain locked: ") + ProfileId.ToString() + TEXT(". ") + Error; return false; }
#if WITH_DEV_AUTOMATION_TESTS
	if (ExportAfterStagingForTest) { ExportAfterStagingForTest(); }
#endif
	if (SaveSequence != SourceSequence || SaveChecksum != SourceChecksum ||
		GuestCancellations.ContainsByPredicate([&](const FDroidCancellationReceipt& Entry) { return Entry.TransferId == Profile->PendingTransfer; }))
	{ Error = TEXT("Campaign changed while export was staged; profile remains locked for reconciliation: ") + ProfileId.ToString(); return false; }
	FDroidReturnReceipt Receipt; Receipt.CampaignId = CampaignId; Receipt.ProfileId = ProfileId;
	Receipt.TransferId = Profile->PendingTransfer; Receipt.Returned = Profile->Droid;
	FGeneratedDroidSave Replacement; Replacement.DroidId = FGuid::NewGuid(); Replacement.Slot = Slot;
	Replacement.Transform = Profile->Droid.Transform; Replacement.Inventory.SetNum(64);
	Replacement.Equipment.SetNum(int32(E_EquipmentSlot::ES_TotalCount)); Replacement.Energy = 0;
	if (Candidate->Schema >= 6)
	{
		UItemEquipmentComponent* Power = NewObject<UItemEquipmentComponent>(this);
		if (!Power->InitializePower((int64(Replacement.DroidId.A) << 16) ^ Replacement.DroidId.D, 0, false)) { Error = Power->LastError; return false; }
		Replacement.PowerEquipment = Power->PowerEquipment;
	}
	Candidate->Squad[Slot] = MoveTemp(Replacement); Candidate->GuestReceipts.Add(Receipt);
	if (!WriteSave(Candidate))
	{ Error = TEXT("Export checkpoint was not verified; staged profile remains locked: ") + ProfileId.ToString() + TEXT(". ") + LastError; return false; }
	GuestReceipts = Candidate->GuestReceipts; ApplyGuestSlot(Slot, Candidate->Squad[Slot]);
	if (!RecoverSquadExport(Host, ProfileId, Error))
	{ Error = TEXT("Export checkpoint committed; recover locked profile ") + ProfileId.ToString() + TEXT(" in this campaign. ") + Error; return false; }
	return true;
}

bool AGeneratedCampaignGameMode::ImportGuest(AGeneratedCampaignController* Host, UGeneratedDroidProfile& Profile, int32 Slot, FString& Error)
{
	Error.Empty();
	if (!GuestSlotReady(Host, Slot, Error) || !Profile.Validate(Error)) { return false; }
	if (Profile.Version >= 4) { Error = TEXT("A staged or retired local export cannot be imported."); return false; }
	if (!Profile.PendingTransfer.IsValid() || (Profile.Version >= 2 && !Profile.DispatchPrepared))
	{ Error = TEXT("Guest profile must be locked and dispatch-prepared before import."); return false; }
	if ((Profile.Version == 3 && (!CampaignId.IsValid() || Profile.BoundCampaignId != CampaignId)) ||
		GuestCancellations.ContainsByPredicate([&](const FDroidCancellationReceipt& Entry) { return Entry.TransferId == Profile.PendingTransfer; }))
	{ Error = TEXT("Guest transfer is bound to another campaign or has been cancelled."); return false; }
	UGeneratedCampaignSave* Candidate = Snapshot(Builder->CurrentLevel, false);
	if (!Candidate) { Error = LastError; return false; }
	TArray<F_InventoryItem> WorldItems;
	for (const FGeneratedEntitySave& Entity : Candidate->Entities)
	{ if ((Entity.Type == 1 || Entity.Type == 4) && !Entity.Used) { WorldItems.Add(Entity.Item); } }
	for (const FGeneratedChestSave& Chest : Candidate->Chests) { WorldItems.Append(Chest.Items); }
	for (const FGeneratedShopEntry& Entry : Candidate->ShopStock) { WorldItems.Add(Entry.Item); }
	TArray<FGeneratedDroidSave> Active; TArray<FDroidGuestTransfer> Transfers;
	FGeneratedDroidSave Imported = Profile.Droid;
	if (Candidate->Schema >= 6 && Imported.PowerEquipment.IsEmpty())
	{
		UItemEquipmentComponent* Power = NewObject<UItemEquipmentComponent>(this);
		if (!Power->InitializePower((int64(Imported.DroidId.A) << 16) ^ Imported.DroidId.D, Imported.Energy, false)) { Error = Power->LastError; return false; }
		Imported.PowerEquipment = Power->PowerEquipment;
	}
	if (!FDroidGuestTransferRules::PrepareImport(Candidate->Squad, Candidate->GuestTransfers, Candidate->GuestReceipts, WorldItems,
		Imported, Profile.ItemCatalogHash, Profile.ProfileId, Profile.PendingTransfer, Slot, *ItemCatalog, Active, Transfers, Error)) { return false; }
	Candidate->Schema = FMath::Max(Candidate->Schema, 4); Candidate->Squad = MoveTemp(Active); Candidate->GuestTransfers = MoveTemp(Transfers);
	if (!WriteSave(Candidate)) { Error = LastError; return false; }
	GuestTransfers = Candidate->GuestTransfers;
	ApplyGuestSlot(Slot, Candidate->Squad[Slot]);
	return true;
}

bool AGeneratedCampaignGameMode::ReturnGuest(AGeneratedCampaignController* Host, const FGuid& TransferId, FDroidReturnReceipt& Receipt, FString& Error)
{
	Error.Empty();
	if (!HasAuthority() || !Host || Host != PlayerController() || !Host->IsLocalController() || !TransferId.IsValid())
	{ Error = TEXT("Only the host can return a guest transfer."); return false; }
	if (const FDroidReturnReceipt* Existing = GuestReceipts.FindByPredicate([&](const FDroidReturnReceipt& Entry) { return Entry.TransferId == TransferId; }))
	{
		if (!VerifyCheckpointGeneration(SaveSlot, SaveSequence, SaveChecksum, Error)) { return false; }
		Receipt = *Existing; return true;
	}
	const FDroidGuestTransfer* Reservation = GuestTransfers.FindByPredicate([&](const FDroidGuestTransfer& Entry) { return Entry.TransferId == TransferId; });
	if (!Reservation) { Error = TEXT("Unknown guest transfer."); return false; }
	const int32 Slot = Reservation->Slot;
	if (!GuestSlotReady(Host, Slot, Error)) { return false; }
	UGeneratedCampaignSave* Candidate = Snapshot(Builder->CurrentLevel, false);
	if (!Candidate) { Error = LastError; return false; }
	TArray<F_InventoryItem> WorldItems;
	for (const FGeneratedEntitySave& Entity : Candidate->Entities)
	{ if ((Entity.Type == 1 || Entity.Type == 4) && !Entity.Used) { WorldItems.Add(Entity.Item); } }
	for (const FGeneratedChestSave& Chest : Candidate->Chests) { WorldItems.Append(Chest.Items); }
	for (const FGeneratedShopEntry& Entry : Candidate->ShopStock) { WorldItems.Add(Entry.Item); }
	TArray<FGeneratedDroidSave> Active; TArray<FDroidGuestTransfer> Transfers; TArray<FDroidReturnReceipt> Receipts; FDroidReturnReceipt NextReceipt;
	if (!FDroidGuestTransferRules::PrepareReturn(Candidate->Squad, Candidate->GuestTransfers, Candidate->GuestReceipts, WorldItems,
		*ItemCatalog, TransferId, Active, Transfers, Receipts, NextReceipt, Error)) { return false; }
	if (Candidate->Schema >= 5)
	{
		NextReceipt.CampaignId = CampaignId;
		for (FDroidReturnReceipt& Entry : Receipts) { if (Entry.TransferId == TransferId) { Entry.CampaignId = CampaignId; } }
	}
	Candidate->Schema = FMath::Max(Candidate->Schema, 4); Candidate->Squad = MoveTemp(Active); Candidate->GuestTransfers = MoveTemp(Transfers); Candidate->GuestReceipts = MoveTemp(Receipts);
	if (!WriteSave(Candidate)) { Error = LastError; return false; }
	GuestTransfers = Candidate->GuestTransfers; GuestReceipts = Candidate->GuestReceipts;
	ApplyGuestSlot(Slot, Candidate->Squad[Slot]); Receipt = MoveTemp(NextReceipt);
	return true;
}

bool AGeneratedCampaignGameMode::CancelGuestTransfer(AGeneratedCampaignController* Host, UGeneratedDroidProfile& Profile, FDroidCancellationReceipt& Receipt, FString& Error)
{
	Error.Empty();
	if (!HasAuthority() || !Host || Host != PlayerController() || !Host->IsLocalController() || AwaitingNavigation || !Builder || !Builder->CurrentLevel)
	{ Error = TEXT("Only the ready host can cancel a guest transfer."); return false; }
	if (!Profile.Validate(Error) || Profile.Version != 3 || !Profile.DispatchPrepared || !CampaignId.IsValid() || Profile.BoundCampaignId != CampaignId)
	{ if (Error.IsEmpty()) { Error = TEXT("Cancellation requires a profile bound to this committed campaign."); } return false; }
	if (GuestTransfers.ContainsByPredicate([&](const FDroidGuestTransfer& T) { return T.TransferId == Profile.PendingTransfer; }) ||
		GuestReceipts.ContainsByPredicate([&](const FDroidReturnReceipt& R) { return R.TransferId == Profile.PendingTransfer; }))
	{ Error = TEXT("Transfer was imported or returned; cancellation cannot release it."); return false; }
	if (const FDroidCancellationReceipt* Existing = GuestCancellations.FindByPredicate([&](const FDroidCancellationReceipt& R) { return R.TransferId == Profile.PendingTransfer; }))
	{
		if (Existing->ProfileId != Profile.ProfileId || Existing->DroidId != Profile.Droid.DroidId || Existing->CampaignId != CampaignId)
		{ Error = TEXT("Cancellation identity conflicts with the journal."); return false; }
		if (!VerifyCheckpointGeneration(SaveSlot, SaveSequence, SaveChecksum, Error)) { return false; }
		Receipt = *Existing; return true;
	}
	if (GuestCancellations.Num() >= 256) { Error = TEXT("Guest cancellation journal is full."); return false; }
	UGeneratedCampaignSave* Candidate = Snapshot(Builder->CurrentLevel, false);
	if (!Candidate || Candidate->Schema < 5) { Error = LastError.IsEmpty() ? TEXT("Campaign identity is not committed.") : LastError; return false; }
	FDroidCancellationReceipt Next; Next.CampaignId = CampaignId; Next.ProfileId = Profile.ProfileId;
	Next.TransferId = Profile.PendingTransfer; Next.DroidId = Profile.Droid.DroidId;
	Candidate->GuestCancellations.Add(Next);
	if (!WriteSave(Candidate)) { Error = LastError; return false; }
	GuestCancellations = Candidate->GuestCancellations; Receipt = Next; return true;
}

bool AGeneratedCampaignGameMode::CancelGuestOffer(AGeneratedCampaignController* Host, AGeneratedCampaignController* Guest, FString& Error)
{
	Error.Empty();
	const AGeneratedCampaignPlayer* Current = Guest ? Cast<AGeneratedCampaignPlayer>(Guest->GetPawn()) : nullptr;
	const bool Possession = Current && Current->Health > 0 && Guest->ControlsDroid(Guest->GuestOfferControlledDroid) && Squad.Contains(Current);
	const bool Waiting = Guest && Guest->GuestOfferResumeOnly && !Guest->GetPawn() && !Guest->GuestOfferControlledDroid.IsValid();
	if (!HasAuthority() || !Host || Host != PlayerController() || !Host->IsLocalController() || !IsValid(Guest) || Guest == Host || Guest->GetWorld() != GetWorld() ||
		!Guest->GuestOfferProfile || Guest->AcceptedGuestTransfer.IsValid() || !Guest->IsWorldReadyFor(Guest->GuestOfferEpoch) || (!Possession && !Waiting))
	{ Error = TEXT("Guest cancellation offer is unauthorized or stale."); return false; }
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		const AGeneratedCampaignController* Other = Cast<AGeneratedCampaignController>(It->Get());
		if (Other && Other != Guest && Other->AcceptedGuestTransfer == Guest->GuestOfferProfile->PendingTransfer)
		{ Error = TEXT("Transfer is already controlled by another connection."); return false; }
	}
	FDroidCancellationReceipt Receipt;
	if (!CancelGuestTransfer(Host, *Guest->GuestOfferProfile, Receipt, Error)) { return false; }
	Guest->ClientGuestCancellation(Receipt);
	return true;
}

bool AGeneratedCampaignGameMode::ApproveGuestOffer(AGeneratedCampaignController* Host, AGeneratedCampaignController* Guest, int32 Slot, FString& Error)
{
	Error.Empty();
	const AGeneratedCampaignPlayer* GuestDroid = Guest ? Cast<AGeneratedCampaignPlayer>(Guest->GetPawn()) : nullptr;
	const bool ValidPossession = GuestDroid && Guest->ControlsDroid(Guest->GuestOfferControlledDroid) && GuestDroid->Health > 0 && Squad.Contains(GuestDroid);
	const bool WaitingReconnect = Guest && Guest->GuestOfferResumeOnly && !Guest->GetPawn() && !Guest->GuestOfferControlledDroid.IsValid();
	if (!HasAuthority() || !Host || Host != PlayerController() || !Host->IsLocalController() || !IsValid(Guest) || Guest == Host || Guest->GetWorld() != GetWorld() ||
		!Guest->GuestOfferProfile || Guest->AcceptedGuestTransfer.IsValid() || !Guest->IsWorldReadyFor(Guest->GuestOfferEpoch) || (!ValidPossession && !WaitingReconnect))
	{ Error = TEXT("Guest offer is unavailable, unauthorized or stale."); return false; }
	UGeneratedDroidProfile* Profile = Guest->GuestOfferProfile;
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		const AGeneratedCampaignController* Other = Cast<AGeneratedCampaignController>(It->Get());
		if (Other && Other != Guest && Other->AcceptedGuestTransfer == Profile->PendingTransfer)
		{ Error = TEXT("Guest transfer is already bound to another connection."); return false; }
	}
	const FDroidGuestTransfer* Reservation = GuestTransfers.FindByPredicate([&](const FDroidGuestTransfer& Entry)
	{ return Entry.TransferId == Profile->PendingTransfer && Entry.ProfileId == Profile->ProfileId && Entry.GuestDroidId == Profile->Droid.DroidId; });
	const FDroidReturnReceipt* Receipt = GuestReceipts.FindByPredicate([&](const FDroidReturnReceipt& Entry)
	{ return Entry.TransferId == Profile->PendingTransfer && Entry.ProfileId == Profile->ProfileId && Entry.Returned.DroidId == Profile->Droid.DroidId; });
	if (Guest->GuestOfferResumeOnly)
	{
		if (!Reservation && !Receipt) { Error = TEXT("Recovery journal entry no longer exists."); return false; }
		if (Reservation && Reservation->Slot != Slot) { Error = TEXT("Recovery must use the existing reserved slot."); return false; }
	}
	else if (!ImportGuest(Host, *Profile, Slot, Error)) { return false; }
	Guest->AcceptedGuestProfile = Profile->ProfileId; Guest->AcceptedGuestTransfer = Profile->PendingTransfer;
	Guest->GuestOfferProfile = nullptr; Guest->GuestOfferControlledDroid.Invalidate(); Guest->GuestOfferEpoch = 0; Guest->GuestOfferResumeOnly = false;
	if (!Receipt && !SwitchDroid(Guest, Slot))
	{ Guest->ClientCampaignStatus(TEXT("Guest approved but reserved droid unavailable; reconnect and ask the host to approve again.")); }
	else { Guest->ClientCampaignStatus(Receipt ? TEXT("Guest recovery approved; host can resend the return receipt.") : TEXT("Guest approved and reserved droid claimed.")); }
	return true;
}

bool AGeneratedCampaignGameMode::DeliverGuestReturn(AGeneratedCampaignController* Host, AGeneratedCampaignController* Guest, FString& Error)
{
	Error.Empty();
	if (!HasAuthority() || !Host || Host != PlayerController() || !Host->IsLocalController() || !IsValid(Guest) || Guest == Host || Guest->GetWorld() != GetWorld() ||
		!Guest->AcceptedGuestProfile.IsValid() || !Guest->AcceptedGuestTransfer.IsValid() || !Guest->IsWorldReady() || AwaitingNavigation)
	{ Error = TEXT("No authorized ready connection for this guest return."); return false; }
	const FDroidGuestTransfer* Reservation = GuestTransfers.FindByPredicate([&](const FDroidGuestTransfer& Entry) { return Entry.TransferId == Guest->AcceptedGuestTransfer; });
	const FDroidReturnReceipt* PriorReceipt = GuestReceipts.FindByPredicate([&](const FDroidReturnReceipt& Entry) { return Entry.TransferId == Guest->AcceptedGuestTransfer; });
	if ((Reservation && Reservation->ProfileId != Guest->AcceptedGuestProfile) || (PriorReceipt && PriorReceipt->ProfileId != Guest->AcceptedGuestProfile) || (!Reservation && !PriorReceipt))
	{ Error = TEXT("Return receipt does not match approved guest."); return false; }
	FDroidReturnReceipt Receipt;
	if (!ReturnGuest(Host, Guest->AcceptedGuestTransfer, Receipt, Error)) { return false; }
	Guest->ClientGuestReceipt(Receipt);
	return true;
}

bool AGeneratedCampaignGameMode::RestoreEntities(AGeneratedLevel* Level, const UGeneratedCampaignSave& Save)
{
	int32 Expected = Level->Layout.Placements.Num() + Level->Mechanisms.Num();
	for (const FGeneratedEntitySave& Entity : Save.Entities)
	{
		if (Entity.Type != 4) { continue; }
		if (Entity.Id < 9000) { LastError = TEXT("Invalid dropped-item identity."); return false; }
		++Expected;
		FActorSpawnParameters Parameters; Parameters.Owner = Level; Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		AGeneratedLevelLoot* Loot = LootClass ? GetWorld()->SpawnActor<AGeneratedLevelLoot>(LootClass, Entity.Transform, Parameters) : nullptr;
		if (!Loot) { LastError = TEXT("Cannot restore dropped item."); return false; }
		Loot->StableId = Entity.Id; Loot->InventoryItem = Entity.Item;
		Level->GameplayActors.Add(Loot);
	}
	if (Save.Entities.Num() != Expected) { LastError = TEXT("Saved entity inventory does not match generated level."); return false; }
	if (Save.Schema >= 7 && GetNetMode() == NM_Standalone)
	{
		AGeneratedShopTerminal* Shop = nullptr;
		for (AActor* Actor : Level->GameplayActors) { if (AGeneratedShopTerminal* Candidate = Cast<AGeneratedShopTerminal>(Actor)) { if (Shop) { LastError = TEXT("Duplicate shop terminal."); return false; } Shop = Candidate; } }
		if (!Shop) { LastError = TEXT("Saved shop terminal missing."); return false; }
		Shop->Stock = Save.ShopStock;
	}
	if (Save.Schema >= 8)
	{
		int32 Count = 0;
		for (AActor* Actor : Level->GameplayActors)
		{
			AGeneratedChest* Chest = Cast<AGeneratedChest>(Actor);
			if (!Chest) { continue; }
			++Count;
			const FGeneratedChestSave* State = Save.Chests.FindByPredicate([Chest](const FGeneratedChestSave& Entry) { return Entry.Id == Chest->StableId; });
			if (!State || !Chest->ContainerInventoryComponent || !Chest->ContainerInventoryComponent->LoadInventoryItems(State->Items, 16))
			{ LastError = TEXT("Saved chest does not match the generated base."); return false; }
		}
		if (Count != Save.Chests.Num()) { LastError = TEXT("Saved chest count does not match the generated base."); return false; }
	}
	int32 Flags = 0;
	for (AActor* Actor : Level->GameplayActors)
	{
		int32 Type, Id;
		if (AGeneratedLevelControl* Control = Cast<AGeneratedLevelControl>(Actor))
		{
			if (Control->Mechanism) { continue; }
			Type = 0; Id = Control->Placement.Id;
		}
		else if (AGeneratedLevelLoot* Loot = Cast<AGeneratedLevelLoot>(Actor)) { Type = Loot->StableId >= 9000 ? 4 : 1; Id = Loot->StableId; }
		else if (AGeneratedLevelEnemy* Enemy = Cast<AGeneratedLevelEnemy>(Actor)) { Type = 2; Id = Enemy->StableId; }
		else { continue; }
		const FGeneratedEntitySave* Entity = Save.Entities.FindByPredicate([Type, Id](const FGeneratedEntitySave& E) { return E.Type == Type && E.Id == Id; });
		if (!Entity) { LastError = TEXT("Missing saved entity ID."); return false; }
		if (AGeneratedLevelControl* Control = Cast<AGeneratedLevelControl>(Actor))
		{
			if (Entity->Used && (Save.Flags & Control->Placement.RequiredFlags) != Control->Placement.RequiredFlags)
			{
				LastError = TEXT("Saved puzzle control violates its prerequisites."); return false;
			}
			Control->bWasUsed = Entity->Used;
			if (Entity->Used) { Flags |= Control->Placement.GrantsFlags; }
			if (Entity->Used && Control->Placement.Kind == ELevelFeature::Keycard)
			{
				Control->Consumed = true; Control->OnRep_Consumed();
			}
		}
		else if (AGeneratedLevelLoot* Loot = Cast<AGeneratedLevelLoot>(Actor))
		{
			if (Save.Schema == 1)
			{
				const FLevelPlacement* P = Level->Layout.Placements.FindByPredicate([Id](const FLevelPlacement& Placement) { return Placement.Id == Id; });
				if (!P) { LastError = TEXT("Missing legacy pickup placement."); return false; }
				Loot->Configure(P->Variant);
			}
			else { Loot->InventoryItem = Entity->Item; Loot->ID = Entity->Item.ID; Loot->ActorName = Entity->Item.Name; Loot->WorldMesh = Entity->Item.WorldMesh; Loot->RefreshPresentation(); }
			Loot->bWasUsed = Entity->Used; Loot->Consumed = Entity->Used; Loot->OnRep_Consumed();
		}
		else if (AGeneratedLevelEnemy* Enemy = Cast<AGeneratedLevelEnemy>(Actor))
		{
			Enemy->SetActorTransform(Entity->Transform, false, nullptr, ETeleportType::TeleportPhysics);
			if (Save.Schema >= 7) { Enemy->DeathItem = Entity->Item; }
			Enemy->RestoreHealth(Entity->Health);
		}
	}
	if ((Flags & 112) == 112) { Flags |= 4; }
	if (Flags != Save.Flags) { LastError = TEXT("Saved puzzle flags do not match control states."); return false; }
	for (ALevelMechanism* Mechanism : Level->Mechanisms)
	{
		const FGeneratedEntitySave* Entity = Save.Entities.FindByPredicate([Mechanism](const FGeneratedEntitySave& E) { return E.Type == 3 && E.Id == Mechanism->StableId; });
		if (!Entity) { LastError = TEXT("Missing saved mechanism ID."); return false; }
		if ((Entity->Used || Entity->Travel > 0) && (Save.Flags & Mechanism->RequiredFlags) != Mechanism->RequiredFlags)
		{
			LastError = TEXT("Saved mechanism violates its lock or power prerequisites."); return false;
		}
		Mechanism->Restore(Entity->Travel, Entity->Target, Entity->Used);
	}
	Level->ProgressFlags = Save.Flags;
	const FVector P = Level->GetActorTransform().InverseTransformPosition(Save.PlayerTransform.GetLocation());
	const bool Safe = Level->Layout.Rooms.ContainsByPredicate([&](const FLevelRoom& R)
	{
		return FMath::Abs(P.X - R.Center.X) < R.HalfSize.X - 100 && FMath::Abs(P.Y - R.Center.Y) < R.HalfSize.Y - 100 &&
			FMath::Abs(P.Z - R.Center.Z - 90) < 10 && (Save.Flags & R.RequiredFlags) == R.RequiredFlags;
	});
	if (!Safe) { LastError = TEXT("Saved player position is not a safe, reachable room checkpoint."); return false; }
	if (Save.Schema >= 3)
	{
		for (const FGeneratedDroidSave& Droid : Save.Squad)
		{
			const FVector Position = Level->GetActorTransform().InverseTransformPosition(Droid.Transform.GetLocation());
			if (!Level->Layout.Rooms.ContainsByPredicate([&](const FLevelRoom& Room)
			{
				return FMath::Abs(Position.X - Room.Center.X) < Room.HalfSize.X - 100 && FMath::Abs(Position.Y - Room.Center.Y) < Room.HalfSize.Y - 100 &&
					FMath::Abs(Position.Z - Room.Center.Z - 90) < 10 && (Save.Flags & Room.RequiredFlags) == Room.RequiredFlags;
			})) { LastError = TEXT("A saved droid is not in a safe reachable room."); return false; }
		}
	}
	return true;
}

bool AGeneratedCampaignGameMode::LoadCampaign()
{
	if (!Builder || AwaitingNavigation) { Report(TEXT("Campaign is not ready to restore.")); return false; }
	if (SaveSequence > 0 && !VerifyCheckpointGeneration(SaveSlot, SaveSequence, SaveChecksum, LastError)) { Report(LastError); return false; }
	UGeneratedCampaignSave* Latest = nullptr;
	if (!ReadCheckpointPair(SaveSlot, Latest, LastError)) { Report(LastError); return false; }
	if (!Latest) { Report(TEXT("No campaign checkpoint exists.")); return false; }
	return RestoreCampaign(Latest, false);
}

bool AGeneratedCampaignGameMode::PrepareRestoreCandidate(UGeneratedCampaignSave* Save, AGeneratedLevel*& OutCandidate, TArray<FLevelLayout>& OutMission)
{
	if (!IsValid(Save) || !Builder || !Catalog) { LastError = TEXT("Checkpoint restoration requires a save, builder and catalog."); return false; }
	if (!Save->Validate(LastError)) { return false; }
	if (Save->Schema >= 7 && GetNetMode() != NM_Standalone)
	{ LastError = TEXT("Economy checkpoints are standalone only; multiplayer remains disabled."); return false; }
	if (Save->Schema < 3 && !Squad.IsEmpty())
	{ LastError = TEXT("A legacy single-droid checkpoint cannot replace an active squad. Restart to migrate it safely."); return false; }
	FLevelLayout Layout;
	LastError.Empty();
	if (!FLevelArchitect::Generate(Save->Recipe, *Catalog, Layout, LastError) || Layout.Hash != Save->LayoutHash)
	{
		if (LastError.IsEmpty()) { LastError = TEXT("Saved layout hash is incompatible with installed content."); }
		return false;
	}
	TArray<FLevelLayout> Mission;
	if (!FLevelArchitect::ApproveMission(Save->Recipe.Mission, Save->Recipe.Settings, *Catalog, Mission, LastError, Save->Recipe.GeneratorVersion) ||
		!Mission.IsValidIndex(Save->Recipe.Base - 1) || Mission[Save->Recipe.Base - 1].Hash != Layout.Hash)
	{
		if (LastError.IsEmpty()) { LastError = TEXT("Saved recipe is not the approved recipe for this number."); }
		return false;
	}
	AGeneratedLevel* Candidate = Builder->BuildCandidate(Layout);
	if (!Candidate) { LastError = Builder->LastError; return false; }
	if (!Populate(Candidate) || !RestoreEntities(Candidate, *Save))
	{ Candidate->Destroy(); return false; }
	OutCandidate = Candidate; OutMission = MoveTemp(Mission); return true;
}

bool AGeneratedCampaignGameMode::CheckPendingEvacuationCandidate(bool Destination, FString& Error)
{
	if (GetNetMode() != NM_Standalone || !HasAuthority() || !Builder || !Catalog || !ItemCatalog)
	{ Error = TEXT("Pending evacuation staging requires a standalone campaign builder and catalogs."); return false; }
	FEvacuationRecoveryInspection Inspection;
	if (!InspectPendingEvacuation(SaveSlot, Inspection, Error)) { return false; }
	if (Destination ? !Inspection.DestinationMatches : !Inspection.PreviousMatches)
	{ Error = TEXT("The selected evacuation checkpoint does not match the intent."); return false; }
#if WITH_DEV_AUTOMATION_TESTS
	if (EvacuationAfterInspectionForTest) { EvacuationAfterInspectionForTest(); }
#endif
	const FString MarkerSlot = SaveSlot + TEXT(".EvacuationPending");
	UGeneratedEvacuationIntent* Intent = Cast<UGeneratedEvacuationIntent>(UGameplayStatics::LoadGameFromSlot(MarkerSlot, 0));
	if (!Intent || !Intent->Validate(Error) || Intent->Checksum != Inspection.IntentChecksum)
	{ Error = TEXT("The evacuation intent changed after inspection."); return false; }
	const int32 Sequence = Destination ? Intent->DestinationSequence : Intent->PreviousSequence;
	const FString ExpectedChecksum = Destination ? Intent->DestinationChecksum : Intent->PreviousChecksum;
	const FString MarkerChecksum = Intent->Checksum;
	const FString CheckpointSlot = SaveSlot + (Sequence % 2 ? TEXT(".A") : TEXT(".B"));
	UGeneratedCampaignSave* Save = Cast<UGeneratedCampaignSave>(UGameplayStatics::LoadGameFromSlot(CheckpointSlot, 0));
	if (!Save || !Save->Validate(Error) || Save->Sequence != Sequence || Save->Checksum != ExpectedChecksum || Save->CampaignId != Intent->CampaignId)
	{ Error = TEXT("The selected evacuation checkpoint changed during inspection."); return false; }
	AGeneratedLevel* Candidate = nullptr; TArray<FLevelLayout> Mission;
	if (!PrepareRestoreCandidate(Save, Candidate, Mission)) { Error = LastError; return false; }
	const bool Migrated = Save->Migrate(Error);
	Candidate->Destroy();
	if (!Migrated) { return false; }
#if WITH_DEV_AUTOMATION_TESTS
	if (EvacuationAfterStagingForTest) { EvacuationAfterStagingForTest(); }
#endif
	UGeneratedEvacuationIntent* Current = Cast<UGeneratedEvacuationIntent>(UGameplayStatics::LoadGameFromSlot(MarkerSlot, 0));
	UGeneratedCampaignSave* CurrentSave = Cast<UGeneratedCampaignSave>(UGameplayStatics::LoadGameFromSlot(CheckpointSlot, 0));
	if (!Current || !Current->Validate(Error) || Current->Checksum != MarkerChecksum || !CurrentSave || !CurrentSave->Validate(Error) ||
		CurrentSave->CampaignId != Intent->CampaignId || CurrentSave->Sequence != Sequence || CurrentSave->Checksum != ExpectedChecksum)
	{ Error = TEXT("The evacuation intent or checkpoint changed during staging."); return false; }
	Error.Empty(); return true;
}

bool AGeneratedCampaignGameMode::RestoreCampaign(UGeneratedCampaignSave* Latest, bool Manual)
{
	AGeneratedLevel* Candidate = nullptr; TArray<FLevelLayout> Mission;
	if (!PrepareRestoreCandidate(Latest, Candidate, Mission)) { Report(LastError); return false; }
	const FString LoadedChecksum = Latest->Checksum;
	if (!Latest->Migrate(LastError)) { Candidate->Destroy(); Report(LastError); return false; }
	if (CampaignId.IsValid() && (Latest->Schema < 5 || CampaignId != Latest->CampaignId))
	{ Candidate->Destroy(); Report(TEXT("Checkpoint campaign identity changed; refusing rollback.")); return false; }
	if (Manual && (!CanPublishCandidate(Candidate->Layout) || !WriteSave(Latest)))
	{ Candidate->Destroy(); Report(LastError); return false; }
	const FGuid PreviousCampaign = CampaignId;
	CampaignId = Latest->Schema >= 5 ? Latest->CampaignId : FGuid();
	if (!PublishCandidate(Candidate)) { CampaignId = PreviousCampaign; Candidate->Destroy(); Report(LastError); return false; }
	Builder->Commit(Candidate);
	Approved = MoveTemp(Mission); Settings = Latest->Recipe.Settings; Builder->Settings = Settings;
	Gold = Latest->Gold;
	if (!Manual) { SaveSequence = Latest->Sequence; SaveChecksum = LoadedChecksum; }
	EscapeCountdown = FBaseEscapeCountdown(); PlantedDemolitionCharge = F_InventoryItem(); PlantedDemolitionActor.Reset();
	SquadAtDetonation.Empty(); EntrancePresenceAtDetonation.Empty(); ControlledDroidAtDetonation.Invalidate(); ControlledHealthAtDetonation = 0; DetonationAssessment = FBaseDetonationAssessment(); HasDetonationPresence = false;
	PendingRestore = Latest; AwaitingNavigation = true;
	if (AGeneratedCampaignController* PC = PlayerController())
	{
		if (AGeneratedCampaignPlayer* Pawn = Cast<AGeneratedCampaignPlayer>(PC->GetPawn())) { Pawn->ResetMovement(); Pawn->DisableInput(PC); }
	}
	return true;
}

bool AGeneratedCampaignGameMode::AdvanceBase()
{
	if (!EscapeCountdown.CanSave())
	{
		Report(TEXT("Cannot advance while the explosive countdown is active or after detonation; restore a checkpoint.")); return false;
	}
	if (!Builder || !Builder->CurrentLevel || AwaitingNavigation || !(Builder->CurrentLevel->ProgressFlags & 8))
	{
		Report(TEXT("Complete the objective before leaving this base.")); return false;
	}
	if (Squad.Num() == 4)
	{
		const AGeneratedCampaignController* PC = PlayerController();
		const AGeneratedCampaignPlayer* Leader = PC ? Cast<AGeneratedCampaignPlayer>(PC->GetPawn()) : nullptr;
		if (!Leader || Leader->Health <= 0) { Report(TEXT("A living controlled droid must lead the squad to the exit.")); return false; }
		for (const AGeneratedCampaignPlayer* Droid : Squad)
		{
			if (!IsValid(Droid)) { Report(TEXT("A squad droid is missing.")); return false; }
			if (Droid->Health > 0 && FVector::DistSquared(Droid->GetActorLocation(), Leader->GetActorLocation()) > FMath::Square(600.0))
			{ Report(TEXT("Rally all living squad members at the exit first.")); return false; }
		}
		FString LiftError;
		if (!CheckSquadLiftClear(LiftError)) { Report(LiftError); return false; }
	}
	const FLevelRecipe& Current = Builder->CurrentLevel->Layout.Recipe;
	int32 Base = Current.Base + 1;
	TArray<FLevelLayout> NextMission = Approved;
	if (Base > 11)
	{
		Base = 1;
		if (Current.Mission == MAX_int32 || !FLevelArchitect::ApproveMission(Current.Mission + 1, Settings, *Catalog, NextMission, LastError, Current.GeneratorVersion))
		{
			if (Current.Mission == MAX_int32) { LastError = TEXT("Mission numbering overflow."); }
			Report(LastError); return false;
		}
	}
	AGeneratedLevel* Candidate = Builder->BuildCandidate(NextMission[Base - 1]);
	if (!Candidate) { Report(Builder->LastError); return false; }
	if (!Populate(Candidate)) { Candidate->Destroy(); Report(LastError); return false; }
	if (!CanPublishCandidate(Candidate->Layout)) { Candidate->Destroy(); Report(LastError); return false; }
	UGeneratedCampaignSave* Checkpoint = Snapshot(Candidate, true);
	if (!Checkpoint || !WriteSave(Checkpoint))
	{
		Candidate->Destroy(); Report(LastError); return false;
	}
	if (!PublishCandidate(Candidate)) { Candidate->Destroy(); Report(LastError); return false; }
	Builder->Commit(Candidate);
	Approved = MoveTemp(NextMission); PendingRestore = Checkpoint; AwaitingNavigation = true;
	if (AGeneratedCampaignController* PC = PlayerController())
	{
		if (AGeneratedCampaignPlayer* Pawn = Cast<AGeneratedCampaignPlayer>(PC->GetPawn())) { Pawn->ResetMovement(); Pawn->DisableInput(PC); }
	}
	return true;
}
