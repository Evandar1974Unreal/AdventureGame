#include "EquipmentMuseum.h"
#include "Blueprint/WidgetTree.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/InputComponent.h"
#include "Components/ScrollBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Misc/CommandLine.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextBlock.h"
#include "Components/TextRenderComponent.h"
#include "Components/VerticalBox.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/SpectatorPawnMovement.h"
#include "GameFramework/PlayerInput.h"
#include "InputCoreTypes.h"
#include "Misc/Parse.h"
#include "UObject/ConstructorHelpers.h"

AEquipmentPedestal::AEquipmentPedestal()
{
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	Plinth = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Plinth"));
	Plinth->SetupAttachment(GetRootComponent());
	DisplayMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DisplayMesh"));
	DisplayMesh->SetupAttachment(GetRootComponent());
	DisplayMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Label = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Label"));
	Label->SetupAttachment(GetRootComponent());
	Label->SetRelativeLocation(FVector(-65, 0, 20));
	Label->SetRelativeRotation(FRotator(0, 180, 0));
	Label->SetHorizontalAlignment(EHTA_Center);
	Label->SetWorldSize(10);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	Plinth->SetStaticMesh(Cube.Object);
	Plinth->SetCollisionProfileName(TEXT("BlockAll"));
}

void AEquipmentPedestal::Configure(const FItemDefinition& Definition)
{
	DefinitionId = Definition.Id;
	Plinth->SetRelativeScale3D(FVector(1.2, 1.2, .8));
	DisplayMesh->SetAbsolute(false, false, true);
	DisplayMesh->SetStaticMesh(Definition.Mesh);
	const FBoxSphereBounds Bounds = Definition.Mesh->GetBounds();
	const double Largest = Bounds.BoxExtent.GetMax() * 2;
	const double Scale = Largest > 0 ? 90 / Largest : 1;
	DisplayMesh->SetWorldScale3D(FVector(Scale));
	DisplayMesh->SetRelativeLocation(FVector(0, 0, 100) - Bounds.Origin * Scale);
	Label->SetAbsolute(false, false, true);
	Label->SetWorldScale3D(FVector(1));
	Label->SetText(FText::FromString(Definition.Name.ToString() + TEXT("\n") + Definition.Id.ToString()));
}

AEquipmentMuseumPawn::AEquipmentMuseumPawn()
{
	if (USpectatorPawnMovement* Movement = Cast<USpectatorPawnMovement>(GetMovementComponent()))
	{ Movement->MaxSpeed = 900; }
}

void AEquipmentMuseumPawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	static bool AddedBindings = false;
	if (!AddedBindings)
	{
		UPlayerInput::AddEngineDefinedAxisMapping(FInputAxisKeyMapping(TEXT("EquipmentMuseum_MoveUp"), EKeys::SpaceBar, 1));
		UPlayerInput::AddEngineDefinedAxisMapping(FInputAxisKeyMapping(TEXT("EquipmentMuseum_MoveUp"), EKeys::LeftControl, -1));
		AddedBindings = true;
	}
	PlayerInputComponent->AxisBindings.RemoveAll([](const FInputAxisBinding& Binding)
	{ return Binding.AxisName == TEXT("DefaultPawn_MoveUp"); });
	PlayerInputComponent->BindAxis(TEXT("EquipmentMuseum_MoveUp"), this, &AEquipmentMuseumPawn::MoveUp_World);
	if (APlayerController* PC = Cast<APlayerController>(Controller); PC && PC->PlayerInput)
	{ PC->PlayerInput->ForceRebuildingKeyMaps(false); }
}

