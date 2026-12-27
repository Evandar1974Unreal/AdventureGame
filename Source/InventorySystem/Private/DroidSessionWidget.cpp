#include "DroidSessionWidget.h"
#include "DroidSessionRecovery.h"
#include "GeneratedCampaign.h"
#include "DroidGuestProfile.h"
#include "DroidInstructions.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/ComboBoxString.h"
#include "Components/EditableTextBox.h"
#include "Components/HorizontalBox.h"
#include "Components/ScrollBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "GameFramework/PlayerState.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformTime.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/Paths.h"

UDroidSessionWidget::UDroidSessionWidget(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	SetIsFocusable(true);
}

AGeneratedCampaignController* UDroidSessionWidget::Controller() const
{
	return Cast<AGeneratedCampaignController>(GetOwningPlayer());
}

TSharedRef<SWidget> UDroidSessionWidget::RebuildWidget()
{
	if (State) { return Super::RebuildWidget(); }
	UBorder* Background = WidgetTree->ConstructWidget<UBorder>();
	Background->SetBrushColor(FLinearColor(.02f, .03f, .05f, .98f)); Background->SetPadding(FMargin(20));
	WidgetTree->RootWidget = Background;
	UScrollBox* Scroll = WidgetTree->ConstructWidget<UScrollBox>(); Background->SetContent(Scroll);
	UVerticalBox* Panel = WidgetTree->ConstructWidget<UVerticalBox>(); Scroll->AddChild(Panel);
	auto Label = [&](const TCHAR* Text)
	{
		UTextBlock* Block = WidgetTree->ConstructWidget<UTextBlock>(); Block->SetText(FText::FromString(Text));
		Block->SetAutoWrapText(true); FSlateFontInfo Font = Block->GetFont(); Font.Size = 16; Block->SetFont(Font); Panel->AddChild(Block); return Block;
	};
	auto Edit = [&](const TCHAR* Hint)
	{
		UEditableTextBox* Box = WidgetTree->ConstructWidget<UEditableTextBox>(); Box->SetHintText(FText::FromString(Hint)); Panel->AddChild(Box); return Box;
	};
	auto Button = [&](const TCHAR* Text, UHorizontalBox* Row)
	{
		UButton* Control = WidgetTree->ConstructWidget<UButton>(); UTextBlock* Caption = WidgetTree->ConstructWidget<UTextBlock>();
		Caption->SetText(FText::FromString(Text)); Control->AddChild(Caption); Row->AddChild(Control);
#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
		SmokeButtons.Add(Control);
#endif
		return Control;
	};
	Label(TEXT("PRIVATE TRUSTED-HOST SESSION — F10 or Escape closes"));
	Label(TEXT("Prototype only: host and guests must trust each other. Profile IDs are not account authentication. Never use valuable profiles. Session actions require a second click after reviewing identities. The world does not pause."));
	State = Label(TEXT("")); Result = Label(TEXT(""));
	Label(TEXT("Host campaign slot (development builds: must start SquadNetTest_)")); CampaignSlot = Edit(TEXT("SquadNetTest_MyCampaign"));
	Label(TEXT("Join address (IPv4 or hostname, optional :port)")); Address = Edit(TEXT("127.0.0.1:7777"));
	UHorizontalBox* Network = WidgetTree->ConstructWidget<UHorizontalBox>(); Panel->AddChild(Network);
	Button(TEXT("Host isolated session"), Network)->OnClicked.AddDynamic(this, &UDroidSessionWidget::Host);
	Button(TEXT("Join trusted host"), Network)->OnClicked.AddDynamic(this, &UDroidSessionWidget::Join);
	Label(TEXT("Local guest profile (choose a local ID or enter one; inspect before offering)"));
	ProfileList = WidgetTree->ConstructWidget<UComboBoxString>(); Panel->AddChild(ProfileList);
	Profile = Edit(TEXT("Profile GUID")); ProfileList->OnSelectionChanged.AddDynamic(this, &UDroidSessionWidget::ProfileSelected);
	RefreshProfiles();
	UHorizontalBox* Local = WidgetTree->ConstructWidget<UHorizontalBox>(); Panel->AddChild(Local);
	Button(TEXT("Create starter profile"), Local)->OnClicked.AddDynamic(this, &UDroidSessionWidget::CreateProfile);
	Button(TEXT("Inspect profile"), Local)->OnClicked.AddDynamic(this, &UDroidSessionWidget::InspectProfile);
	Button(TEXT("Offer / recover"), Local)->OnClicked.AddDynamic(this, &UDroidSessionWidget::Offer);
	Button(TEXT("Cancel unsent only"), Local)->OnClicked.AddDynamic(this, &UDroidSessionWidget::CancelUnsent);
	Label(TEXT("Host: player ID and replacement slot; inspect before approving, cancelling, or returning. A controlled guest must switch away before return."));
	PlayerId = Edit(TEXT("Connected player ID")); SlotBox = WidgetTree->ConstructWidget<UComboBoxString>(); Panel->AddChild(SlotBox);
	for (const TCHAR* Value : {TEXT("1"), TEXT("2"), TEXT("3"), TEXT("4")}) { SlotBox->AddOption(Value); } SlotBox->SetSelectedIndex(0);
	UHorizontalBox* HostActions = WidgetTree->ConstructWidget<UHorizontalBox>(); Panel->AddChild(HostActions);
	Button(TEXT("Inspect guest"), HostActions)->OnClicked.AddDynamic(this, &UDroidSessionWidget::InspectGuest);
	Button(TEXT("Approve import"), HostActions)->OnClicked.AddDynamic(this, &UDroidSessionWidget::Approve);
	Button(TEXT("Reject / cancel offer"), HostActions)->OnClicked.AddDynamic(this, &UDroidSessionWidget::Reject);
	Button(TEXT("Return guest"), HostActions)->OnClicked.AddDynamic(this, &UDroidSessionWidget::Return);
	UHorizontalBox* Bottom = WidgetTree->ConstructWidget<UHorizontalBox>(); Panel->AddChild(Bottom);
	Button(TEXT("Close"), Bottom)->OnClicked.AddDynamic(this, &UDroidSessionWidget::Close);
	Label(TEXT("Standalone source campaign: choose an unpossessed living squad slot above. Export replaces it with an empty droid; keep the profile ID for recovery."));
	UHorizontalBox* ExportRow = WidgetTree->ConstructWidget<UHorizontalBox>(); Panel->AddChild(ExportRow);
	Button(TEXT("Export squad member"), ExportRow)->OnClicked.AddDynamic(this, &UDroidSessionWidget::ExportSquad);
	Button(TEXT("Recover local export"), ExportRow)->OnClicked.AddDynamic(this, &UDroidSessionWidget::RecoverExport);
	Label(TEXT("Session exit: normal guest leave requires a returned/cancelled profile. Leaving with a lock preserves it for host recovery. To end hosting, resolve transfers and ask every guest to leave first; the host then checkpoints."));
	UHorizontalBox* ExitRow = WidgetTree->ConstructWidget<UHorizontalBox>(); Panel->AddChild(ExitRow);
	Button(TEXT("Leave session"), ExitRow)->OnClicked.AddDynamic(this, &UDroidSessionWidget::LeaveSession);
	Button(TEXT("Leave with profile locked"), ExitRow)->OnClicked.AddDynamic(this, &UDroidSessionWidget::LeaveRetainingLock);
	Button(TEXT("End hosted session"), ExitRow)->OnClicked.AddDynamic(this, &UDroidSessionWidget::EndSession);
	RefreshState(); return Super::RebuildWidget();
}

