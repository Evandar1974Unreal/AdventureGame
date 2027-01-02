#include "GeneratedShop.h"
#include "GeneratedCampaign.h"
#include "GeneratedLevel.h"
#include "GeneratedChargingPoint.h"
#include "GeneratedChest.h"
#include "LevelBuilder.h"
#include "BaseInventoryComponent.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/HorizontalBox.h"
#include "Components/ScrollBox.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	bool HasOtherIdentity(const AGeneratedCampaignGameMode& Mode, const AGeneratedShopTerminal& Shop, const FGuid& Identity, const AGeneratedCampaignPlayer* Source, int32 BagSlot, int32 StockSlot)
	{
		auto Match = [&](const F_InventoryItem& Item) { return Item.Instance.Version && Item.Instance.Identity == Identity; };
		for (const AGeneratedCampaignPlayer* Droid : Mode.Squad)
		{
			if (!IsValid(Droid) || !Droid->Bag || !Droid->Items) { return true; }
			for (int32 I = 0; I < Droid->Bag->Inventory.Num(); ++I)
			{ if ((Droid != Source || I != BagSlot) && Match(Droid->Bag->Inventory[I])) { return true; } }
			if (Droid->Items->Equipment.ContainsByPredicate(Match) || Droid->Items->PowerEquipment.ContainsByPredicate(Match)) { return true; }
		}
		auto Saved = [&](const FGeneratedDroidSave& Droid) { return Droid.Inventory.ContainsByPredicate(Match) || Droid.Equipment.ContainsByPredicate(Match) || Droid.PowerEquipment.ContainsByPredicate(Match); };
		for (const FDroidGuestTransfer& Transfer : Mode.GuestTransfers) { if (Saved(Transfer.Parked)) { return true; } }
		for (const FDroidReturnReceipt& Receipt : Mode.GuestReceipts) { if (Saved(Receipt.Returned)) { return true; } }
		for (int32 I = 0; I < Shop.Stock.Num(); ++I) { if (I != StockSlot && Match(Shop.Stock[I].Item)) { return true; } }
		for (const AActor* Actor : Shop.Level->GameplayActors)
		{
			if (const AGeneratedLevelLoot* Loot = Cast<AGeneratedLevelLoot>(Actor); Loot && !Loot->bWasUsed && Match(Loot->InventoryItem)) { return true; }
			if (const AGeneratedLevelEnemy* Enemy = Cast<AGeneratedLevelEnemy>(Actor); Enemy && Enemy->Health > 0 && Match(Enemy->DeathItem)) { return true; }
			if (const AGeneratedChest* Chest = Cast<AGeneratedChest>(Actor); Chest && Chest->ContainerInventoryComponent && Chest->ContainerInventoryComponent->Inventory.ContainsByPredicate(Match)) { return true; }
		}
		return false;
	}
}

bool FGeneratedEconomy::Roll(const FLevelRecipe& Recipe, UItemCatalog* Catalog, const FString& Domain, int32 Index, F_InventoryItem& Item, FString& Error, FName RequiredDefinition)
{
	int32 Seed = 0;
	if (!Catalog || !Catalog->Validate(Error) || !Recipe.GetSeed(Seed, Error) || Index < 0 || Domain.IsEmpty())
	{ if (Error.IsEmpty()) { Error = TEXT("Invalid economy roll identity."); } return false; }
	const int32 Tier = FMath::Clamp(1 + (Seed - 1) / 2, 1, 64);
	const FString Hash = FLevelArchitect::Digest(Recipe.Canonical() + TEXT("|economy-v1|") + Domain + FString::Printf(TEXT("|%d|"), Index) + Catalog->Fingerprint());
	FLevelRandom Random(FParse::HexNumber(*Hash.Left(8)));
	TArray<const FItemDefinition*> Definitions;
	for (const FItemDefinition& Definition : Catalog->Definitions)
	{
		if (Definition.UnlockTier > Tier || (!RequiredDefinition.IsNone() && Definition.Id != RequiredDefinition)) { continue; }
		if (RequiredDefinition.IsNone() && Definition.Family != EItemWeaponFamily::None && Definition.UnlockTier < FMath::Max(1, FMath::Min(Tier, 23) - 8)) { continue; }
		Definitions.Add(&Definition);
	}
	Definitions.Sort([](const FItemDefinition& A, const FItemDefinition& B) { return A.Id.LexicalLess(B.Id); });
	if (Definitions.IsEmpty()) { Error = TEXT("No compatible economy definition available at this tier."); return false; }
	const FName Id = Definitions[Random.Below(Definitions.Num())]->Id;
	const int32 Draw = Random.Below(1000);
	E_Quality Quality = Draw < 700 ? E_Quality::Q_Common : E_Quality::Q_Uncommon;
	if (Domain == TEXT("enemy"))
	{
		const int32 Kind = Index % 4;
		const int32 Legendary[] = {1, 3, 10, 20};
		const int32 Epic[] = {10, 25, 60, 110};
		const int32 Rare[] = {80, 150, 260, 360};
		if (Draw < Legendary[Kind]) { Quality = E_Quality::Q_Legendary; }
		else if (Draw < Epic[Kind]) { Quality = E_Quality::Q_Epic; }
		else if (Draw < Rare[Kind]) { Quality = E_Quality::Q_Rare; }
		else if (Draw < 650) { Quality = E_Quality::Q_Uncommon; }
		else { Quality = E_Quality::Q_Common; }
	}
	const uint64 Hi = FParse::HexNumber(*Hash.Mid(8, 8));
	const uint64 Lo = FParse::HexNumber(*Hash.Mid(16, 8));
	const int64 RollSeed = int64(((Hi << 32) | Lo) & uint64(MAX_int64));
	return UItemisationLibrary::RollItem(Catalog, Id, RollSeed, Tier, Quality, Item, Error);
}