TSharedRef<SWidget> UEquipmentInspectionWidget::RebuildWidget()
{
	if (!WidgetTree->RootWidget)
	{
		UBorder* Background = WidgetTree->ConstructWidget<UBorder>();
		Background->SetBrushColor(FLinearColor(.02f, .02f, .02f, .98f));
		Background->SetPadding(FMargin(20));
		WidgetTree->RootWidget = Background;
		UVerticalBox* Root = WidgetTree->ConstructWidget<UVerticalBox>();
		Background->AddChild(Root);
		UScrollBox* Scroll = WidgetTree->ConstructWidget<UScrollBox>();
		Root->AddChildToVerticalBox(Scroll)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		Details = WidgetTree->ConstructWidget<UTextBlock>();
		Details->SetAutoWrapText(true);
		Details->SetColorAndOpacity(FSlateColor(FLinearColor::White));
		Scroll->AddChild(Details);
		UButton* Close = WidgetTree->ConstructWidget<UButton>();
		UTextBlock* Caption = WidgetTree->ConstructWidget<UTextBlock>();
		Caption->SetText(FText::FromString(TEXT("Close inspection (E / Escape)")));
		Close->AddChild(Caption); Root->AddChildToVerticalBox(Close);
		Close->OnClicked.AddDynamic(this, &UEquipmentInspectionWidget::CloseInspection);
	}
	return Super::RebuildWidget();
}

bool UEquipmentInspectionWidget::ShowDefinition(const FItemDefinition& Definition, const F_InventoryItem& Example)
{
	if (!Details) { UE_LOG(LogTemp, Error, TEXT("Museum inspection tree is not built.")); return false; }
	TArray<FString> Perks;
	for (EItemPerk Perk : Definition.Pool)
	{ Perks.Add(StaticEnum<EItemPerk>()->GetDisplayNameTextByValue(int32(Perk)).ToString()); }
	const FString Text = FString::Printf(TEXT("%s\n%s\n\nBASE TEMPLATE (before rolls)\nSlot: %s | Family: %s | Unlock tier: %d\nDamage: %.1f | Armour: %.1f\nRange: %.0f | Interval: %.2fs | Energy/shot: %.1f\nMagazine: %d | Pellets: %d\nCompatible perks: %s\n\nCOMMON EXAMPLE AT UNLOCK TIER (fixed seed 0)\n%s\n\nPickup mesh: %s\nIcon: %s\n\nDisplay uses the catalog pickup mesh, fitted to the pedestal. Prototype cubes are not finished equipped art.\nNo pickup, purchase or campaign save mutation occurs in this museum."),
		*Definition.Name.ToString(), *Definition.Id.ToString(),
		*StaticEnum<E_EquipmentSlot>()->GetDisplayNameTextByValue(int32(Definition.Slot)).ToString(),
		*StaticEnum<EItemWeaponFamily>()->GetDisplayNameTextByValue(int32(Definition.Family)).ToString(),
		Definition.UnlockTier, Definition.Damage, Definition.Armour, Definition.Range, Definition.Interval,
		Definition.EnergyCost, Definition.Magazine, Definition.Pellets, *FString::Join(Perks, TEXT(", ")),
		*UItemisationLibrary::DescribeItem(Example).ToString(), *GetPathNameSafe(Definition.Mesh), *GetPathNameSafe(Definition.Icon));
	Details->SetText(FText::FromString(Text));
	return Details->GetText().ToString().Contains(Definition.Id.ToString());
}

void UEquipmentInspectionWidget::CloseInspection()
{
	if (AEquipmentMuseumController* PC = Cast<AEquipmentMuseumController>(GetOwningPlayer())) { PC->CloseInspection(); }
}

void AEquipmentMuseumController::BeginPlay()
{
	Super::BeginPlay();
	ClientMessage(TEXT("Equipment museum: WASD/mouse to fly, Space/Ctrl up/down, E to inspect a pedestal, Escape to close. Display meshes may be prototype art."));
}

void AEquipmentMuseumController::SetupInputComponent()
{
	Super::SetupInputComponent();
	InputComponent->BindKey(EKeys::E, IE_Pressed, this, &AEquipmentMuseumController::InspectAimed);
	InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &AEquipmentMuseumController::CloseInspection);
}

