#include "GeneratedChargingPoint.h"
#include "GeneratedCampaign.h"
#include "GeneratedLevel.h"
#include "BaseInventoryComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/WorldSettings.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FChargingPointTest, "Adventure.DroidPower.ChargingPoints",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FChargingPointTest::RunTest(const FString& Parameters)
{
	UWorld::InitializationValues Settings; Settings.CreateNavigation(false);
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr, true, ERHIFeatureLevel::Num, &Settings);
	GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
	World->InitializeActorsForPlay(FURL()); World->BeginPlay();
	World->GetWorldSettings()->NotifyBeginPlay(); World->GetWorldSettings()->NotifyMatchStarted();
	ON_SCOPE_EXIT { World->DestroyWorld(false); GEngine->DestroyWorldContext(World); };
	FActorSpawnParameters Spawn; Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AGeneratedCampaignController* PC = World->SpawnActor<AGeneratedCampaignController>();
	AGeneratedCampaignPlayer* Pawn = World->SpawnActor<AGeneratedCampaignPlayer>(FVector(0, 0, 90), FRotator::ZeroRotator, Spawn);
	PC->SetAsLocalPlayerController(); PC->Possess(Pawn);
	AGeneratedLevel* Level = World->SpawnActor<AGeneratedLevel>();
	AGeneratedChargingPoint* Console = World->SpawnActor<AGeneratedChargingPoint>(FVector(150, 0, 60), FRotator::ZeroRotator, Spawn);
	AGeneratedChargingPoint* Wall = World->SpawnActor<AGeneratedChargingPoint>(FVector(0, 150, 22), FRotator::ZeroRotator, Spawn);
	Console->Configure(EChargingPointKind::Console, Level, 0, 0);
	Wall->Configure(EChargingPointKind::WallSocket, Level, 1, 4);
	FString Error;
	UItemCatalog* Catalog = UItemCatalog::CreateDefault(GetTransientPackage());
	if (!TestTrue(TEXT("Install physical stores"), Pawn->Items->InitializePower(123, 10, false))) { return false; }
	TestEqual(TEXT("Console output"), Console->Rate(), 20.f);
	TestEqual(TEXT("Wall socket output"), Wall->Rate(), 5.f);
	TestTrue(TEXT("Socket has visible separate socket face"), Console->Socket->GetStaticMesh() != nullptr && Wall->Socket->GetStaticMesh() != nullptr);
	TestFalse(TEXT("Locked room circuit rejects charging"), Wall->Connect(PC));
	AGeneratedLevelControl* Obstacle = World->SpawnActor<AGeneratedLevelControl>(FVector(80, 0, 90), FRotator::ZeroRotator, Spawn);
	TestFalse(TEXT("Obstruction prevents socket connection"), Console->Connect(PC)); Obstacle->Destroy();
	TestTrue(TEXT("Reflected console interaction connects"), IUsableInterface::Execute_OnActorUsed(Console, PC));
	TestTrue(TEXT("Droid owns one transient connector"), Pawn->ChargingPoint.Get() == Console);
	Pawn->Items->PowerEquipment[1].Instance.StoredFuel = 10;
	Pawn->Items->TickComponent(1, LEVELTICK_All, nullptr);
	TestEqual(TEXT("Mains takes priority without burning fuel"), Pawn->Items->PowerEquipment[1].Instance.StoredFuel, 10.f);
	TestEqual(TEXT("Generator cannot double charge connected internal store"), Pawn->Items->Energy, 10.f);
	Console->Tick(1);
	TestEqual(TEXT("Console supplies exactly twenty energy"), Pawn->Items->Energy, 30.f);
	TestEqual(TEXT("Mains retains generator fuel"), Pawn->Items->PowerEquipment[1].Instance.StoredFuel, 10.f);
	Pawn->Items->PowerEquipment[1].Instance.StoredFuel = 0;
	TestEqual(TEXT("Mains mirrors physical battery"), Pawn->Items->PowerEquipment[0].Instance.StoredEnergy, 30.f);
	Level->ProgressFlags = 4;
	TestFalse(TEXT("Second point cannot connect to same droid"), Wall->Connect(PC));
	TestTrue(TEXT("Use again disconnects console"), IUsableInterface::Execute_OnActorUsed(Console, PC));
	TestFalse(TEXT("Droid connector cleared"), Pawn->ChargingPoint.IsValid());
	TestTrue(TEXT("Wall socket connects after power gate"), Wall->Connect(PC)); Wall->Tick(1);
	TestEqual(TEXT("Wall supplies exactly five energy"), Pawn->Items->Energy, 35.f);
	Pawn->SetActorLocation(FVector(1000, 0, 90)); Wall->Tick(1);
	TestFalse(TEXT("Moving away disconnects"), Pawn->ChargingPoint.IsValid());
	TestEqual(TEXT("No charging outside range"), Pawn->Items->Energy, 35.f);
	Pawn->SetActorLocation(FVector(0, 0, 90));
	F_InventoryItem Portable;
	TestTrue(TEXT("Roll portable charge target"), UItemisationLibrary::RollItem(Catalog, TEXT("Power.ExternalBattery.0"), 999, 1, E_Quality::Q_Common, Portable, Error));
	Portable.Instance.StoredEnergy = 92; Pawn->Bag->SetInventoryItem(0, Portable);
	TestTrue(TEXT("Connect selected portable battery"), Console->Connect(PC, 0));
	Pawn->Items->PowerEquipment[1].Instance.StoredFuel = 10;
	Pawn->Items->TickComponent(1, LEVELTICK_All, nullptr);
	TestEqual(TEXT("Portable mains leaves internal generator available"), Pawn->Items->Energy, 40.f);
	TestEqual(TEXT("Portable mains generation spends only internal fuel"), Pawn->Items->PowerEquipment[1].Instance.StoredFuel, 5.f);
	Pawn->Items->Energy = 35; Pawn->Items->PowerEquipment[1].Instance.StoredFuel = 0; Pawn->Items->SyncPower();
	Console->Tick(1);
	TestEqual(TEXT("External charge clamps to capacity"), Pawn->Bag->Inventory[0].Instance.StoredEnergy, 100.f);
	TestEqual(TEXT("Portable charging never drains internal battery"), Pawn->Items->Energy, 35.f);
	TestEqual(TEXT("Portable identity retained"), Pawn->Bag->Inventory[0].Instance.Identity, Portable.Instance.Identity);
	TestFalse(TEXT("Full portable automatically disconnects"), Pawn->ChargingPoint.IsValid());
	TestFalse(TEXT("Full portable cannot reconnect"), Console->Connect(PC, 0));
	Portable.Instance.StoredEnergy = 1; Pawn->Bag->SetInventoryItem(0, Portable);
	TestTrue(TEXT("Reconnect discharged portable"), Console->Connect(PC, 0)); Pawn->Bag->ClearInventoryItem(0); Console->Tick(1);
	TestFalse(TEXT("Removed exact target disconnects without charging another store"), Pawn->ChargingPoint.IsValid());
	TestEqual(TEXT("Target removal keeps internal energy"), Pawn->Items->Energy, 35.f);
	TestTrue(TEXT("Reconnect before droid death"), Console->Connect(PC)); Pawn->Health = 0; Console->Tick(1);
	TestFalse(TEXT("Droid death disconnects"), Pawn->ChargingPoint.IsValid()); Pawn->Health = 100;
	TestTrue(TEXT("Reconnect internal battery"), Console->Connect(PC)); PC->UnPossess(); Console->Tick(1);
	TestFalse(TEXT("Possession change disconnects"), Pawn->ChargingPoint.IsValid()); PC->Possess(Pawn);
	Pawn->Items->Energy = 99; Pawn->Items->SyncPower();
	TestTrue(TEXT("Top off internal battery"), Console->Connect(PC)); Console->Tick(1);
	TestEqual(TEXT("Internal capacity enforced"), Pawn->Items->Energy, 100.f);
	TestFalse(TEXT("Full internal automatically disconnects"), Pawn->ChargingPoint.IsValid());
	float Transferred = 123;
	TestFalse(TEXT("Negative charging request rejected"), Pawn->Items->ChargeFromMains(Pawn->Bag, INDEX_NONE, -1, Transferred));
	TestEqual(TEXT("Rejected charge reports zero transferred"), Transferred, 0.f);

	F_InventoryItem Processor, Sensor;
	TestTrue(TEXT("Roll processor module"), UItemisationLibrary::RollItem(Catalog, TEXT("Internal.0"), 1, 1, E_Quality::Q_Common, Processor, Error));
	TestTrue(TEXT("Roll sensor plugin"), UItemisationLibrary::RollItem(Catalog, TEXT("Internal.3"), 2, 1, E_Quality::Q_Common, Sensor, Error));
	Pawn->Items->Equipment[22] = Processor; Pawn->Items->Equipment[25] = Sensor;
	TestEqual(TEXT("Two plugins have explicit action cost"), Pawn->Items->ModuleActionCost(), 1.f);
	TestTrue(TEXT("Powered sensor action"), Pawn->Items->ScanPower());
	TestEqual(TEXT("Sensor and plugins consume three energy"), Pawn->Items->Energy, 97.f);
	Pawn->Items->Energy = 2; Pawn->Items->SyncPower();
	TestFalse(TEXT("Sensor refuses insufficient plugin power"), Pawn->Items->ScanPower());
	TestEqual(TEXT("Failed sensor action consumes nothing"), Pawn->Items->Energy, 2.f);
	Pawn->Items->Energy = 10; Pawn->Items->ConsumeMovementPower(1000);
	TestTrue(TEXT("Modules consume power during movement, not idle"), FMath::IsNearlyEqual(Pawn->Items->Energy, 8.8f));
	Pawn->Items->PhysicalPower = false; Pawn->Items->Energy = 0;
	TestTrue(TEXT("Legacy sensor retains unpowered behavior"), Pawn->Items->ScanPower());
	for (int32 Model = 0; Model < 4; ++Model)
	{
		F_InventoryItem Plant;
		TestTrue(TEXT("Roll plant type"), UItemisationLibrary::RollItem(Catalog, FName(*FString::Printf(TEXT("Power.Generator.%d"), Model)), 10 + Model, 1 + 8 * Model, E_Quality::Q_Common, Plant, Error));
		TestFalse(TEXT("Plant has named type"), UItemisationLibrary::PowerPlantType(Plant).IsEmpty());
		TestEqual(TEXT("Plant output ladder"), UItemisationLibrary::GeneratorRate(Plant), float(5 + Model * 5));
		TestTrue(TEXT("Plant tooltip explains type"), UItemisationLibrary::DescribeItem(Plant).ToString().Contains(UItemisationLibrary::PowerPlantType(Plant).ToString()));
	}

	ULevelModuleCatalog* Modules = ULevelModuleCatalog::CreatePrototype(GetTransientPackage());
	TArray<FLevelLayout> Approved;
	if (!TestTrue(TEXT("Approve generation for charger placement"), FLevelArchitect::ApproveMission(1, FLevelSettings(), *Modules, Approved, Error))) { AddError(Error); return false; }
	for (const FLevelLayout& Layout : Approved)
	{
		const FString OriginalHash = Layout.Hash;
		for (const FLevelRoom& Room : Layout.Rooms)
		{
			FTransform First, Second;
			const EChargingPointKind Kind = Room.Id % 2 == 0 ? EChargingPointKind::Console : EChargingPointKind::WallSocket;
			TestTrue(TEXT("Every approved room has a safe wall placement"), AGeneratedChargingPoint::Placement(Layout, Room, Kind, First));
			TestTrue(TEXT("Repeat charger placement"), AGeneratedChargingPoint::Placement(Layout, Room, Kind, Second));
			TestTrue(TEXT("Charging placement deterministic"), First.Equals(Second));
			TestEqual(TEXT("Socket mounts near floor; console stands on floor"), float(First.GetLocation().Z - Room.Center.Z), Kind == EChargingPointKind::WallSocket ? 22.f : 60.f);
		}
		TestEqual(TEXT("Charger placement leaves recipe hash unchanged"), Layout.Hash, OriginalHash);
	}
	AGeneratedCampaignGameMode* Mode = World->SpawnActor<AGeneratedCampaignGameMode>();
	Level->Layout = Approved[0];
	TestTrue(TEXT("Populate real campaign charging points"), Mode->Populate(Level));
	int32 Consoles = 0, Sockets = 0;
	for (AActor* Actor : Level->GameplayActors)
	{
		if (const AGeneratedChargingPoint* Point = Cast<AGeneratedChargingPoint>(Actor))
		{
			TestTrue(TEXT("Charging point owned by generated level"), Point->GetOwner() == Level && Point->Level == Level);
			TestEqual(TEXT("Room progression gate preserved"), Point->RequiredFlags, Level->Layout.Rooms[Point->StableId].RequiredFlags);
			if (Point->Kind == EChargingPointKind::Console) { ++Consoles; } else { ++Sockets; }
		}
	}
	TestTrue(TEXT("Both charging variants integrated"), Consoles > 0 && Sockets > 0);
	TestEqual(TEXT("Exactly one charging point per room"), Consoles + Sockets, Level->Layout.Rooms.Num());
	return !HasAnyErrors();
}
#endif