void UDroidSessionWidget::NativeTick(const FGeometry& Geometry, float DeltaTime)
{
	Super::NativeTick(Geometry, DeltaTime);
	RefreshWait -= DeltaTime;
	if (RefreshWait <= 0) { RefreshWait = 1; RefreshState(); }
}

FReply UDroidSessionWidget::NativeOnPreviewKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
	if (Event.GetKey() == EKeys::Escape || Event.GetKey() == EKeys::F10) { Close(); return FReply::Handled(); }
	return Super::NativeOnPreviewKeyDown(Geometry, Event);
}

#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
void UDroidSessionWidget::SmokeSet(const FString& ProfileId, const FString& GuestId, int32 GuestSlot)
{
	if (Profile) { Profile->SetText(FText::FromString(ProfileId)); }
	if (PlayerId) { PlayerId->SetText(FText::FromString(GuestId)); }
	if (SlotBox && GuestSlot >= 1 && GuestSlot <= 4) { SlotBox->SetSelectedIndex(GuestSlot - 1); }
}
void UDroidSessionWidget::SmokeSetNetwork(const FString& HostSlot, const FString& JoinAddress)
{
	if (CampaignSlot) { CampaignSlot->SetText(FText::FromString(HostSlot)); }
	if (Address) { Address->SetText(FText::FromString(JoinAddress)); }
}
void UDroidSessionWidget::SmokeClick(int32 ButtonIndex)
{
	if (SmokeButtons.IsValidIndex(ButtonIndex) && SmokeButtons[ButtonIndex]) { SmokeButtons[ButtonIndex]->OnClicked.Broadcast(); }
}
FString UDroidSessionWidget::SmokeProfile() const { return Profile ? Profile->GetText().ToString() : FString(); }
#endif