bool FGeneratedEconomy::DemolitionCharge(const FLevelRecipe& Recipe, const FString& Domain, int32 Index, F_InventoryItem& Item, FString& Error)
{
	Error.Empty();
	int32 Seed = 0;
	if (!Recipe.GetSeed(Seed, Error) || (Domain != TEXT("shop") && Domain != TEXT("chest")) || Index < 0)
	{ if (Error.IsEmpty()) { Error = TEXT("Invalid demolition charge source."); } return false; }
	UItemCatalog* Charges = UItemCatalog::CreateDemolitionDefault(GetTransientPackage());
	if (!Charges->Validate(Error)) { return false; }
	const FString Hash = FLevelArchitect::Digest(Recipe.Canonical() + TEXT("|demolition-v1|") + Domain + FString::Printf(TEXT("|%d|"), Index) + Charges->Fingerprint());
	const uint64 Hi = FParse::HexNumber(*Hash.Left(8));
	const uint64 Lo = FParse::HexNumber(*Hash.Mid(8, 8));
	const int64 ChargeSeed = int64(((Hi << 32) | Lo) & uint64(MAX_int64));
	return UItemisationLibrary::RollItem(Charges, TEXT("Utility.DemolitionCharge"), ChargeSeed, 1, E_Quality::Q_Common, Item, Error);
}

int32 FGeneratedEconomy::BuyPrice(const F_InventoryItem& Item)
{
	return 50 + FMath::Clamp(Item.Instance.Tier, 1, 64) * 10 + int32(Item.Quality) * 20;
}

AGeneratedShopTerminal::AGeneratedShopTerminal()
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	StaticMesh->SetStaticMesh(Cube.Object); StaticMesh->SetRelativeScale3D(FVector(.45, .6, 1.2));
	StaticMesh->SetCollisionProfileName(TEXT("BlockAll"));
	ActorName = TEXT("Equipment shop"); Action = FText::FromString(TEXT("Trade"));
}

bool AGeneratedShopTerminal::Placement(const FLevelLayout& Layout, FTransform& Transform)
{
	if (Layout.Rooms.IsEmpty()) { return false; }
	const FLevelRoom& Room = Layout.Rooms[0];
	FTransform Charger;
	if (!AGeneratedChargingPoint::Placement(Layout, Room, Room.Id % 2 == 0 ? EChargingPointKind::Console : EChargingPointKind::WallSocket, Charger)) { return false; }
	for (const FIntPoint Face : {FIntPoint(-1, 0), FIntPoint(0, -1), FIntPoint(1, 0), FIntPoint(0, 1)})
	{
		const FVector Out(Face.X, Face.Y, 0), Side(-Face.Y, Face.X, 0);
		const double Radius = Face.X ? Room.HalfSize.X : Room.HalfSize.Y;
		const double Width = Face.X ? Room.HalfSize.Y : Room.HalfSize.X;
		if (Radius < 200 || Width < 200) { continue; }
		for (int32 Sign : {-1, 1})
		{
			const double Along = Sign * (Width - 60);
			bool Opening = false;
			for (const FLevelLink& Link : Layout.Links)
			{
				if (Link.A != Room.Id && Link.B != Room.Id) { continue; }
				const FVector Offset = FVector(Link.A == Room.Id ? Link.Start : Link.End) - FVector(Room.Center);
				if (FMath::IsNearlyEqual(FVector::DotProduct(Offset, Out), Radius, 1.0) && FMath::Abs(FVector::DotProduct(Offset, Side) - Along) < 240) { Opening = true; break; }
			}
			if (Opening) { continue; }
			const FVector Location = FVector(Room.Center) + Out * (Radius - 24) + Side * Along + FVector(0, 0, 60);
			if (FVector::DistSquared2D(Location, Charger.GetLocation()) < FMath::Square(140.0)) { continue; }
			Transform = FTransform((-Out).Rotation(), Location);
			return true;
		}
	}
	return false;
}

