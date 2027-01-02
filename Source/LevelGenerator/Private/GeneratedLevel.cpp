#include "GeneratedLevel.h"
#include "LevelMechanism.h"
#include "LevelNavigation.h"
#include "NavigationSystem.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "UObject/ConstructorHelpers.h"

AGeneratedLevel::AGeneratedLevel()
{
	PrimaryActorTick.bCanEverTick = false;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	Structure = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Structure"));
	Structure->SetupAttachment(RootComponent);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	Structure->SetStaticMesh(Cube.Object);
	Structure->SetCollisionProfileName(TEXT("BlockAll"));
}

void AGeneratedLevel::Box(const FVector& Center, const FVector& Size, const FRotator& Rotation)
{
	Structure->AddInstance(FTransform(Rotation, Center, Size / 100.0));
}

FVector AGeneratedLevel::PlacementLocation(const FLevelPlacement& Placement) const
{
	return GetActorTransform().TransformPosition(FVector(Layout.Rooms[Placement.Room].Center + Placement.Offset));
}

bool AGeneratedLevel::ContainsUprightCapsule(int32 RoomIndex, const FVector& WorldCenter, double Radius, double HalfHeight) const
{
	if (!Layout.Rooms.IsValidIndex(RoomIndex) || WorldCenter.ContainsNaN() || !FMath::IsFinite(Radius) ||
		!FMath::IsFinite(HalfHeight) || Radius <= 0 || HalfHeight < Radius ||
		!GetActorRotation().IsNearlyZero() || !GetActorScale3D().Equals(FVector::OneVector)) { return false; }
	const FLevelRoom& Room = Layout.Rooms[RoomIndex];
	const FVector Local = GetActorTransform().InverseTransformPosition(WorldCenter) - FVector(Room.Center);
	return !Local.ContainsNaN() && FMath::Abs(Local.X) + Radius <= Room.HalfSize.X && FMath::Abs(Local.Y) + Radius <= Room.HalfSize.Y &&
		Local.Z - HalfHeight >= 0 && Local.Z + HalfHeight <= 300;
}

void AGeneratedLevel::Passage(const FLevelLink& Link)
{
	const FVector A(Link.Start), B(Link.End);
	const FVector Delta = B - A;
	const FVector Direction = FVector(Delta.X, Delta.Y, 0).GetSafeNormal();
	const FVector Side(-Direction.Y, Direction.X, 0);
	const FRotator Rotation(0, Direction.Rotation().Yaw, 0);
	const double Length = FVector(Delta.X, Delta.Y, 0).Length();
	const int32 Segments = Link.Kind == ELevelConnection::Stairs ? 16 : 1;
	if (Link.Kind == ELevelConnection::Lift)
	{
		const FVector Middle = (A + B) * 0.5;
		const double Walk = (Length - 400) * 0.5;
		Box(A + Direction * (Walk * 0.5) - FVector(0, 0, 10), FVector(Walk, 400, 20), Rotation);
		Box(B - Direction * (Walk * 0.5) - FVector(0, 0, 10), FVector(Walk, 400, 20), Rotation);
		const FVector Base(Middle.X, Middle.Y, A.Z - 10);
		FActorSpawnParameters Parameters;
		Parameters.Owner = this;
		Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		ALevelMechanism* Lift = bGeometryOnly ? nullptr : GetWorld()->SpawnActor<ALevelMechanism>(GetActorTransform().TransformPosition(Base), Rotation, Parameters);
		if (Lift)
		{
			Lift->bLift = true; Lift->StableId = Link.Id; Lift->RequiredFlags = Link.RequiredFlags;
			Lift->SetActorScale3D(FVector(3.8, 3.8, 0.2)); Lift->Bottom = Lift->GetActorLocation();
			Lift->Top = GetActorTransform().TransformPosition(Base + FVector(0, 0, B.Z - A.Z));
			Mechanisms.Add(Lift);
			ALevelLiftLink* NavLink = GetWorld()->SpawnActor<ALevelLiftLink>(Lift->Bottom, FRotator::ZeroRotator, Parameters);
			if (NavLink)
			{
				NavLink->Configure(Lift, GetActorTransform().TransformPosition(A + Direction * (Walk - 100)),
					GetActorTransform().TransformPosition(B - Direction * (Walk - 100)));
				GameplayActors.Add(NavLink);
			}
		}
		// Full shaft walls leave both landings open; the platform supplies the only shaft floor.
		Box(Middle + Side * 210 + FVector(0, 0, 150), FVector(Length, 20, 300 + FMath::Abs(Delta.Z)), Rotation);
		Box(Middle - Side * 210 + FVector(0, 0, 150), FVector(Length, 20, 300 + FMath::Abs(Delta.Z)), Rotation);
		Box(FVector(Middle.X, Middle.Y, FMath::Max(A.Z, B.Z) + 310), FVector(Length, 440, 20), Rotation);
		return;
	}
	for (int32 I = 0; I < Segments; ++I)
	{
		const double T = (I + 0.5) / Segments;
		FVector Center = A + Direction * (Length * T);
		Center.Z = A.Z + Delta.Z * double(I + 1) / Segments;
		Box(Center - FVector(0, 0, 10), FVector(Length / Segments, 400, 20), Rotation);
		Box(Center + Side * 210 + FVector(0, 0, 150), FVector(Length / Segments, 20, 300), Rotation);
		Box(Center - Side * 210 + FVector(0, 0, 150), FVector(Length / Segments, 20, 300), Rotation);
		Box(Center + FVector(0, 0, 310), FVector(Length / Segments, 440, 20), Rotation);
	}
	if (Link.RequiredFlags != 0 && !bGeometryOnly)
	{
		FActorSpawnParameters Parameters;
		Parameters.Owner = this;
		Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		ALevelMechanism* Door = GetWorld()->SpawnActor<ALevelMechanism>(GetActorTransform().TransformPosition(A + Direction * 60 + FVector(0, 0, 120)), Rotation, Parameters);
		if (Door)
		{
			Door->StableId = Link.Id; Door->RequiredFlags = Link.RequiredFlags;
			Door->SetActorScale3D(FVector(0.2, 4, 2.4)); Door->Bottom = Door->GetActorLocation();
			Mechanisms.Add(Door);
		}
	}
}