void UDroidSessionWidget::Close() { if (AGeneratedCampaignController* PC = Controller()) { PC->CloseSessionPanel(); } }
void UDroidSessionWidget::ShowStatus(const FString& Text)
{
	PendingAction.Empty(); PendingFingerprint.Empty();
	if (Result) { Result->SetText(FText::FromString(Text)); }
}
void UDroidSessionWidget::RefreshProfiles()
{
	if (!ProfileList) { return; }
	ProfileList->ClearOptions();
	TArray<FString> Files; IFileManager::Get().FindFiles(Files, *FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("SaveGames"), TEXT("DroidGuest_*_*.sav")), true, false);
	TSet<FString> Ids;
	for (const FString& File : Files)
	{
		if (File.Len() != 49 || !File.StartsWith(TEXT("DroidGuest_")) || !(File.EndsWith(TEXT("_0.sav")) || File.EndsWith(TEXT("_1.sav")))) { continue; }
		FGuid Id;
		if (FGuid::ParseExact(File.Mid(11, 32), EGuidFormats::Digits, Id) && Id.IsValid()) { Ids.Add(Id.ToString()); }
	}
	TArray<FString> Sorted = Ids.Array(); Sorted.Sort();
	for (const FString& Id : Sorted) { ProfileList->AddOption(Id); }
}
void UDroidSessionWidget::ProfileSelected(FString Value, ESelectInfo::Type SelectionType)
{
	if (Profile && !Value.IsEmpty()) { Profile->SetText(FText::FromString(Value)); }
}
void UDroidSessionWidget::RefreshState()
{
	if (!State) { return; }
	const AGeneratedCampaignController* PC = Controller();
	const AGeneratedCampaignWorldState* WorldState = GetWorld() ? GetWorld()->GetGameState<AGeneratedCampaignWorldState>() : nullptr;
	FString Summary = FString::Printf(TEXT("Mode: %s | world epoch: %d | campaign: %s\nStatus: %s"),
		!PC ? TEXT("unavailable") : PC->GetNetMode() == NM_Standalone ? TEXT("standalone") : PC->HasAuthority() ? TEXT("host") : TEXT("guest"),
		PC ? PC->LocalWorldEpoch() : 0, WorldState && WorldState->WorldDescriptor.CampaignId.IsValid() ? *WorldState->WorldDescriptor.CampaignId.ToString() : TEXT("not committed"), PC ? *PC->Status : TEXT(""));
	if (PC && PC->HasAuthority() && PC->GetNetMode() == NM_ListenServer)
	{
		for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
		{
			const AGeneratedCampaignController* Guest = Cast<AGeneratedCampaignController>(It->Get());
			if (!Guest || Guest == PC || !Guest->PlayerState) { continue; }
			Summary += FString::Printf(TEXT("\nPlayer %d: %s"), Guest->PlayerState->GetPlayerId(), Guest->GuestOfferProfile ? TEXT("offer awaiting decision") : Guest->AcceptedGuestTransfer.IsValid() ? TEXT("guest approved") : TEXT("connected"));
		}
	}
	State->SetText(FText::FromString(Summary));
}

bool UDroidSessionWidget::Confirm(const FString& Action, const FString& Fingerprint, const FString& Description)
{
	if (PendingAction == Action && PendingFingerprint == Fingerprint) { PendingAction.Empty(); PendingFingerprint.Empty(); return true; }
	PendingAction = Action; PendingFingerprint = Fingerprint;
	if (Result) { Result->SetText(FText::FromString(Description + TEXT("\nReview carefully, then click the same action again to confirm."))); }
	return false;
}

void UDroidSessionWidget::Host()
{
	AGeneratedCampaignController* PC = Controller();
#if UE_BUILD_SHIPPING || UE_BUILD_TEST
	ShowStatus(TEXT("Multiplayer remains disabled in this build.")); return;
#else
	if (!PC || PC->GetNetMode() != NM_Standalone) { ShowStatus(TEXT("Start hosting only from standalone; leave active guest transfers through their host first.")); return; }
	const FString Name = CampaignSlot->GetText().ToString().TrimStartAndEnd();
	bool Valid = Name.StartsWith(TEXT("SquadNetTest_")) && Name.Len() > 13 && Name.Len() <= 80;
	for (TCHAR C : Name) { Valid &= FChar::IsAlnum(C) || C == TEXT('_'); }
	if (!Valid) { ShowStatus(TEXT("Development hosting requires a valid explicit SquadNetTest_ slot.")); return; }
	if (!Confirm(TEXT("host"), Name, TEXT("Leave this world and host isolated campaign slot: ") + Name)) { return; }
	AGeneratedCampaignGameMode* Mode = GetWorld()->GetAuthGameMode<AGeneratedCampaignGameMode>();
	if (!Mode || !Mode->SaveCampaign()) { ShowStatus(Mode ? Mode->LastError : TEXT("Campaign is unavailable.")); return; }
	UGameInstance* Instance = GetWorld()->GetGameInstance();
	UDroidSessionRecovery* Recovery = Instance ? Instance->GetSubsystem<UDroidSessionRecovery>() : nullptr;
	if (!Recovery) { ShowStatus(TEXT("Source campaign recovery is unavailable; hosting was not started.")); return; }
	Recovery->BeginHost(Mode->SaveSlot);
	PC->CloseSessionPanel();
	UGameplayStatics::OpenLevel(PC, FName(TEXT("/Game/Generated/CampaignEntry")), true, TEXT("listen?SquadListenTest?CampaignSlot=") + Name);
#endif
}