bool AGeneratedShopTerminal::InitializeStock(UItemCatalog* Catalog, const FLevelRecipe& Recipe, FString& Error)
{
	int32 Seed = 0;
	if (!Recipe.GetSeed(Seed, Error)) { return false; }
	const int32 Model = FMath::Clamp((FMath::Clamp(1 + (Seed - 1) / 2, 1, 64) - 1) / 8, 0, 3);
	const FName Essentials[] = {TEXT("Weapon.Knuckle-Duster"), FName(*FString::Printf(TEXT("Power.Fuel.%d"), Model)), FName(*FString::Printf(TEXT("Power.Battery.%d"), Model)), FName(*FString::Printf(TEXT("Backpack.%d"), Model))};
	TArray<FGeneratedShopEntry> NewStock;
	for (int32 Index = 0; Index < 8; ++Index)
	{
		FGeneratedShopEntry Entry;
		if (!FGeneratedEconomy::Roll(Recipe, Catalog, Index < 4 ? TEXT("shop-essential-v1") : TEXT("shop"), Index, Entry.Item, Error, Index < 4 ? Essentials[Index] : NAME_None)) { return false; }
		Entry.Price = FGeneratedEconomy::BuyPrice(Entry.Item); NewStock.Add(MoveTemp(Entry));
	}
	Stock = MoveTemp(NewStock); return true;
}

bool AGeneratedShopTerminal::CanTrade(const AGeneratedCampaignController* PC, FString& Error) const
{
	const AGeneratedCampaignPlayer* Droid = PC ? Cast<AGeneratedCampaignPlayer>(PC->GetPawn()) : nullptr;
	const AGeneratedCampaignGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<AGeneratedCampaignGameMode>() : nullptr;
	if (GetNetMode() != NM_Standalone || !HasAuthority() || !PC || !PC->IsLocalController() || !Droid || Droid->Health <= 0 || !Droid->Bag || !Mode || Mode->IsLoading() || !Mode->Builder || Mode->Builder->CurrentLevel != Level || !IsValid(Level))
	{ Error = TEXT("Shop requires a living standalone droid in the current ready base."); return false; }
	if (FVector::DistSquared(Droid->GetActorLocation(), GetActorLocation()) > FMath::Square(350.0))
	{ Error = TEXT("Shop is out of reach."); return false; }
	FHitResult Hit; FCollisionQueryParams Query(SCENE_QUERY_STAT(ShopReach), false, Droid);
	if (GetWorld()->LineTraceSingleByChannel(Hit, Droid->GetActorLocation(), GetActorLocation(), ECC_Visibility, Query) && Hit.GetActor() != this)
	{ Error = TEXT("Shop is obstructed."); return false; }
	return true;
}

bool AGeneratedShopTerminal::Buy(AGeneratedCampaignController* PC, int32 Index, const FGuid& Identity, FString& Error)
{
	Error.Empty();
	if (!CanTrade(PC, Error)) { return false; }
	AGeneratedCampaignGameMode* Mode = GetWorld()->GetAuthGameMode<AGeneratedCampaignGameMode>();
	AGeneratedCampaignPlayer* Droid = CastChecked<AGeneratedCampaignPlayer>(PC->GetPawn());
	if (!Stock.IsValidIndex(Index) || !Identity.IsValid() || Stock[Index].Item.Instance.Identity != Identity || Stock[Index].Price != (Stock[Index].Buyback ? FGeneratedEconomy::BuyPrice(Stock[Index].Item) / 2 : FGeneratedEconomy::BuyPrice(Stock[Index].Item)) || !Mode->ItemCatalog || !UItemisationLibrary::ValidateItem(Stock[Index].Item, *Mode->ItemCatalog, Error))
	{ if (Error.IsEmpty()) { Error = TEXT("Selected stock is stale or invalid."); } return false; }
	if (Mode->Gold < 0) { Error = TEXT("Wallet balance is invalid."); return false; }
	if (Mode->Gold < Stock[Index].Price) { Error = TEXT("Not enough gold."); return false; }
	int32 Empty = INDEX_NONE; bool Found = false; Droid->Bag->GetEmptyInventorySpace(Empty, Found);
	if (!Found || !Droid->Bag->Inventory.IsValidIndex(Empty)) { Error = TEXT("Inventory is full."); return false; }
	if (!Mode->Squad.Contains(Droid) || HasOtherIdentity(*Mode, *this, Identity, nullptr, INDEX_NONE, Index))
	{ Error = TEXT("Stock identity conflicts with the campaign or squad."); return false; }
	const FGeneratedShopEntry Entry = Stock[Index];
	if (!Droid->Bag->SetInventoryItem(Empty, Entry.Item)) { Error = TEXT("Could not insert purchased item."); return false; }
	Mode->Gold -= Entry.Price; Stock.RemoveAt(Index); PC->RefreshCampaignInventoryUI(); return true;
}