void AEquipmentMuseumController::InspectAimed()
{
	if (Inspection) { CloseInspection(); return; }
	FVector Location; FRotator Rotation; GetPlayerViewPoint(Location, Rotation);
	FHitResult Hit;
	FCollisionQueryParams Query; Query.AddIgnoredActor(GetPawn());
	if (GetWorld()->LineTraceSingleByChannel(Hit, Location, Location + Rotation.Vector() * 650, ECC_Visibility, Query))
	{
		if (const AEquipmentPedestal* Pedestal = Cast<AEquipmentPedestal>(Hit.GetActor())) { Inspect(Pedestal->DefinitionId); return; }
	}
	ClientMessage(TEXT("Aim at a pedestal within 650 units to inspect."));
}

bool AEquipmentMuseumController::Inspect(FName DefinitionId)
{
	AEquipmentMuseumGameMode* Mode = GetWorld()->GetAuthGameMode<AEquipmentMuseumGameMode>();
	const FItemDefinition* Definition = Mode && Mode->Catalog ? Mode->Catalog->Definitions.FindByPredicate(
		[&](const FItemDefinition& Candidate) { return Candidate.Id == DefinitionId; }) : nullptr;
	F_InventoryItem Example; FString Error;
	if (!Definition || !UItemisationLibrary::RollItem(Mode->Catalog, DefinitionId, 0, Definition->UnlockTier, E_Quality::Q_Common, Example, Error))
	{ ClientMessage(TEXT("Cannot inspect item: ") + (Error.IsEmpty() ? TEXT("missing museum definition") : Error)); return false; }
	if (!Inspection)
	{
		Inspection = CreateWidget<UEquipmentInspectionWidget>(this);
		if (!Inspection) { ClientMessage(TEXT("Cannot create museum inspection widget.")); return false; }
		Inspection->AddToViewport();
		Inspection->SetAlignmentInViewport(FVector2D(.5f, .5f));
		int32 Width = 0, Height = 0; GetViewportSize(Width, Height);
		Inspection->SetPositionInViewport(FVector2D(Width * .5f, Height * .5f));
		Inspection->SetDesiredSizeInViewport(FVector2D(FMath::Min(800, Width - 40), FMath::Min(600, Height - 40)));
		bShowMouseCursor = true;
		FInputModeGameAndUI Input; Input.SetHideCursorDuringCapture(false); SetInputMode(Input);
		SetIgnoreMoveInput(true); SetIgnoreLookInput(true);
	}
	if (!Inspection->ShowDefinition(*Definition, Example))
	{ ClientMessage(TEXT("Cannot display museum definition.")); CloseInspection(); return false; }
	return true;
}

void AEquipmentMuseumController::EquipmentMuseumSmoke()
{
#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
	AEquipmentMuseumGameMode* Mode = GetWorld()->GetAuthGameMode<AEquipmentMuseumGameMode>();
	if (!Mode || !Mode->Catalog || Mode->Pedestals.Num() != Mode->Catalog->Definitions.Num())
	{ UE_LOG(LogTemp, Error, TEXT("EquipmentMuseum SMOKE_FAIL incomplete exhibits")); return; }
	TSet<FName> Seen;
	for (const AEquipmentPedestal* Pedestal : Mode->Pedestals)
	{
		if (!Pedestal || Seen.Contains(Pedestal->DefinitionId) || !Inspect(Pedestal->DefinitionId))
		{ UE_LOG(LogTemp, Error, TEXT("EquipmentMuseum SMOKE_FAIL inspection")); CloseInspection(); return; }
		Seen.Add(Pedestal->DefinitionId);
	}
	CloseInspection();
	if (!GetPawn() || !PlayerCameraManager || Mode->Pedestals.IsEmpty())
	{ UE_LOG(LogTemp, Error, TEXT("EquipmentMuseum SMOKE_FAIL no inspection pawn/camera")); return; }
	const FTransform Previous = GetPawn()->GetActorTransform();
	const FRotator View = GetControlRotation();
	bool Aimed = true;
	for (int32 Index : {0, Mode->Pedestals.Num() - 1})
	{
		const FVector Target = Mode->Pedestals[Index]->GetActorLocation();
		const FVector Approach = Target + FVector(-240, 0, 100);
		GetPawn()->SetActorLocation(Approach);
		SetControlRotation((Target - Approach).Rotation());
		PlayerCameraManager->UpdateCamera(0);
		InspectAimed(); Aimed &= Inspection != nullptr;
		CloseInspection();
	}
	GetPawn()->SetActorTransform(Previous); SetControlRotation(View);
	if (!Aimed) { UE_LOG(LogTemp, Error, TEXT("EquipmentMuseum SMOKE_FAIL aimed pedestal interaction")); return; }
	UE_LOG(LogTemp, Display, TEXT("EquipmentMuseum INSPECTIONS_PASS count=%d aimed_first_and_last"), Seen.Num());
#endif
}