void UDroidSessionWidget::Join()
{
#if UE_BUILD_SHIPPING || UE_BUILD_TEST
	ShowStatus(TEXT("Multiplayer remains disabled in this build.")); return;
#else
	AGeneratedCampaignController* PC = Controller();
	if (!PC || PC->GetNetMode() != NM_Standalone) { ShowStatus(TEXT("Join only from standalone; return or safely recover active guest profiles first.")); return; }
	const FString HostAddress = Address->GetText().ToString().TrimStartAndEnd();
	bool Valid = !HostAddress.IsEmpty() && HostAddress.Len() <= 128; int32 Colons = 0;
	for (TCHAR C : HostAddress) { Valid &= FChar::IsAlnum(C) || C == TEXT('.') || C == TEXT('-') || C == TEXT(':'); Colons += C == TEXT(':'); }
	Valid &= Colons <= 1 && !HostAddress.StartsWith(TEXT(":")) && !HostAddress.EndsWith(TEXT(":"));
	if (Colons == 1)
	{
		FString Host, Port; HostAddress.Split(TEXT(":"), &Host, &Port);
		Valid &= !Port.IsEmpty() && Port.Len() <= 5 && Port.IsNumeric() && FCString::Atoi(*Port) >= 1 && FCString::Atoi(*Port) <= 65535;
	}
	if (!Valid) { ShowStatus(TEXT("Enter an IPv4 address or hostname with an optional numeric port from 1 to 65535; URL options are not accepted.")); return; }
	if (!Confirm(TEXT("join"), HostAddress, TEXT("Leave this world and join trusted host: ") + HostAddress)) { return; }
	AGeneratedCampaignGameMode* Mode = GetWorld()->GetAuthGameMode<AGeneratedCampaignGameMode>();
	if (!Mode || !Mode->SaveCampaign()) { ShowStatus(Mode ? Mode->LastError : TEXT("Campaign is unavailable.")); return; }
	UGameInstance* Instance = GetWorld()->GetGameInstance();
	UDroidSessionRecovery* Recovery = Instance ? Instance->GetSubsystem<UDroidSessionRecovery>() : nullptr;
	if (!Recovery) { ShowStatus(TEXT("Connection recovery is unavailable; join was not started.")); return; }
	Recovery->BeginJoin(Mode->SaveSlot);
	PC->CloseSessionPanel();
	PC->ClientTravel(HostAddress, TRAVEL_Absolute);
#endif
}

void UDroidSessionWidget::LeaveSession() { RequestLeave(false); }
void UDroidSessionWidget::LeaveRetainingLock() { RequestLeave(true); }

