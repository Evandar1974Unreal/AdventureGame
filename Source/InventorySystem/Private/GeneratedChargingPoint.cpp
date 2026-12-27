#include "GeneratedChargingPoint.h"
#include "GeneratedCampaign.h"
#include "GeneratedLevel.h"
#include "BaseInventoryComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "InputCoreTypes.h"
#include "UObject/ConstructorHelpers.h"

AGeneratedChargingPoint::AGeneratedChargingPoint()
{
	PrimaryActorTick.bCanEverTick = true;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	StaticMesh->SetStaticMesh(Cube.Object);
	StaticMesh->SetCollisionProfileName(TEXT("BlockAll"));
	Socket = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ChargingSocket"));
	Socket->SetupAttachment(Root);
	Socket->SetStaticMesh(Cube.Object);
	Socket->SetCollisionProfileName(TEXT("BlockAll"));
	Label = CreateDefaultSubobject<UTextRenderComponent>(TEXT("SocketLabel"));
	Label->SetupAttachment(Root);
	Label->SetText(FText::FromString(TEXT("o o")));
	Label->SetTextRenderColor(FColor::Cyan);
	Label->SetHorizontalAlignment(EHTA_Center);
	Label->SetWorldSize(14);
	Configure(EChargingPointKind::Console, nullptr, 0, 0);
}

void AGeneratedChargingPoint::Configure(EChargingPointKind InKind, AGeneratedLevel* InLevel, int32 RoomId, int32 Flags)
{
	Kind = InKind; Level = InLevel; StableId = RoomId; RequiredFlags = Flags;
	const bool Console = Kind == EChargingPointKind::Console;
	ActorName = Console ? TEXT("Charging console") : TEXT("Wall charging socket");
	Action = FText::FromString(TEXT("Connect / disconnect (Shift: selected portable battery)"));
	StaticMesh->SetRelativeScale3D(Console ? FVector(.5, .6, 1.2) : FVector(.12, .4, .4));
	Socket->SetRelativeScale3D(FVector(.08, .28, .28));
	Socket->SetRelativeLocation(Console ? FVector(29, 0, 25) : FVector(10, 0, 0));
	Label->SetRelativeLocation(Socket->GetRelativeLocation() + FVector(5, 0, -5));
}

bool AGeneratedChargingPoint::Placement(const FLevelLayout& Layout, const FLevelRoom& Room, EChargingPointKind InKind, FTransform& Transform)
{
	const FIntPoint Faces[] = {FIntPoint(1, 0), FIntPoint(0, 1), FIntPoint(-1, 0), FIntPoint(0, -1)};
	for (const FIntPoint Face : Faces)
	{
		const FVector Out(Face.X, Face.Y, 0), Side(-Face.Y, Face.X, 0);
		const double Radius = Face.X ? Room.HalfSize.X : Room.HalfSize.Y;
		const double HalfWidth = Face.X ? Room.HalfSize.Y : Room.HalfSize.X;
		if (Radius < 200 || HalfWidth < 200) { continue; }
		for (int32 Sign : {1, -1})
		{
			const double Along = Sign * (HalfWidth - 60);
			bool Opening = false;
			for (const FLevelLink& Link : Layout.Links)
			{
				if (Link.A != Room.Id && Link.B != Room.Id) { continue; }
				const FVector Port(Link.A == Room.Id ? Link.Start : Link.End);
				const FVector Offset = Port - FVector(Room.Center);
				if (FMath::IsNearlyEqual(FVector::DotProduct(Offset, Out), Radius, 1.0) &&
					FMath::Abs(FVector::DotProduct(Offset, Side) - Along) < 240) { Opening = true; break; }
			}
			if (Opening) { continue; }
			const bool Console = InKind == EChargingPointKind::Console;
			const FVector Position = FVector(Room.Center) + Out * (Radius - (Console ? 26 : 7)) + Side * Along + FVector(0, 0, Console ? 60 : 22);
			Transform = FTransform((-Out).Rotation(), Position); return true;
		}
	}
	return false;
}

bool AGeneratedChargingPoint::InReach(const AGeneratedCampaignPlayer& Player) const
{
	if (FVector::DistSquared(Player.GetActorLocation(), Socket->GetComponentLocation()) > FMath::Square(250.f)) { return false; }
	FHitResult Hit;
	FCollisionQueryParams Query(SCENE_QUERY_STAT(ChargingReach), false, &Player);
	return !GetWorld()->LineTraceSingleByChannel(Hit, Player.GetActorLocation(), Socket->GetComponentLocation(), ECC_Visibility, Query) || Hit.GetActor() == this;
}

