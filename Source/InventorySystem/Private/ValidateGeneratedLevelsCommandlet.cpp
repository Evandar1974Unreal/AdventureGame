#include "ValidateGeneratedLevelsCommandlet.h"
#include "LevelRecipe.h"
#include "GeneratedCampaign.h"
#include "LevelNavigation.h"
#include "AI/NavigationSystemConfig.h"
#include "Engine/StaticMesh.h"
#include "PhysicsEngine/BodySetup.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/Parse.h"
#include "Serialization/JsonSerializer.h"
#include "Dom/JsonObject.h"
#if WITH_EDITOR
#include "Engine/World.h"
#include "GameFramework/WorldSettings.h"
#include "UObject/SavePackage.h"
#endif

UValidateGeneratedLevelsCommandlet::UValidateGeneratedLevelsCommandlet()
{
	IsClient = false; IsServer = false; IsEditor = true; LogToConsole = true;
}

int32 UValidateGeneratedLevelsCommandlet::Main(const FString& Parameters)
{
	int32 Missions = 91;
	FParse::Value(*Parameters, TEXT("Missions="), Missions);
	FString VersionOption;
	const bool HasVersion = FParse::Value(*Parameters, TEXT("GeneratorVersion="), VersionOption);
	if (Missions < 1 || Missions > 1000 || (HasVersion && VersionOption != TEXT("1") && VersionOption != TEXT("2")))
	{
		UE_LOG(LogTemp, Error, TEXT("Missions must be 1-1000 and GeneratorVersion must be 1 or 2."));
		return 1;
	}
	const int32 GeneratorVersion = VersionOption == TEXT("2") ? 2 : 1;
	FString CatalogPath;
	FParse::Value(*Parameters, TEXT("Catalog="), CatalogPath);
	ULevelModuleCatalog* Catalog = CatalogPath.IsEmpty() ?
		ULevelModuleCatalog::CreateSciFi(this, GetDefault<AGeneratedCampaignGameMode>()->DefaultFloor) :
		LoadObject<ULevelModuleCatalog>(nullptr, *CatalogPath);
	FString Error;
	if (!Catalog || !Catalog->Validate(Error))
	{
		UE_LOG(LogTemp, Error, TEXT("Invalid catalog: %s"), *Error);
		return 1;
	}
	Catalog->AddToRoot();
	TArray<TSharedPtr<FJsonValue>> Records, Assets;
	for (int32 Mission = 1; Mission <= Missions; ++Mission)
	{
		TArray<FLevelLayout> Approved;
		if (!FLevelArchitect::ApproveMission(Mission, FLevelSettings(), *Catalog, Approved, Error, GeneratorVersion))
		{
			Catalog->RemoveFromRoot();
			UE_LOG(LogTemp, Error, TEXT("Mission %d rejected: %s"), Mission, *Error);
			return 1;
		}
		for (const FLevelLayout& Layout : Approved)
		{
			FLevelLayout Repeated;
			if (!FLevelArchitect::Generate(Layout.Recipe, *Catalog, Repeated, Error) || Repeated.Canonical() != Layout.Canonical() || Repeated.Hash != Layout.Hash)
			{
				Catalog->RemoveFromRoot();
				UE_LOG(LogTemp, Error, TEXT("Recipe regeneration mismatch: %s"), *Layout.Recipe.Canonical());
				return 1;
			}
			TSharedPtr<FJsonObject> Object = MakeShared<FJsonObject>();
			Object->SetNumberField(TEXT("mission"), Mission);
			Object->SetNumberField(TEXT("base"), Layout.Recipe.Base);
			Object->SetNumberField(TEXT("attempt"), Layout.Recipe.Attempt);
			Object->SetStringField(TEXT("recipe"), Layout.Recipe.Canonical());
			Object->SetStringField(TEXT("hash"), Layout.Hash);
			Records.Add(MakeShared<FJsonValueObject>(Object));
		}
	}
	const TCHAR* Paths[] = {
		TEXT("/Game/ModSciInteriors/Meshes/SM_Floor_Main.SM_Floor_Main"),
		TEXT("/Game/ModSciInteriors/Meshes/SM_Doorway_Small_A.SM_Doorway_Small_A"),
		TEXT("/Game/ModSciInteriors/Meshes/SM_Stairs_A.SM_Stairs_A"),
		TEXT("/Game/StarterBundle/ModularScifiHallways/Meshes/SM_Hall_Floor_Main.SM_Hall_Floor_Main"),
		TEXT("/Game/ModSci_Engineer/Meshes/SM_Stairs_A.SM_Stairs_A")
	};
	if (FParse::Param(*Parameters, TEXT("AuditAssets")))
	{
		for (const TCHAR* Path : Paths)
		{
			UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, Path);
			if (!Mesh) { Catalog->RemoveFromRoot(); UE_LOG(LogTemp, Error, TEXT("Missing modular resource: %s"), Path); return 1; }
			TSharedPtr<FJsonObject> Object = MakeShared<FJsonObject>();
			Object->SetStringField(TEXT("asset"), Path);
			Object->SetStringField(TEXT("boundsOrigin"), Mesh->GetBounds().Origin.ToString());
			Object->SetStringField(TEXT("boundsExtent"), Mesh->GetBounds().BoxExtent.ToString());
			Object->SetNumberField(TEXT("simpleCollision"), Mesh->GetBodySetup() ? Mesh->GetBodySetup()->AggGeom.GetElementCount() : 0);
			Assets.Add(MakeShared<FJsonValueObject>(Object));
		}
	}
	TSharedRef<FJsonObject> Report = MakeShared<FJsonObject>();
	Report->SetStringField(TEXT("catalogHash"), Catalog->Fingerprint());
	Report->SetNumberField(TEXT("generatorVersion"), GeneratorVersion);
	Report->SetStringField(TEXT("kit"), CatalogPath.IsEmpty() ? TEXT("Audited sci-fi hallway floors with deterministic collision shells, stairs and lifts.") : CatalogPath);
	Report->SetArrayField(TEXT("approved"), Records);
	Report->SetArrayField(TEXT("assetAudit"), Assets);
	FString Json;
	const TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&Json);
	FJsonSerializer::Serialize(Report, Writer);
	FString Output = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("GenerationValidation"), TEXT("ApprovedLevels.json"));
	FParse::Value(*Parameters, TEXT("Output="), Output);
	IFileManager::Get().MakeDirectory(*FPaths::GetPath(Output), true);
	const bool Written = FFileHelper::SaveStringToFile(Json, *Output);
	Catalog->RemoveFromRoot();
	if (!Written) { UE_LOG(LogTemp, Error, TEXT("Cannot write approval report: %s"), *Output); return 1; }