void UDroidSessionWidget::RequestLeave(bool RetainLock)
{
	AGeneratedCampaignController* PC = Controller();
	const AGeneratedCampaignWorldState* WorldState = GetWorld() ? GetWorld()->GetGameState<AGeneratedCampaignWorldState>() : nullptr;
	if (!PC || PC->GetNetMode() != NM_Client || !WorldState || !WorldState->WorldDescriptor.CampaignId.IsValid() || PC->LocalWorldEpoch() <= 0)
	{ ShowStatus(TEXT("A ready guest session is required to leave; if disconnected, use connection recovery.")); return; }
	if (PC->LeaveRequestPending) { ShowStatus(TEXT("A leave checkpoint is already pending; wait for the host response.")); return; }
	UDroidSessionRecovery* Recovery = GetWorld()->GetGameInstance() ? GetWorld()->GetGameInstance()->GetSubsystem<UDroidSessionRecovery>() : nullptr;
	if (!Recovery || !Recovery->CanReturn(GetWorld()))
	{ ShowStatus(TEXT("No saved source campaign is available; remain connected and recover the profile before leaving.")); return; }
	if (!RetainLock && PC->LocalOfferedTransfer.IsValid())
	{ ShowStatus(TEXT("The profile transfer is unresolved. Ask the host to cancel/return it or choose Leave with profile locked.")); return; }
	if (RetainLock)
	{
		UGeneratedDroidProfile* ProfileData = nullptr; FString Error;
		if (!PC->LocalOfferedProfile.IsValid() || !PC->LocalOfferedTransfer.IsValid() ||
			!FDroidGuestProfileStore::Load(PC->LocalOfferedProfile, ProfileData, Error) || !ProfileData || ProfileData->PendingTransfer != PC->LocalOfferedTransfer)
		{ ShowStatus(Error.IsEmpty() ? TEXT("No matching durable local profile lock is available; request host recovery first.") : Error); return; }
	}
	const FGuid Campaign = WorldState->WorldDescriptor.CampaignId;
	const FString Key = Campaign.ToString() + FString::FromInt(PC->LocalWorldEpoch()) + PC->LocalOfferedProfile.ToString() + PC->LocalOfferedTransfer.ToString();
	const FString Description = RetainLock ? TEXT("Leave this host after its checkpoint; the selected guest profile stays locked and must be recovered with the same campaign.") : TEXT("Leave this host after its checkpoint and return to the saved source campaign.");
	if (!Confirm(RetainLock ? TEXT("leave-locked") : TEXT("leave"), Key, Description)) { return; }
	PC->LeaveRequestPending = true; PC->LeaveRequestedAt = FPlatformTime::Seconds(); PC->LeaveRequestId = FGuid::NewGuid();
	PC->ServerRequestSessionLeave(PC->LeaveRequestId, PC->LocalWorldEpoch(), Campaign, PC->LocalOfferedProfile, PC->LocalOfferedTransfer, RetainLock);
	ShowStatus(TEXT("Waiting for the host to verify a checkpoint before departure."));
}

void UDroidSessionWidget::EndSession()
{
	AGeneratedCampaignController* PC = Controller();
	AGeneratedCampaignGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<AGeneratedCampaignGameMode>() : nullptr;
	UDroidSessionRecovery* Recovery = GetWorld() && GetWorld()->GetGameInstance() ? GetWorld()->GetGameInstance()->GetSubsystem<UDroidSessionRecovery>() : nullptr;
	if (!PC || !Mode || !Recovery || !Recovery->CanReturn(GetWorld()) || PC->GetNetMode() != NM_ListenServer || !PC->IsLocalController())
	{ ShowStatus(TEXT("Only the listen host can end a session with a saved source campaign.")); return; }
	const FString Key = Mode->CampaignId.ToString() + FString::FromInt(PC->LocalWorldEpoch());
	if (!Confirm(TEXT("end"), Key, TEXT("End this hosted session after a final verified checkpoint. Resolve all transfers and ask every guest to leave first."))) { return; }
	FString Error;
	if (!Mode->PrepareSessionEnd(PC, Error)) { ShowStatus(Error); return; }
	if (!Recovery->RequestReturn(GetWorld(), TEXT("Hosted session ended after a verified checkpoint. Returned to your source campaign."), Error)) { Mode->AbortSessionEnd(); ShowStatus(Error); return; }
	PC->CloseSessionPanel();
}

void UDroidSessionWidget::CreateProfile()
{
	AGeneratedCampaignController* PC = Controller(); if (!PC) { return; }
	if (!Confirm(TEXT("create"), TEXT("new"), TEXT("Create a new independent starter profile; this does not copy or remove a squad member."))) { return; }
	UGeneratedDroidProfile* NewProfile = NewObject<UGeneratedDroidProfile>(this);
	UItemCatalog* Catalog = UItemCatalog::CreateDefault(this);
	NewProfile->ProfileId = FGuid::NewGuid(); NewProfile->ItemCatalogHash = Catalog->Fingerprint();
	NewProfile->Droid.DroidId = FGuid::NewGuid(); NewProfile->Droid.Inventory.SetNum(64);
	NewProfile->Droid.Equipment.SetNum(int32(E_EquipmentSlot::ES_TotalCount)); NewProfile->Droid.Energy = 0;
	const int64 Seed = int64((uint64(NewProfile->Droid.DroidId.A) << 31 | NewProfile->Droid.DroidId.B) & uint64(MAX_int64));
	F_InventoryItem Weapon, Chip; FString Error;
	if (!UItemisationLibrary::RollItem(Catalog, TEXT("Weapon.Knuckle-Duster"), Seed, 1, E_Quality::Q_Common, Weapon, Error) ||
		!UItemisationLibrary::RollItem(Catalog, TEXT("Internal.0"), Seed, 1, E_Quality::Q_Common, Chip, Error) ||
		!UDroidInstructions::SetProgram(Chip, UDroidInstructions::StarterProgram(), Error)) { ShowStatus(Error); return; }
	NewProfile->Droid.Equipment[int32(E_EquipmentSlot::ES_Weapon)] = Weapon;
	NewProfile->Droid.Equipment[int32(E_EquipmentSlot::ES_Accessory)] = Chip;
	if (!NewProfile->Seal(Error) || !FDroidGuestProfileStore::Write(NewProfile, 0, FString(), Error)) { ShowStatus(Error); return; }
	RefreshProfiles(); Profile->SetText(FText::FromString(NewProfile->ProfileId.ToString()));
	ShowStatus(TEXT("Created and verified independent profile: ") + NewProfile->ProfileId.ToString());
}