bool AGeneratedShopTerminal::Sell(AGeneratedCampaignController* PC, int32 Index, const FGuid& Identity, FString& Error)
{
	Error.Empty();
	if (!CanTrade(PC, Error)) { return false; }
	AGeneratedCampaignGameMode* Mode = GetWorld()->GetAuthGameMode<AGeneratedCampaignGameMode>();
	AGeneratedCampaignPlayer* Droid = CastChecked<AGeneratedCampaignPlayer>(PC->GetPawn());
	if (!Droid->Bag->Inventory.IsValidIndex(Index) || !Identity.IsValid()) { Error = TEXT("Selected bag item is stale."); return false; }
	const F_InventoryItem Item = Droid->Bag->Inventory[Index];
	if (Item.Instance.Identity != Identity || !Item.Instance.Version || !Item.bIsDropable || !Mode->ItemCatalog || !UItemisationLibrary::ValidateItem(Item, *Mode->ItemCatalog, Error))
	{ if (Error.IsEmpty()) { Error = TEXT("Only valid exact, droppable items can be sold."); } return false; }
	if (Stock.Num() >= 128) { Error = TEXT("Shop buyback storage is full."); return false; }
	if (!Mode->Squad.Contains(Droid) || HasOtherIdentity(*Mode, *this, Identity, Droid, Index, INDEX_NONE))
	{ Error = TEXT("Sold item identity conflicts with the campaign or squad."); return false; }
	const int32 Price = FGeneratedEconomy::BuyPrice(Item) / 2;
	if (Mode->Gold < 0 || Price > MAX_int32 - Mode->Gold) { Error = TEXT("Wallet capacity exceeded."); return false; }
	if (!Droid->Bag->ClearInventoryItem(Index)) { Error = TEXT("Could not remove sold item."); return false; }
	FGeneratedShopEntry Entry; Entry.Item = Item; Entry.Price = Price; Entry.Buyback = true;
	Stock.Add(MoveTemp(Entry)); Mode->Gold += Price; PC->RefreshCampaignInventoryUI(); return true;
}

bool AGeneratedShopTerminal::OnActorUsed_Implementation(APlayerController* Controller)
{
	AGeneratedCampaignController* PC = Cast<AGeneratedCampaignController>(Controller); FString Error;
	if (!CanTrade(PC, Error)) { if (PC) { PC->Message(Error); } return false; }
	return PC->OpenShop(this);
}

bool AGeneratedCampaignController::OpenShop(AGeneratedShopTerminal* Terminal)
{
	if (!IsLocalController() || GetNetMode() != NM_Standalone || !Terminal || IsProgramming()) { return false; }
	AGeneratedCampaignPlayer* Droid = Cast<AGeneratedCampaignPlayer>(GetPawn());
	if (!Droid || Droid->ShowInventory) { Message(TEXT("Close inventory before trading.")); return false; }
	Droid->ResetMovement();
	ShopWidget = CreateWidget<UGeneratedShopWidget>(this, UGeneratedShopWidget::StaticClass());
	if (!ShopWidget) { Message(TEXT("Cannot create shop widget."), true); return false; }
	ShopWidget->InitializeShop(Terminal); ShopWidget->AddToViewport();
	FInputModeUIOnly Mode; Mode.SetWidgetToFocus(ShopWidget->TakeWidget()); SetInputMode(Mode); bShowMouseCursor = true; return true;
}

void AGeneratedCampaignController::CloseShop()
{
	if (!ShopWidget) { return; }
	ShopWidget->RemoveFromParent(); ShopWidget = nullptr;
	bShowMouseCursor = false; SetInputMode(FInputModeGameOnly());
}

