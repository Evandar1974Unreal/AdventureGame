#include "GeneratedCampaign.h"
#include "AIController.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/Engine.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/WorldSettings.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCampaignEnemyAITest, "Adventure.Campaign.EnemyAI",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCampaignEnemyAITest::RunTest(const FString& Parameters)
{
	UWorld::InitializationValues Settings; Settings.CreateNavigation(false);
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr, true, ERHIFeatureLevel::Num, &Settings);
	if (!TestNotNull(TEXT("AI test world"), World)) { return false; }
	GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
	ON_SCOPE_EXIT { World->DestroyWorld(false); GEngine->DestroyWorldContext(World); };
	World->InitializeActorsForPlay(FURL()); World->BeginPlay();
	World->GetWorldSettings()->NotifyBeginPlay(); World->GetWorldSettings()->NotifyMatchStarted();
	FActorSpawnParameters Spawn; Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AGeneratedCampaignPlayer* Droid = World->SpawnActor<AGeneratedCampaignPlayer>(FVector(700, 0, 100), FRotator::ZeroRotator, Spawn);
	AGeneratedLevelEnemy* Enemy = World->SpawnActor<AGeneratedLevelEnemy>(FVector(0, 0, 100), FRotator::ZeroRotator, Spawn);
	if (!TestNotNull(TEXT("Droid target"), Droid) || !TestNotNull(TEXT("Enemy"), Enemy)) { return false; }
	if (!Enemy->GetController()) { Enemy->SpawnDefaultController(); }
	if (!TestNotNull(TEXT("Actual AI controller"), Cast<AAIController>(Enemy->GetController()))) { return false; }
	Enemy->Home = Enemy->GetActorLocation(); Enemy->Archetype = 1;
	const float Initial = Droid->Health;
	Enemy->Tick(.25f);
	TestEqual(TEXT("Visible ranged target engages"), Enemy->Behaviour, EGeneratedEnemyState::Engage);
	TestEqual(TEXT("Human-sized enemy damages at ranged distance"), Droid->Health, Initial - 5);
	TestEqual(TEXT("Ranged enemy holds firing distance"), Enemy->GetActorLocation(), Enemy->Home);
	AStaticMeshActor* Wall = World->SpawnActor<AStaticMeshActor>(FVector(350, 0, 100), FRotator::ZeroRotator, Spawn);
	if (!TestNotNull(TEXT("Sight obstruction"), Wall)) { return false; }
	Wall->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
	Wall->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
	Wall->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAll"));
	Wall->SetActorScale3D(FVector(1, 4, 4));
	Enemy->Tick(.25f);
	TestEqual(TEXT("Losing sight searches rather than seeing through walls"), Enemy->Behaviour, EGeneratedEnemyState::Search);
	TestEqual(TEXT("Obstruction prevents damage"), Droid->Health, Initial - 5);
	Enemy->Tick(4.25f);
	TestEqual(TEXT("Expired search returns to patrol at home"), Enemy->Behaviour, EGeneratedEnemyState::Patrol);
	Wall->Destroy();
	Droid->SetActorLocation(FVector(150, 0, 100)); Enemy->Archetype = 2;
	Enemy->Tick(1.f);
	const float BeforeHeavy = Droid->Health;
	TestEqual(TEXT("Heavy attack enters wind-up"), Enemy->Behaviour, EGeneratedEnemyState::Windup);
	TestTrue(TEXT("Wind-up visibly warns the player"), Enemy->AttackWarning->IsVisible());
	TestEqual(TEXT("No immediate heavy damage"), Droid->Health, BeforeHeavy);
	Droid->SetActorLocation(FVector(1000, 0, 100)); Enemy->Tick(.81f);
	TestEqual(TEXT("Dodging wind-up avoids damage"), Droid->Health, BeforeHeavy);
	TestEqual(TEXT("Dodged heavy attack still recovers"), Enemy->Behaviour, EGeneratedEnemyState::Recovery);
	TestFalse(TEXT("Recovery clears warning"), Enemy->AttackWarning->IsVisible());
	Droid->SetActorLocation(FVector(150, 0, 100)); Enemy->Tick(1.1f); Enemy->Tick(.81f);
	TestEqual(TEXT("Completed heavy wind-up uses shared incoming damage"), Droid->Health, BeforeHeavy - 9);
	Enemy->Archetype = 3; Droid->SetActorLocation(FVector(350, 0, 100));
	const float BeforeBoss = Droid->Health; Enemy->Tick(2.f);
	TestEqual(TEXT("Boss attack has a wind-up"), Enemy->Behaviour, EGeneratedEnemyState::Windup);
	TestEqual(TEXT("Boss cannot damage before wind-up ends"), Droid->Health, BeforeBoss);
	Enemy->Tick(1.21f);
	TestEqual(TEXT("Boss completes its distinct attack"), Droid->Health, BeforeBoss - 12);
	Enemy->RestoreHealth(0); Enemy->Tick(10.f);
	TestEqual(TEXT("Dead enemies never attack"), Droid->Health, BeforeBoss - 12);
	TestFalse(TEXT("Death clears warning"), Enemy->AttackWarning->IsVisible());
	return !HasAnyErrors();
}
#endif