void AEquipmentMuseumController::CloseInspection()
{
	if (!Inspection) { return; }
	Inspection->RemoveFromParent(); Inspection = nullptr;
	bShowMouseCursor = false; SetInputMode(FInputModeGameOnly());
	ResetIgnoreMoveInput(); ResetIgnoreLookInput();
}

AEquipmentMuseumGameMode::AEquipmentMuseumGameMode()
{
	DefaultPawnClass = AEquipmentMuseumPawn::StaticClass();
	PlayerControllerClass = AEquipmentMuseumController::StaticClass();
}

void AEquipmentMuseumGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);
	if (GetNetMode() != NM_Standalone) { ErrorMessage = TEXT("Equipment museum is standalone-only."); return; }
	FString CatalogPath;
	if (FParse::Value(FCommandLine::Get(), TEXT("MuseumCatalog="), CatalogPath))
	{
		Catalog = LoadObject<UItemCatalog>(nullptr, *CatalogPath);
		if (!Catalog) { ErrorMessage = TEXT("Cannot load MuseumCatalog: ") + CatalogPath; UE_LOG(LogTemp, Error, TEXT("%s"), *ErrorMessage); }
	}
}

bool AEquipmentMuseumGameMode::BuildExhibits()
{
	if (!Pedestals.IsEmpty()) { LastError = TEXT("Museum is already built."); return false; }
	if (!Catalog) { Catalog = UItemCatalog::CreateDefault(this); }
	if (!Catalog->Validate(LastError)) { return false; }
	TArray<FItemDefinition> Sorted = Catalog->Definitions;
	Sorted.Sort([](const FItemDefinition& A, const FItemDefinition& B) { return A.Id.LexicalLess(B.Id); });
	FActorSpawnParameters Parameters; Parameters.Owner = this;
	Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	for (int32 Index = 0; Index < Sorted.Num(); ++Index)
	{
		AEquipmentPedestal* Pedestal = GetWorld()->SpawnActor<AEquipmentPedestal>(FVector(300 + (Index % 22) * 260, (Index / 22) * 260, 40), FRotator::ZeroRotator, Parameters);
		if (!Pedestal)
		{
			for (AEquipmentPedestal* Existing : Pedestals) { Existing->Destroy(); }
			Pedestals.Reset(); LastError = TEXT("Cannot spawn complete museum exhibits."); return false;
		}
		Pedestal->Configure(Sorted[Index]); Pedestals.Add(Pedestal);
	}
	return true;
}

void AEquipmentMuseumGameMode::StartPlay()
{
	Super::StartPlay();
	if (!BuildExhibits()) { UE_LOG(LogTemp, Error, TEXT("Equipment museum: %s"), *LastError); return; }
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	AStaticMeshActor* Floor = GetWorld()->SpawnActor<AStaticMeshActor>(FVector(3000, 1700, -20), FRotator::ZeroRotator);
	if (!Floor || !Cube) { LastError = TEXT("Cannot create museum floor."); UE_LOG(LogTemp, Error, TEXT("%s"), *LastError); return; }
	Floor->SetOwner(this); MuseumActors.Add(Floor);
	Floor->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
	Floor->GetStaticMeshComponent()->SetStaticMesh(Cube);
	Floor->SetActorScale3D(FVector(65, FMath::Max(45, (Pedestals.Num() + 21) / 22 * 3), .4));
	UE_LOG(LogTemp, Display, TEXT("EquipmentMuseum READY definitions=%d fingerprint=%s"), Pedestals.Num(), *Catalog->Fingerprint());
}