TSharedRef<SWidget> UGeneratedShopWidget::RebuildWidget()
{
	SetIsFocusable(true);
	if (Summary) { return Super::RebuildWidget(); }
	UBorder* Background = WidgetTree->ConstructWidget<UBorder>(); Background->SetBrushColor(FLinearColor(.02f, .03f, .05f, .98f)); Background->SetPadding(FMargin(24)); WidgetTree->RootWidget = Background;
	UScrollBox* Scroll = WidgetTree->ConstructWidget<UScrollBox>(); Background->SetContent(Scroll);
	UVerticalBox* Panel = WidgetTree->ConstructWidget<UVerticalBox>(); Scroll->AddChild(Panel);
	auto Text = [&](const TCHAR* Caption) { UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>(); Label->SetText(FText::FromString(Caption)); Label->SetAutoWrapText(true); Panel->AddChild(Label); return Label; };
	Text(TEXT("EQUIPMENT SHOP — world continues in real time")); Summary = Text(TEXT("")); StockText = Text(TEXT(""));
	auto Button = [&](const TCHAR* Caption, UHorizontalBox* Row) { UButton* Control = WidgetTree->ConstructWidget<UButton>(); UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>(); Label->SetText(FText::FromString(Caption)); Control->AddChild(Label); Row->AddChild(Control); return Control; };
	UHorizontalBox* StockRow = WidgetTree->ConstructWidget<UHorizontalBox>(); Panel->AddChild(StockRow);
	Button(TEXT("Previous stock"), StockRow)->OnClicked.AddDynamic(this, &UGeneratedShopWidget::PreviousStock);
	Button(TEXT("Next stock"), StockRow)->OnClicked.AddDynamic(this, &UGeneratedShopWidget::NextStock);
	Button(TEXT("Buy / buy back"), StockRow)->OnClicked.AddDynamic(this, &UGeneratedShopWidget::Buy);
	BagText = Text(TEXT("")); UHorizontalBox* BagRow = WidgetTree->ConstructWidget<UHorizontalBox>(); Panel->AddChild(BagRow);
	Button(TEXT("Previous bag slot"), BagRow)->OnClicked.AddDynamic(this, &UGeneratedShopWidget::PreviousBag);
	Button(TEXT("Next bag slot"), BagRow)->OnClicked.AddDynamic(this, &UGeneratedShopWidget::NextBag);
	Button(TEXT("Sell"), BagRow)->OnClicked.AddDynamic(this, &UGeneratedShopWidget::Sell);
	Result = Text(TEXT("")); UHorizontalBox* Last = WidgetTree->ConstructWidget<UHorizontalBox>(); Panel->AddChild(Last);
	Button(TEXT("Close"), Last)->OnClicked.AddDynamic(this, &UGeneratedShopWidget::Close);
	Refresh(); return Super::RebuildWidget();
}

void UGeneratedShopWidget::InitializeShop(AGeneratedShopTerminal* Terminal)
{
	Shop = Terminal;
	BoundDroid = GetOwningPlayer() ? Cast<AGeneratedCampaignPlayer>(GetOwningPlayer()->GetPawn()) : nullptr;
	Refresh();
}

void UGeneratedShopWidget::Refresh()
{
	if (!Summary) { return; }
	AGeneratedCampaignController* PC = Cast<AGeneratedCampaignController>(GetOwningPlayer());
	AGeneratedCampaignPlayer* Droid = PC ? Cast<AGeneratedCampaignPlayer>(PC->GetPawn()) : nullptr;
	const AGeneratedCampaignGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<AGeneratedCampaignGameMode>() : nullptr;
	Summary->SetText(FText::FromString(FString::Printf(TEXT("Shared gold: %d"), Mode ? Mode->Gold : 0)));
	StockIdentity.Invalidate(); BagIdentity.Invalidate();
	if (Shop && !Shop->Stock.IsEmpty())
	{
		StockIndex = FMath::Clamp(StockIndex, 0, Shop->Stock.Num() - 1); const FGeneratedShopEntry& Entry = Shop->Stock[StockIndex]; StockIdentity = Entry.Item.Instance.Identity;
		StockText->SetText(FText::FromString(FString::Printf(TEXT("Stock %d/%d — %s%s — %d gold\n%s"), StockIndex + 1, Shop->Stock.Num(), Entry.Buyback ? TEXT("Buyback: ") : TEXT(""), *Entry.Item.Name.ToString(), Entry.Price, *UItemisationLibrary::DescribeItem(Entry.Item).ToString())));
	}
	else { StockText->SetText(FText::FromString(TEXT("Stock empty."))); }
	if (Droid && Droid->Bag && !Droid->Bag->Inventory.IsEmpty())
	{
		BagIndex = FMath::Clamp(BagIndex, 0, Droid->Bag->Inventory.Num() - 1); const F_InventoryItem& Item = Droid->Bag->Inventory[BagIndex]; BagIdentity = Item.Instance.Identity;
		BagText->SetText(FText::FromString(FString::Printf(TEXT("Bag %d/%d — %s%s"), BagIndex + 1, Droid->Bag->Inventory.Num(), Item.ID.IsNone() ? TEXT("Empty") : *Item.Name.ToString(), Item.Instance.Version ? *FString::Printf(TEXT(" — sell for %d"), FGeneratedEconomy::BuyPrice(Item) / 2) : TEXT(""))));
	}
}