void UDroidSessionWidget::ExportSquad()
{
	AGeneratedCampaignController* PC = Controller();
	AGeneratedCampaignGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<AGeneratedCampaignGameMode>() : nullptr;
	const int32 SquadIndex = SlotBox ? SlotBox->GetSelectedIndex() : INDEX_NONE;
	if (!PC || !Mode || PC->GetNetMode() != NM_Standalone || !Mode->Squad.IsValidIndex(SquadIndex) || !Mode->Squad[SquadIndex])
	{ ShowStatus(TEXT("Select a squad slot in the ready standalone source campaign.")); return; }
	const FGuid DroidId = Mode->Squad[SquadIndex]->DroidId;
	const FString Key = DroidId.ToString() + FString::FromInt(SquadIndex);
	if (!Confirm(TEXT("export"), Key, FString::Printf(TEXT("Move droid %s from slot %d, including all items and equipment, into a new local profile. Its slot receives an empty replacement."), *DroidId.ToString(), SquadIndex + 1))) { return; }
	FGuid Id; FString Error;
	const bool Success = Mode->ExportSquadMember(PC, SquadIndex, Id, Error);
	RefreshProfiles(); if (Id.IsValid()) { Profile->SetText(FText::FromString(Id.ToString())); }
	ShowStatus(Success ? TEXT("Export committed and local profile verified: ") + Id.ToString() : Error);
}

void UDroidSessionWidget::RecoverExport()
{
	AGeneratedCampaignController* PC = Controller();
	AGeneratedCampaignGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<AGeneratedCampaignGameMode>() : nullptr;
	FGuid Id; FString Error; UGeneratedDroidProfile* Local = nullptr;
	if (!PC || !Mode || !FGuid::Parse(Profile->GetText().ToString(), Id) || !FDroidGuestProfileStore::Load(Id, Local, Error) || !Local)
	{ ShowStatus(Error.IsEmpty() ? TEXT("Select a staged local export in its source campaign.") : Error); return; }
	if (!Confirm(TEXT("export-recover"), Id.ToString() + Local->Checksum, TEXT("Reconcile staged export ") + Id.ToString() + TEXT(" using this source campaign: a committed export is released; an uncommitted copy is permanently retired."))) { return; }
	if (!Mode->RecoverSquadExport(PC, Id, Error)) { ShowStatus(Error); return; }
	Local = nullptr;
	if (!FDroidGuestProfileStore::Load(Id, Local, Error) || !Local) { ShowStatus(Error.IsEmpty() ? TEXT("Reconciled profile could not be read.") : Error); return; }
	ShowStatus(Local->Version == 5 ? TEXT("Uncommitted export permanently retired; the campaign remains authoritative: ") + Id.ToString() : TEXT("Committed export profile recovered and verified: ") + Id.ToString());
}

void UDroidSessionWidget::InspectProfile()
{
	FGuid Id; FString Error; UGeneratedDroidProfile* Local = nullptr;
	if (!FGuid::Parse(Profile->GetText().ToString(), Id) || !Id.IsValid()) { ShowStatus(TEXT("Enter a valid local profile GUID.")); return; }
	if (!FDroidGuestProfileStore::Load(Id, Local, Error) || !Local) { ShowStatus(Error.IsEmpty() ? TEXT("Profile does not exist.") : Error); return; }
	ShowStatus(FString::Printf(TEXT("Profile %s | droid %s | generation %d | %s\ntransfer %s | bound campaign %s"), *Id.ToString(), *Local->Droid.DroidId.ToString(), Local->Sequence,
		Local->Version == 5 ? TEXT("uncommitted export retired; unusable") : Local->Version == 4 ? TEXT("local export staged; locked") : Local->PendingTransfer.IsValid() ? (Local->DispatchPrepared ? TEXT("dispatched; locked") : TEXT("unsent; locked")) : TEXT("available"),
		*Local->PendingTransfer.ToString(), Local->BoundCampaignId.IsValid() ? *Local->BoundCampaignId.ToString() : TEXT("unbound")));
}

