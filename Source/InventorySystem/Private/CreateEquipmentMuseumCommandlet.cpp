#include "CreateEquipmentMuseumCommandlet.h"
#include "EquipmentMuseum.h"
#if WITH_EDITOR
#include "Components/LightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "Components/SkyLightComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/WorldSettings.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "UObject/SavePackage.h"
#endif

UCreateEquipmentMuseumCommandlet::UCreateEquipmentMuseumCommandlet()
{
	IsClient = false; IsServer = false; IsEditor = true; LogToConsole = true;
}

int32 UCreateEquipmentMuseumCommandlet::Main(const FString& Parameters)
{
#if WITH_EDITOR
	const FString PackageName = TEXT("/Game/Generated/EquipmentMuseum");
	if (FPackageName::DoesPackageExist(PackageName))
	{ UE_LOG(LogTemp, Error, TEXT("Equipment museum already exists; refusing to overwrite authored content.")); return 1; }
	UPackage* Package = CreatePackage(*PackageName);
	UWorld* World = UWorld::CreateWorld(EWorldType::Editor, false, TEXT("EquipmentMuseum"), Package);
	if (!World) { UE_LOG(LogTemp, Error, TEXT("Cannot create equipment museum world.")); return 1; }
	World->SetFlags(RF_Public | RF_Standalone);
	World->GetWorldSettings()->DefaultGameMode = AEquipmentMuseumGameMode::StaticClass();
	APlayerStart* Start = World->SpawnActor<APlayerStart>(FVector(0, 0, 150), FRotator::ZeroRotator);
	ADirectionalLight* Sun = World->SpawnActor<ADirectionalLight>(FVector(0, 0, 600), FRotator(-60, -30, 0));
	ASkyLight* Sky = World->SpawnActor<ASkyLight>();
	if (!Start || !Sun || !Sky)
	{ UE_LOG(LogTemp, Error, TEXT("Cannot create museum start/lighting.")); World->DestroyWorld(false); return 1; }
	Sun->GetLightComponent()->SetIntensity(4);
	Sky->GetLightComponent()->SetMobility(EComponentMobility::Movable);
	Sky->GetLightComponent()->SetIntensity(1);
	const FString Filename = FPackageName::LongPackageNameToFilename(PackageName, FPackageName::GetMapPackageExtension());
	IFileManager::Get().MakeDirectory(*FPaths::GetPath(Filename), true);
	FSavePackageArgs Args; Args.TopLevelFlags = RF_Public | RF_Standalone;
	const bool Saved = UPackage::SavePackage(Package, World, *Filename, Args);
	World->DestroyWorld(false);
	if (!Saved) { UE_LOG(LogTemp, Error, TEXT("Cannot save equipment museum: %s"), *Filename); return 1; }
	UE_LOG(LogTemp, Display, TEXT("EquipmentMuseum MAP_CREATED %s"), *Filename);
	return 0;
#else
	UE_LOG(LogTemp, Error, TEXT("Creating the equipment museum requires an editor build."));
	return 1;
#endif
}