bool AGeneratedChargingPoint::Connect(AGeneratedCampaignController* Controller, int32 BagIndex)
{
	if (!Controller) { UE_LOG(LogTemp, Warning, TEXT("Charging point requires a campaign controller.")); return false; }
	auto Fail = [&](const TCHAR* Reason) { Controller->Message(Reason); return false; };
	AGeneratedCampaignPlayer* Player = Cast<AGeneratedCampaignPlayer>(Controller->GetPawn());
	if (!HasAuthority() || GetNetMode() != NM_Standalone || !Player || Player->Health <= 0 || !Player->Items->PhysicalPower)
	{ return Fail(TEXT("Charging requires a living standalone campaign droid.")); }
	if (!IsValid(Level) || (Level->ProgressFlags & RequiredFlags) != RequiredFlags || !InReach(*Player))
	{ return Fail(TEXT("Charging socket is unreachable or its circuit is locked.")); }
	if (const AGeneratedCampaignGameMode* Mode = GetWorld()->GetAuthGameMode<AGeneratedCampaignGameMode>(); Mode && Mode->IsLoading())
	{ return Fail(TEXT("Wait for campaign readiness before connecting.")); }
	if (Droid.IsValid())
	{
		if (Droid.Get() == Player) { Disconnect(TEXT("Charging disconnected.")); return true; }
		return Fail(TEXT("This charging point is already connected to another droid."));
	}
	if (Player->ChargingPoint.IsValid()) { return Fail(TEXT("Disconnect the current charging point first.")); }
	const F_InventoryItem* Battery = BagIndex == INDEX_NONE ?
		(Player->Items->PowerEquipment.Num() == 2 ? &Player->Items->PowerEquipment[0] : nullptr) :
		(Player->Bag->Inventory.IsValidIndex(BagIndex) ? &Player->Bag->Inventory[BagIndex] : nullptr);
	FString Error;
	if (!Battery || UItemisationLibrary::PowerKind(*Battery) != (BagIndex == INDEX_NONE ? 0 : 2) ||
		!UItemisationLibrary::ValidateItem(*Battery, *UItemCatalog::CreateDefault(this), Error))
	{ Controller->Message(Error.IsEmpty() ? TEXT("Install an internal battery or select a portable battery for Shift+E.") : Error); return false; }
	if (Battery->Instance.StoredEnergy >= UItemisationLibrary::PowerCapacity(*Battery)) { return Fail(TEXT("Battery is already full.")); }
	Droid = Player; User = Controller; TargetIndex = BagIndex; TargetIdentity = Battery->Instance.Identity;
	Player->ChargingPoint = this;
	Controller->Message(FString::Printf(TEXT("%s connected: %.0f energy/s. Stay nearby; E disconnects."), *ActorName.ToString(), Rate()));
	return true;
}

bool AGeneratedChargingPoint::OnActorUsed_Implementation(APlayerController* Controller)
{
	AGeneratedCampaignController* Campaign = Cast<AGeneratedCampaignController>(Controller);
	const AGeneratedCampaignPlayer* Player = Campaign ? Cast<AGeneratedCampaignPlayer>(Campaign->GetPawn()) : nullptr;
	const bool Portable = Campaign && (Campaign->IsInputKeyDown(EKeys::LeftShift) || Campaign->IsInputKeyDown(EKeys::RightShift));
	return Connect(Campaign, Portable && Player ? Player->SelectedItem : INDEX_NONE);
}

void AGeneratedChargingPoint::Disconnect(const FString& Reason)
{
	if (Droid.IsValid() && Droid->ChargingPoint.Get() == this) { Droid->ChargingPoint.Reset(); }
	if (User.IsValid()) { User->Message(Reason); }
	Droid.Reset(); User.Reset(); TargetIndex = INDEX_NONE; TargetIdentity.Invalidate();
}

void AGeneratedChargingPoint::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!HasAuthority()) { return; }
	if (!Droid.IsValid()) { if (User.IsValid()) { Disconnect(TEXT("Charging stopped: droid unavailable.")); } return; }
	if (!FMath::IsFinite(DeltaSeconds) || DeltaSeconds < 0) { Disconnect(TEXT("Invalid charging duration; disconnected.")); return; }
	if (DeltaSeconds == 0) { return; }
	AGeneratedCampaignPlayer* Player = Droid.Get();
	if (!User.IsValid() || User->GetPawn() != Player || Player->Health <= 0 || !IsValid(Level) ||
		(Level->ProgressFlags & RequiredFlags) != RequiredFlags || !InReach(*Player))
	{ Disconnect(TEXT("Charging stopped: droid moved away, control changed or circuit unavailable.")); return; }
	const F_InventoryItem* Battery = TargetIndex == INDEX_NONE ?
		(Player->Items->PowerEquipment.Num() == 2 ? &Player->Items->PowerEquipment[0] : nullptr) :
		(Player->Bag->Inventory.IsValidIndex(TargetIndex) ? &Player->Bag->Inventory[TargetIndex] : nullptr);
	if (!Battery || Battery->Instance.Identity != TargetIdentity) { Disconnect(TEXT("Charging stopped: the connected battery changed.")); return; }
	float Transferred = 0;
	if (!Player->Items->ChargeFromMains(Player->Bag, TargetIndex, Rate() * DeltaSeconds, Transferred))
	{ Disconnect(Player->Items->LastError); return; }
	const float Charge = TargetIndex == INDEX_NONE ? Player->Items->Energy : Player->Bag->Inventory[TargetIndex].Instance.StoredEnergy;
	if (Charge >= UItemisationLibrary::PowerCapacity(*Battery)) { Disconnect(TEXT("Battery fully charged; disconnected.")); }
}

void AGeneratedChargingPoint::EndPlay(const EEndPlayReason::Type Reason)
{
	Disconnect(TEXT("Charging point removed; disconnected."));
	Super::EndPlay(Reason);
}