void UDroidSessionWidget::Offer()
{
	AGeneratedCampaignController* PC = Controller(); FGuid Id; FString Error; UGeneratedDroidProfile* Local = nullptr;
	const AGeneratedCampaignWorldState* WorldState = GetWorld() ? GetWorld()->GetGameState<AGeneratedCampaignWorldState>() : nullptr;
	if (!PC || PC->GetNetMode() != NM_Client || !WorldState || !WorldState->WorldDescriptor.CampaignId.IsValid() || PC->LocalWorldEpoch() <= 0 ||
		!FGuid::Parse(Profile->GetText().ToString(), Id) || !Id.IsValid()) { ShowStatus(TEXT("A ready remote campaign and valid profile GUID are required.")); return; }
	if (!FDroidGuestProfileStore::Load(Id, Local, Error) || !Local) { ShowStatus(Error.IsEmpty() ? TEXT("Profile does not exist.") : Error); return; }
	const FGuid Campaign = WorldState->WorldDescriptor.CampaignId;
	if (Local->Version == 3 && Local->PendingTransfer.IsValid() && Local->BoundCampaignId != Campaign) { ShowStatus(TEXT("Locked profile belongs to a different campaign; it remains locked.")); return; }
	const FString Key = Id.ToString() + Local->Checksum + Campaign.ToString() + FString::FromInt(PC->LocalWorldEpoch());
	const FString Description = FString::Printf(TEXT("Offer profile %s, droid %s, generation %d to campaign %s. %s"), *Id.ToString(), *Local->Droid.DroidId.ToString(), Local->Sequence, *Campaign.ToString(),
		Local->PendingTransfer.IsValid() ? TEXT("Existing lock will be recovered, not imported anew.") : TEXT("The profile will be durably locked before sending."));
	if (!Confirm(TEXT("offer"), Key, Description)) { return; }
	PC->GuestOffer(Id.ToString());
}

void UDroidSessionWidget::CancelUnsent()
{
	AGeneratedCampaignController* PC = Controller(); FGuid Id; FString Error; UGeneratedDroidProfile* Local = nullptr;
	if (!PC || !FGuid::Parse(Profile->GetText().ToString(), Id) || !Id.IsValid() || !FDroidGuestProfileStore::Load(Id, Local, Error) || !Local)
	{ ShowStatus(Error.IsEmpty() ? TEXT("Select an existing profile.") : Error); return; }
	if (!Confirm(TEXT("unsent"), Id.ToString() + Local->Checksum, TEXT("Cancel only provably unsent transfer for profile ") + Id.ToString())) { return; }
	PC->GuestCancelUnsent(Id.ToString());
}

void UDroidSessionWidget::InspectGuest()
{
	AGeneratedCampaignController* PC = Controller();
	if (!PC || !PC->HasAuthority() || !PC->IsLocalController() || PC->GetNetMode() != NM_ListenServer) { ShowStatus(TEXT("Only the listen host can inspect guests.")); return; }
	const FString Text = PlayerId->GetText().ToString().TrimStartAndEnd(); if (Text.IsEmpty() || !Text.IsNumeric()) { ShowStatus(TEXT("Enter a connected player ID.")); return; }
	const int32 Id = FCString::Atoi(*Text);
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		AGeneratedCampaignController* Guest = Cast<AGeneratedCampaignController>(It->Get());
		if (!Guest || Guest == PC || !Guest->PlayerState || Guest->PlayerState->GetPlayerId() != Id) { continue; }
		if (Guest->GuestOfferProfile)
		{
			const UGeneratedDroidProfile* P = Guest->GuestOfferProfile;
			ShowStatus(FString::Printf(TEXT("Player %d | %s offer | profile %s | droid %s | transfer %s | campaign %s | epoch %d"), Id,
				Guest->GuestOfferResumeOnly ? TEXT("recovery") : TEXT("new"), *P->ProfileId.ToString(), *P->Droid.DroidId.ToString(), *P->PendingTransfer.ToString(),
				*P->BoundCampaignId.ToString(), Guest->GuestOfferEpoch)); return;
		}
		ShowStatus(FString::Printf(TEXT("Player %d | accepted profile %s | transfer %s"), Id, *Guest->AcceptedGuestProfile.ToString(), *Guest->AcceptedGuestTransfer.ToString())); return;
	}
	ShowStatus(TEXT("Player is not connected."));
}