void UGeneratedShopWidget::PreviousStock() { --StockIndex; Refresh(); }
void UGeneratedShopWidget::NextStock() { ++StockIndex; Refresh(); }
void UGeneratedShopWidget::PreviousBag() { --BagIndex; Refresh(); }
void UGeneratedShopWidget::NextBag() { ++BagIndex; Refresh(); }
void UGeneratedShopWidget::Buy() { if (!BoundDroid.IsValid() || !GetOwningPlayer() || GetOwningPlayer()->GetPawn() != BoundDroid.Get()) { if (AGeneratedCampaignController* PC = Cast<AGeneratedCampaignController>(GetOwningPlayer())) { PC->Message(TEXT("Shop closed: controlled droid changed.")); } Close(); return; } FString Error = TEXT("Shop is unavailable."); const bool Success = IsValid(Shop) && Shop->Buy(Cast<AGeneratedCampaignController>(GetOwningPlayer()), StockIndex, StockIdentity, Error); if (Result) { Result->SetText(FText::FromString(Success ? TEXT("Purchased.") : Error)); } Refresh(); }
void UGeneratedShopWidget::Sell() { if (!BoundDroid.IsValid() || !GetOwningPlayer() || GetOwningPlayer()->GetPawn() != BoundDroid.Get()) { if (AGeneratedCampaignController* PC = Cast<AGeneratedCampaignController>(GetOwningPlayer())) { PC->Message(TEXT("Shop closed: controlled droid changed.")); } Close(); return; } FString Error = TEXT("Shop is unavailable."); const bool Success = IsValid(Shop) && Shop->Sell(Cast<AGeneratedCampaignController>(GetOwningPlayer()), BagIndex, BagIdentity, Error); if (Result) { Result->SetText(FText::FromString(Success ? TEXT("Sold; available for buyback." ) : Error)); } Refresh(); }
void UGeneratedShopWidget::Close() { if (AGeneratedCampaignController* PC = Cast<AGeneratedCampaignController>(GetOwningPlayer())) { PC->CloseShop(); } else { RemoveFromParent(); } }
FReply UGeneratedShopWidget::NativeOnPreviewKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) { if (Event.GetKey() == EKeys::Escape) { Close(); return FReply::Handled(); } return Super::NativeOnPreviewKeyDown(Geometry, Event); }
void UGeneratedShopWidget::NativeTick(const FGeometry& Geometry, float DeltaSeconds)
{
	Super::NativeTick(Geometry, DeltaSeconds); FString Error;
	if (!BoundDroid.IsValid() || !GetOwningPlayer() || GetOwningPlayer()->GetPawn() != BoundDroid.Get()) { Error = TEXT("Controlled droid changed."); }
	else if (!IsValid(Shop)) { Error = TEXT("Shop is unavailable."); }
	else if (Shop->CanTrade(Cast<AGeneratedCampaignController>(GetOwningPlayer()), Error)) { return; }
	if (AGeneratedCampaignController* PC = Cast<AGeneratedCampaignController>(GetOwningPlayer())) { PC->Message(TEXT("Shop closed: ") + Error); }
	Close();
}