#if WITH_EDITOR
	if (FParse::Param(*Parameters, TEXT("CreateEntryMap")))
	{
		const FString PackageName = TEXT("/Game/Generated/CampaignEntry");
		if (FPackageName::DoesPackageExist(PackageName))
		{
			UE_LOG(LogTemp, Error, TEXT("Entry map already exists; refusing to overwrite it."));
			return 1;
		}
		UPackage* Package = CreatePackage(*PackageName);
		UWorld* World = UWorld::CreateWorld(EWorldType::Editor, false, TEXT("CampaignEntry"), Package);
		World->SetFlags(RF_Public | RF_Standalone);
		World->GetWorldSettings()->DefaultGameMode = AGeneratedCampaignGameMode::StaticClass();
		UNavigationSystemConfig* Navigation = World->GetWorldSettings()->GetNavigationSystemConfig();
		if (!Navigation) { UE_LOG(LogTemp, Error, TEXT("Entry world has no navigation configuration.")); World->DestroyWorld(false); return 1; }
		Navigation->NavigationSystemClass = FSoftClassPath(ULevelNavigationSystem::StaticClass());
		Navigation->DefaultAgentName = TEXT("GeneratedDroid");
		const FString Filename = FPackageName::LongPackageNameToFilename(PackageName, FPackageName::GetMapPackageExtension());
		IFileManager::Get().MakeDirectory(*FPaths::GetPath(Filename), true);
		FSavePackageArgs Args;
		Args.TopLevelFlags = RF_Public | RF_Standalone;
		if (!UPackage::SavePackage(Package, World, *Filename, Args))
		{
			UE_LOG(LogTemp, Error, TEXT("Cannot save generated campaign entry map."));
			World->DestroyWorld(false);
			return 1;
		}
		World->DestroyWorld(false);
	}
#endif
	UE_LOG(LogTemp, Display, TEXT("Verified %d approved recipes in %d complete missions. Report: %s"), Records.Num(), Missions, *Output);
	return 0;
}