void UDroidSessionWidget::Approve()
{
	AGeneratedCampaignController* PC = Controller(); if (!PC || !PC->HasAuthority() || !PC->IsLocalController() || PC->GetNetMode() != NM_ListenServer) { ShowStatus(TEXT("Only the listen host can approve.")); return; }
	const FString Text = PlayerId->GetText().ToString().TrimStartAndEnd(); if (Text.IsEmpty() || !Text.IsNumeric()) { ShowStatus(TEXT("Enter a connected player ID.")); return; }
	const int32 Id = FCString::Atoi(*Text); const int32 Target = SlotBox->GetSelectedIndex() + 1;
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		AGeneratedCampaignController* Guest = Cast<AGeneratedCampaignController>(It->Get());
		if (!Guest || Guest == PC || !Guest->PlayerState || Guest->PlayerState->GetPlayerId() != Id || !Guest->GuestOfferProfile) { continue; }
		const UGeneratedDroidProfile* P = Guest->GuestOfferProfile;
		const FString Key = Text + P->ProfileId.ToString() + P->PendingTransfer.ToString() + P->Checksum + FString::FromInt(Guest->GuestOfferEpoch) + FString::FromInt(Target);
		const FString Desc = FString::Printf(TEXT("Approve player %d profile %s droid %s transfer %s into slot %d, campaign %s."), Id, *P->ProfileId.ToString(), *P->Droid.DroidId.ToString(), *P->PendingTransfer.ToString(), Target, *P->BoundCampaignId.ToString());
		if (Confirm(TEXT("approve"), Key, Desc)) { PC->GuestApprove(Id, Target); } return;
	}
	ShowStatus(TEXT("No pending offer for that connected player."));
}

void UDroidSessionWidget::Reject()
{
	AGeneratedCampaignController* PC = Controller(); if (!PC || !PC->HasAuthority() || !PC->IsLocalController() || PC->GetNetMode() != NM_ListenServer) { ShowStatus(TEXT("Only the listen host can cancel an offer.")); return; }
	const FString Text = PlayerId->GetText().ToString().TrimStartAndEnd(); if (Text.IsEmpty() || !Text.IsNumeric()) { ShowStatus(TEXT("Enter a connected player ID.")); return; }
	const int32 Id = FCString::Atoi(*Text);
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		AGeneratedCampaignController* Guest = Cast<AGeneratedCampaignController>(It->Get());
		if (!Guest || Guest == PC || !Guest->PlayerState || Guest->PlayerState->GetPlayerId() != Id || !Guest->GuestOfferProfile) { continue; }
		const UGeneratedDroidProfile* P = Guest->GuestOfferProfile;
		const FString Key = Text + P->ProfileId.ToString() + P->PendingTransfer.ToString() + P->Checksum + FString::FromInt(Guest->GuestOfferEpoch);
		const FString Desc = FString::Printf(TEXT("Cancel player %d profile %s transfer %s in campaign %s. Imported or unbound legacy transfers cannot be cancelled."), Id, *P->ProfileId.ToString(), *P->PendingTransfer.ToString(), *P->BoundCampaignId.ToString());
		if (Confirm(TEXT("reject"), Key, Desc)) { PC->GuestCancel(Id); } return;
	}
	ShowStatus(TEXT("No pending offer for that connected player."));
}

void UDroidSessionWidget::Return()
{
	AGeneratedCampaignController* PC = Controller(); if (!PC || !PC->HasAuthority() || !PC->IsLocalController() || PC->GetNetMode() != NM_ListenServer) { ShowStatus(TEXT("Only the listen host can return a guest.")); return; }
	const FString Text = PlayerId->GetText().ToString().TrimStartAndEnd(); if (Text.IsEmpty() || !Text.IsNumeric()) { ShowStatus(TEXT("Enter a connected player ID.")); return; }
	const int32 Id = FCString::Atoi(*Text);
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		AGeneratedCampaignController* Guest = Cast<AGeneratedCampaignController>(It->Get());
		if (!Guest || Guest == PC || !Guest->PlayerState || Guest->PlayerState->GetPlayerId() != Id || !Guest->AcceptedGuestTransfer.IsValid()) { continue; }
		const FString Key = Text + Guest->AcceptedGuestProfile.ToString() + Guest->AcceptedGuestTransfer.ToString();
		const FString Desc = FString::Printf(TEXT("Return player %d profile %s transfer %s. Guest must switch away from its reserved droid."), Id, *Guest->AcceptedGuestProfile.ToString(), *Guest->AcceptedGuestTransfer.ToString());
		if (Confirm(TEXT("return"), Key, Desc)) { PC->GuestReturn(Id); } return;
	}
	ShowStatus(TEXT("No approved guest transfer for that connected player."));
}