bool AGeneratedLevel::Build(const FLevelLayout& InLayout, const ULevelModuleCatalog& Catalog, FString& Error, bool GeometryOnly)
{
	if (bReady || !FLevelArchitect::Validate(InLayout, Error) || !Catalog.Validate(Error)) { return false; }
	bGeometryOnly = GeometryOnly;
	if (!GetActorRotation().IsNearlyZero() || !GetActorScale3D().Equals(FVector::OneVector))
	{
		Error = TEXT("Generated level origin must have identity rotation and scale.");
		return false;
	}
	if (InLayout.Recipe.CatalogHash != Catalog.Fingerprint() || !Structure->GetStaticMesh())
	{
		Error = TEXT("Catalog fingerprint mismatch or missing structural mesh.");
		return false;
	}
	Layout = InLayout;
	for (const FLevelRoom& Room : Layout.Rooms)
	{
		const FLevelModule* Module = Catalog.Modules.FindByPredicate([&Room](const FLevelModule& M) { return M.Id == Room.Module; });
		if (!Module) { Error = TEXT("Layout references an unknown module."); return false; }
		const FVector Center(Room.Center);
		Box(Center - FVector(0, 0, 10), FVector(Room.HalfSize.X * 2, Room.HalfSize.Y * 2, 20));
		Box(Center + FVector(0, 0, 310), FVector(Room.HalfSize.X * 2 + 40, Room.HalfSize.Y * 2 + 40, 20));
		const FIntPoint Directions[] = { FIntPoint(1, 0), FIntPoint(0, 1), FIntPoint(-1, 0), FIntPoint(0, -1) };
		for (const FIntPoint D : Directions)
		{
			const FVector Direction(D.X, D.Y, 0), Side(-D.Y, D.X, 0);
			const int32 Radius = D.X ? Room.HalfSize.X : Room.HalfSize.Y;
			const int32 HalfWidth = D.X ? Room.HalfSize.Y : Room.HalfSize.X;
			const FVector Wall = Center + Direction * (Radius + 10);
			const FRotator Rotation(0, Direction.Rotation().Yaw, 0);
			bool Connected = false;
			double Opening = 0;
			const FLevelSocket* Socket = Room.Sockets.FindByPredicate([D](const FLevelSocket& S) { return S.Direction == D; });
			for (const FLevelLink& Link : Layout.Links)
			{
				if (Link.A != Room.Id && Link.B != Room.Id) { continue; }
				const FIntVector Port = Link.A == Room.Id ? Link.Start : Link.End;
				if (Socket && Port == Room.Center + FIntVector(Socket->Offset.X, Socket->Offset.Y, 0))
				{
					Connected = true;
					Opening = FVector::DotProduct(FVector(Port - Room.Center), Side);
				}
			}
			if (!Connected) { Box(Wall + FVector(0, 0, 150), FVector(20, HalfWidth * 2, 300), Rotation); }
			else
			{
				const double PositiveWidth = HalfWidth - Opening - 200;
				const double NegativeWidth = HalfWidth + Opening - 200;
				Box(Wall + Side * (Opening + 200 + PositiveWidth * 0.5) + FVector(0, 0, 150), FVector(20, PositiveWidth, 300), Rotation);
				Box(Wall + Side * (Opening - 200 - NegativeWidth * 0.5) + FVector(0, 0, 150), FVector(20, NegativeWidth, 300), Rotation);
				Box(Wall + Side * Opening + FVector(0, 0, 280), FVector(20, 400, 40), Rotation);
			}
		}
		for (int32 I = 0; I < Module->DetailMeshes.Num(); ++I)
		{
			UStaticMesh* Mesh = Module->DetailMeshes[I].LoadSynchronous();
			if (!Mesh) { Error = FString::Printf(TEXT("Missing mesh %s."), *Module->DetailMeshes[I].ToString()); return false; }
			const TObjectPtr<UInstancedStaticMeshComponent>* Existing = Details.FindByPredicate([Mesh](const TObjectPtr<UInstancedStaticMeshComponent>& C) { return C->GetStaticMesh() == Mesh; });
			UInstancedStaticMeshComponent* Component = Existing ? Existing->Get() : nullptr;
			if (!Component)
			{
				Component = NewObject<UInstancedStaticMeshComponent>(this);
				Component->SetupAttachment(RootComponent);
				Component->SetStaticMesh(Mesh);
				Component->SetCollisionProfileName(TEXT("NoCollision"));
				Component->RegisterComponent();
				Details.Add(Component);
			}
			Component->AddInstance(Module->DetailTransforms[I] * FTransform(FRotator(0, Room.QuarterTurns * 90, 0), Center));
		}
	}
	for (const FLevelLink& Link : Layout.Links) { Passage(Link); }
	Structure->UpdateBounds();
	Structure->MarkRenderTransformDirty();
	for (UInstancedStaticMeshComponent* Detail : Details) { Detail->UpdateBounds(); Detail->MarkRenderTransformDirty(); }
	if (Structure->Bounds.BoxExtent.IsNearlyZero()) { Error = TEXT("Generated structural bounds are empty."); return false; }
	if (bGeometryOnly) { bReady = true; return true; }
	FNavigationSystem::UpdateComponentData(*Structure);
	const int32 Expected = Layout.Links.FilterByPredicate([](const FLevelLink& L) { return L.Kind == ELevelConnection::Lift || L.RequiredFlags != 0; }).Num();
	if (Mechanisms.Num() != Expected) { Error = TEXT("Failed to spawn a door/lift."); return false; }
	if (UNavigationSystemV1* Navigation = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld()))
	{
		if (GetWorld()->IsGameWorld() && !Navigation->IsA<ULevelNavigationSystem>())
		{
			Error = TEXT("Generated gameplay requires LevelNavigationSystem in World Settings.");
			return false;
		}
		FActorSpawnParameters Parameters;
		Parameters.Owner = this;
		NavigationBounds = GetWorld()->SpawnActor<ALevelNavigationBounds>(Parameters);
		if (!NavigationBounds) { Error = TEXT("Failed to spawn navigation bounds."); return false; }
		NavigationBounds->Area = GetComponentsBoundingBox(true).ExpandBy(100);
		Navigation->OnNavigationBoundsUpdated(NavigationBounds);
		if (GetWorld()->IsGameWorld() && !Navigation->GetDefaultNavDataInstance(FNavigationSystem::DontCreate))
		{
			Parameters.Owner = nullptr;
			NavigationData = GetWorld()->SpawnActor<ALevelNavigationData>(Parameters);
			if (!NavigationData || Navigation->GetSupportedAgents().IsEmpty()) { Error = TEXT("Cannot create generated navigation data/agent."); return false; }
			NavigationData->SetConfig(Navigation->GetSupportedAgents()[0]);
		}
	}
	else { Error = TEXT("Generated gameplay requires a navigation-enabled world."); return false; }
	bReady = true;
	return true;
}

void AGeneratedLevel::EndPlay(const EEndPlayReason::Type Reason)
{
	if (IsValid(NavigationBounds)) { NavigationBounds->Destroy(); }
	for (AActor* Actor : GameplayActors) { if (IsValid(Actor)) { Actor->Destroy(); } }
	for (ALevelMechanism* Actor : Mechanisms) { if (IsValid(Actor)) { Actor->Destroy(); } }
	Super::EndPlay(Reason);
}
