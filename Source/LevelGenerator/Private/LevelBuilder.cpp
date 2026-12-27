// Fill out your copyright notice in the Description page of Project Settings.


#include "LevelBuilder.h"
#include "GeneratedLevel.h"
#include "Engine/World.h"

// Sets default values
ALevelBuilder::ALevelBuilder()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;
	Seed = 1;
	LevelWidth = LevelHeight = 60;
	TileSize = 500;
	LevelDificulty = 1;
	MaxRooms = 24;
	PuzzleDificulty = 1;

}

AActor* ALevelBuilder::GenerateLevel()
{
	return GenerateLevel(Seed);
}

AActor* ALevelBuilder::GenerateLevel(int32 InSeed)
{
	if (InSeed < 1)
	{
		LastError = TEXT("Seed must be a positive Captive mission/base number.");
		UE_LOG(LogTemp, Error, TEXT("%s"), *LastError);
		return nullptr;
	}
	return GenerateBase((InSeed - 1) / 11 + 1, (InSeed - 1) % 11 + 1);
}

AGeneratedLevel* ALevelBuilder::GenerateBase(int32 Mission, int32 Base)
{
	if (!Catalog) { Catalog = ULevelModuleCatalog::CreatePrototype(this); }
	TArray<FLevelLayout> Approved;
	if (Base < 1 || Base > 11 || !FLevelArchitect::ApproveMission(Mission, Settings, *Catalog, Approved, LastError))
	{
		if (Base < 1 || Base > 11) { LastError = TEXT("Base must be in 1-11."); }
		UE_LOG(LogTemp, Error, TEXT("%s"), *LastError);
		return nullptr;
	}
	AGeneratedLevel* Candidate = BuildCandidate(Approved[Base - 1]);
	if (Candidate) { Commit(Candidate); }
	return Candidate;
}

AGeneratedLevel* ALevelBuilder::BuildCandidate(const FLevelLayout& Layout, bool GeometryOnly)
{
	if (!Catalog) { Catalog = ULevelModuleCatalog::CreatePrototype(this); }
	FActorSpawnParameters Parameters;
	Parameters.Owner = this;
	Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AGeneratedLevel* Candidate = GetWorld()->SpawnActor<AGeneratedLevel>(GetActorLocation(), FRotator::ZeroRotator, Parameters);
	if (!Candidate) { LastError = TEXT("Failed to spawn generated level."); }
	else if (!Candidate->Build(Layout, *Catalog, LastError, GeometryOnly)) { Candidate->Destroy(); Candidate = nullptr; }
	if (!Candidate) { UE_LOG(LogTemp, Error, TEXT("%s"), *LastError); }
	return Candidate;
}

void ALevelBuilder::Commit(AGeneratedLevel* Candidate)
{
	check(Candidate && Candidate->bReady);
	AGeneratedLevel* Previous = CurrentLevel;
	CurrentLevel = Candidate;
	if (IsValid(Previous) && Previous != Candidate) { Previous->Destroy(); }
	LastError.Empty();
}

void ALevelBuilder::PreviewLevel()
{
	GenerateLevel();
}

void ALevelBuilder::ClearGeneratedLevel()
{
	if (IsValid(CurrentLevel)) { CurrentLevel->Destroy(); }
	CurrentLevel = nullptr;
}

// Called when the game starts or when spawned
void ALevelBuilder::BeginPlay()
{
	Super::BeginPlay();
	
}

// Called every frame
void ALevelBuilder::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}
