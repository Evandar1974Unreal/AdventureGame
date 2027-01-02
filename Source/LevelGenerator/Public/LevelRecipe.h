#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "LevelRecipe.generated.h"

UENUM(BlueprintType)
enum class ELevelConnection : uint8 { Corridor, Stairs, Lift };

UENUM(BlueprintType)
enum class ELevelFeature : uint8 { Keycard, Switch, Power, Objective, Exit, Loot, Enemy };

UENUM(BlueprintType)
enum class ELevelRoomRole : uint8 { Unassigned, Entrance, Generator };

USTRUCT(BlueprintType)
struct LEVELGENERATOR_API FLevelSettings
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 RoomCount = 24;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Extent = 30000;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 SearchBudget = 20000;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 CorridorLength = 1200;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 ElevationHeight = 320;
	bool Validate(FString& Error) const;
	FString Canonical() const;
};

USTRUCT(BlueprintType)
struct LEVELGENERATOR_API FLevelSocket
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Id;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FIntPoint Direction = FIntPoint(1, 0);
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FIntPoint Offset = FIntPoint::ZeroValue;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Compatibility = TEXT("Personnel");
};

USTRUCT(BlueprintType)
struct LEVELGENERATOR_API FLevelModule
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Id;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FIntPoint HalfSize = FIntPoint(600, 600);
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FTransform> DetailTransforms;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<TSoftObjectPtr<UStaticMesh>> DetailMeshes;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FLevelSocket> Sockets;
	TArray<FLevelSocket> GetSockets() const;
};

UCLASS(BlueprintType)
class LEVELGENERATOR_API ULevelModuleCatalog : public UDataAsset
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 Version = 1;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) TArray<FLevelModule> Modules;
	bool Validate(FString& Error) const;
	FString Fingerprint() const;
	static ULevelModuleCatalog* CreatePrototype(UObject* Outer);
	static ULevelModuleCatalog* CreateSciFi(UObject* Outer, UStaticMesh* FloorMesh);
};

USTRUCT(BlueprintType)
struct LEVELGENERATOR_API FLevelRecipe
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Mission = 1;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Base = 1;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 GeneratorVersion = 1;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Attempt = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString CatalogHash;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FLevelSettings Settings;
	bool GetSeed(int32& OutSeed, FString& Error) const;
	FString Canonical() const;
};

USTRUCT(BlueprintType)
struct LEVELGENERATOR_API FLevelRoom
{
	GENERATED_BODY()
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) int32 Id = 0;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) FName Module;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) FIntVector Center = FIntVector::ZeroValue;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) FIntPoint HalfSize = FIntPoint::ZeroValue;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) int32 QuarterTurns = 0;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) int32 RequiredFlags = 0;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) ELevelRoomRole Role = ELevelRoomRole::Unassigned;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TArray<FLevelSocket> Sockets;
};

USTRUCT(BlueprintType)
struct LEVELGENERATOR_API FLevelLink
{
	GENERATED_BODY()
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) int32 Id = 0;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) int32 A = 0;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) int32 B = 0;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) FIntVector Start = FIntVector::ZeroValue;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) FIntVector End = FIntVector::ZeroValue;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) ELevelConnection Kind = ELevelConnection::Corridor;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) int32 RequiredFlags = 0;
};

USTRUCT(BlueprintType)
struct LEVELGENERATOR_API FLevelPlacement
{
	GENERATED_BODY()
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) int32 Id = 0;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) int32 Room = 0;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) ELevelFeature Kind = ELevelFeature::Loot;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) int32 GrantsFlags = 0;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) int32 RequiredFlags = 0;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) FIntVector Offset = FIntVector::ZeroValue;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) int32 Variant = 0;
};

USTRUCT(BlueprintType)
struct LEVELGENERATOR_API FLevelLayout
{
	GENERATED_BODY()
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) FLevelRecipe Recipe;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TArray<FLevelRoom> Rooms;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TArray<FLevelLink> Links;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TArray<FLevelPlacement> Placements;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) FString Hash;
	FString Canonical() const;
};

class LEVELGENERATOR_API FLevelRandom
{
	uint32 State;
public:
	explicit FLevelRandom(uint32 Seed) : State(Seed ? Seed : 0x6d2b79f5u) {}
	uint32 Next();
	uint32 Below(uint32 Bound);
};

class LEVELGENERATOR_API FLevelArchitect
{
public:
	static FString Digest(const FString& Text);
	static bool Generate(const FLevelRecipe& Recipe, const ULevelModuleCatalog& Catalog, FLevelLayout& Out, FString& Error);
	static bool Validate(const FLevelLayout& Layout, FString& Error);
	static bool ApproveMission(int32 Mission, const FLevelSettings& Settings, const ULevelModuleCatalog& Catalog,
		TArray<FLevelLayout>& Out, FString& Error, int32 GeneratorVersion = 1);
};