#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
void AGeneratedCampaignController::EconomySmoke(const FString& Phase)
{
	auto Fail = [&](const FString& Reason) { CloseChest(); CloseShop(); UE_LOG(LogTemp, Error, TEXT("EconomySmoke FAIL: %s"), *Reason); FPlatformMisc::RequestExit(false); };
	AGeneratedCampaignGameMode* Mode = GetWorld()->GetAuthGameMode<AGeneratedCampaignGameMode>();
	AGeneratedCampaignPlayer* Droid = Cast<AGeneratedCampaignPlayer>(GetPawn());
	if (!Mode || !Mode->SaveSlot.StartsWith(TEXT("EconomyAcceptance_")) || GetNetMode() != NM_Standalone || !IsLocalController() || !Droid || !Droid->Bag || !Mode->Builder || !Mode->Builder->CurrentLevel || (Phase != TEXT("write") && Phase != TEXT("restore")))
	{ Fail(TEXT("requires standalone, write/restore phase and an EconomyAcceptance_ test slot.")); return; }
	AGeneratedLevel* Level = Mode->Builder->CurrentLevel;
	AGeneratedShopTerminal* Shop = nullptr;
	AGeneratedChest* Chest = nullptr;
	for (AActor* Actor : Level->GameplayActors)
	{
		if (AGeneratedShopTerminal* Candidate = Cast<AGeneratedShopTerminal>(Actor)) { if (Shop) { Fail(TEXT("multiple shops")); return; } Shop = Candidate; }
		if (!Chest) { Chest = Cast<AGeneratedChest>(Actor); }
	}
	if (!Shop || !Chest || !Chest->ContainerInventoryComponent) { Fail(TEXT("shop or chest missing")); return; }
	F_InventoryItem Expected; FString Error;
	F_InventoryItem ExpectedChest;
	if (!FGeneratedEconomy::Roll(Level->Layout.Recipe, Mode->ItemCatalog, TEXT("chest-v1"), Chest->StableId * 2, ExpectedChest, Error)) { Fail(Error); return; }
	if (!FGeneratedEconomy::Roll(Level->Layout.Recipe, Mode->ItemCatalog, TEXT("shop-essential-v1"), 0, Expected, Error, TEXT("Weapon.Knuckle-Duster"))) { Fail(Error); return; }
	const FGuid Id = Expected.Instance.Identity; const int32 Price = FGeneratedEconomy::BuyPrice(Expected); const int32 FinalGold = 1000 - Price + Price / 2;
	auto HasBuyback = [&]() { return Shop->Stock.ContainsByPredicate([&](const FGeneratedShopEntry& Entry) { return Entry.Buyback && Entry.Item.Instance.Identity == Id && Entry.Price == Price / 2; }); };
	if (Phase == TEXT("write"))
	{
		if (Mode->SaveSequence != 1 || Mode->Gold != 0 || Shop->Stock.IsEmpty() || Shop->Stock[0].Item.Instance.Identity != Id || Level->Layout.Rooms.IsEmpty()) { Fail(TEXT("write requires a fresh, unique test slot.")); return; }
		const FLevelRoom* ChestRoom = Level->Layout.Rooms.FindByPredicate([Chest](const FLevelRoom& Room) { return Room.Id == Chest->StableId; });
		if (!ChestRoom || Chest->ContainerInventoryComponent->Inventory[0].Instance.Identity != ExpectedChest.Instance.Identity) { Fail(TEXT("fresh chest contents differ.")); return; }
		const FVector ChestCenter = Level->GetActorTransform().TransformPosition(FVector(ChestRoom->Center));
		Droid->SetActorLocation(Chest->GetActorLocation() + (ChestCenter - Chest->GetActorLocation()).GetSafeNormal2D() * 150 + FVector(0, 0, 50), false, nullptr, ETeleportType::TeleportPhysics);
		if (!Chest->OnActorUsed_Implementation(this) || !HasValidChestContext()) { Fail(TEXT("chest UI did not open.")); return; }
		int32 ChestBagSlot = INDEX_NONE; bool Found = false; Droid->Bag->GetEmptyInventorySpace(ChestBagSlot, Found);
		if (!Found) { Fail(TEXT("no room for chest test item.")); return; }
		const int32 DisplaySlot = int32(E_EquipmentSlot::ES_TotalCount) + ChestBagSlot;
		IMainHUDInterface::Execute_UITakeContainerItem(this, 0, DisplaySlot);
		if (Droid->Bag->Inventory[ChestBagSlot].Instance.Identity != ExpectedChest.Instance.Identity || !Chest->ContainerInventoryComponent->Inventory[0].ID.IsNone()) { Fail(TEXT("chest take callback failed.")); return; }
		IMainHUDInterface::Execute_UIDepositContainerItem(this, DisplaySlot, 10);
		if (Chest->ContainerInventoryComponent->Inventory[10].Instance.Identity != ExpectedChest.Instance.Identity || !Droid->Bag->Inventory[ChestBagSlot].ID.IsNone()) { Fail(TEXT("chest deposit callback failed.")); return; }
		CloseChest(); if (Droid->ShowInventory) { ToggleCampaignInventory(); }
		const FVector Center = Level->GetActorTransform().TransformPosition(FVector(Level->Layout.Rooms[0].Center));
		const FVector TowardCenter = (Center - Shop->GetActorLocation()).GetSafeNormal2D();
		Droid->SetActorLocation(Shop->GetActorLocation() + TowardCenter * 150 + FVector(0, 0, 30), false, nullptr, ETeleportType::TeleportPhysics);
		Mode->Gold = 1000;
		if (!Shop->OnActorUsed_Implementation(this) || !ShopWidget || !ShopWidget->IsInViewport()) { Fail(TEXT("shop widget did not open.")); return; }
		TArray<UWidget*> Widgets; ShopWidget->WidgetTree->GetAllWidgets(Widgets);
		auto Click = [&](const TCHAR* Caption)
		{
			for (UWidget* Widget : Widgets) { UButton* Button = Cast<UButton>(Widget); UTextBlock* Label = Button ? Cast<UTextBlock>(Button->GetChildAt(0)) : nullptr; if (Label && Label->GetText().ToString() == Caption) { Button->OnClicked.Broadcast(); return true; } }
			return false;
		};
		if (!Click(TEXT("Buy / buy back"))) { Fail(TEXT("buy button missing.")); return; }
		const int32 BagSlot = Droid->Bag->Inventory.IndexOfByPredicate([&](const F_InventoryItem& Item) { return Item.Instance.Identity == Id; });
		if (BagSlot == INDEX_NONE || Mode->Gold != 1000 - Price || Shop->Stock.Num() != 7) { Fail(TEXT("buy callback failed.")); return; }
		for (int32 I = 0; I < BagSlot; ++I) { if (!Click(TEXT("Next bag slot"))) { Fail(TEXT("bag navigation missing.")); return; } }
		if (!Click(TEXT("Sell")) || !HasBuyback() || Mode->Gold != FinalGold) { Fail(TEXT("sell callback failed.")); return; }
		for (int32 I = 0; I < Shop->Stock.Num() - 1; ++I) { if (!Click(TEXT("Next stock"))) { Fail(TEXT("stock navigation missing.")); return; } }
		if (!Click(TEXT("Buy / buy back")) || HasBuyback() || Droid->Bag->Inventory[BagSlot].Instance.Identity != Id || Mode->Gold != 1000 - Price) { Fail(TEXT("buyback callback failed.")); return; }
		if (!Click(TEXT("Sell")) || !HasBuyback() || Mode->Gold != FinalGold) { Fail(TEXT("second sell callback failed.")); return; }
		CloseShop();
		if (!Mode->SaveCampaign()) { Fail(Mode->LastError); return; }
	}
	if (!HasBuyback() || Mode->Gold != FinalGold || !Chest->ContainerInventoryComponent->Inventory[0].ID.IsNone() || Chest->ContainerInventoryComponent->Inventory[10].Instance.Identity != ExpectedChest.Instance.Identity)
	{ Fail(TEXT("restored wallet, exact buyback or chest contents differ.")); return; }
	const FString Slot = Mode->SaveSlot + (Mode->SaveSequence % 2 ? TEXT(".A") : TEXT(".B"));
	UGeneratedCampaignSave* Saved = Cast<UGeneratedCampaignSave>(UGameplayStatics::LoadGameFromSlot(Slot, 0));
	if (!Saved || !Saved->Validate(Error) || Saved->Schema != 8 || Saved->Gold != FinalGold || !Saved->ShopStock.ContainsByPredicate([&](const FGeneratedShopEntry& Entry) { return Entry.Buyback && Entry.Item.Instance.Identity == Id && Entry.Price == Price / 2; }) ||
		!Saved->Chests.ContainsByPredicate([&](const FGeneratedChestSave& State) { return State.Id == Chest->StableId && State.Items.IsValidIndex(10) && State.Items[0].ID.IsNone() && State.Items[10].Instance.Identity == ExpectedChest.Instance.Identity; }))
	{ Fail(TEXT("schema-8 checkpoint readback failed: ") + Error); return; }
	UE_LOG(LogTemp, Display, TEXT("EconomySmoke %s PASS: %s schema-8 exact buyback and chest, gold=%d id=%s"), *Phase, Phase == TEXT("write") ? TEXT("actual button callbacks and") : TEXT("restored"), Mode->Gold, *Id.ToString());
	FPlatformMisc::RequestExit(false);
}
#endif
