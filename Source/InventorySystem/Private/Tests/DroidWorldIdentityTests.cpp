#include "GeneratedCampaign.h"
#include "GeneratedLevel.h"
#include "LevelMechanism.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Character.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "Engine/Engine.h"
#include "Engine/World.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDroidWorldIdentityTest, "Adventure.Squad.WorldIdentity", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FDroidWorldIdentityTest::RunTest(const FString& Parameters)
{
	ULevelModuleCatalog* Catalog = ULevelModuleCatalog::CreatePrototype(GetTransientPackage());
	UItemCatalog* Items = UItemCatalog::CreateDefault(GetTransientPackage());
	FString Error;
	TArray<FLevelLayout> Approved;
	if (!TestTrue(TEXT("Approve a deterministic recipe"), FLevelArchitect::ApproveMission(1, FLevelSettings(), *Catalog, Approved, Error)))
	{ AddError(Error); return false; }
	FGeneratedWorldDescriptor Descriptor;
	Descriptor.Epoch = 1;
	Descriptor.Recipe = Approved[0].Recipe;
	Descriptor.LayoutHash = Approved[0].Hash;
	Descriptor.ItemCatalogHash = Items->Fingerprint();
	FLevelLayout Output;
	if (!TestTrue(TEXT("Reconstruct exact recipe and catalog"), Descriptor.Validate(*Catalog, Items->Fingerprint(), Output, Error)))
	{ AddError(Error); return false; }
	TestEqual(TEXT("Exact authoritative layout hash"), Output.Hash, Approved[0].Hash);
	const FString OriginalHash = Output.Hash;
	Descriptor.LayoutHash = FString::ChrN(40, TEXT('0'));
	TestFalse(TEXT("Reject different authoritative hash"), Descriptor.Validate(*Catalog, Items->Fingerprint(), Output, Error));
	TestEqual(TEXT("Failed reconstruction does not replace prior output"), Output.Hash, OriginalHash);
	Descriptor.LayoutHash = Approved[0].Hash;
	Descriptor.ItemCatalogHash = FString::ChrN(40, TEXT('0'));
	TestFalse(TEXT("Reject item catalog mismatch"), Descriptor.Validate(*Catalog, Items->Fingerprint(), Output, Error));
	Descriptor.ItemCatalogHash = Items->Fingerprint();
	Descriptor.Protocol = 1;
	TestFalse(TEXT("Reject unsupported protocol"), Descriptor.Validate(*Catalog, Items->Fingerprint(), Output, Error));
	Descriptor.Protocol = 3;
	Descriptor.Epoch = 0;
	TestFalse(TEXT("Reject unpublished epoch"), Descriptor.Validate(*Catalog, Items->Fingerprint(), Output, Error));
	Descriptor.Epoch = 1;
	Descriptor.Recipe.CatalogHash = FString::ChrN(40, TEXT('0'));
	TestFalse(TEXT("Reject generator catalog mismatch"), Descriptor.Validate(*Catalog, Items->Fingerprint(), Output, Error));
	Descriptor.Recipe = Approved[0].Recipe;
	Descriptor.Recipe.Settings.SearchBudget = MAX_int32;
	TestFalse(TEXT("Reject unbounded generation budget"), Descriptor.Validate(*Catalog, Items->Fingerprint(), Output, Error));

	UWorld::InitializationValues Settings; Settings.CreateNavigation(false);
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr, true, ERHIFeatureLevel::Num, &Settings);
	GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
	ON_SCOPE_EXIT { World->DestroyWorld(false); GEngine->DestroyWorldContext(World); };
	World->InitializeActorsForPlay(FURL()); World->BeginPlay();
	AGeneratedCampaignWorldState* State = World->SpawnActor<AGeneratedCampaignWorldState>();
	if (!TestNotNull(TEXT("Spawn authority world state"), State)) { return false; }
	AGeneratedLevel* First = World->SpawnActor<AGeneratedLevel>();
	AGeneratedLevel* Next = World->SpawnActor<AGeneratedLevel>();
	if (!TestNotNull(TEXT("Spawn first structural actor"), First) || !TestNotNull(TEXT("Spawn next structural actor"), Next)) { return false; }
	First->Layout = Approved[0]; First->bReady = true;
	Next->Layout = Approved[1]; Next->bReady = true; Next->SetReplicates(true); Next->bAlwaysRelevant = true;
	UInstancedStaticMeshComponent* Structure = First->FindComponentByClass<UInstancedStaticMeshComponent>();
	if (TestNotNull(TEXT("Structural movement base exists"), Structure))
	{
		TestTrue(TEXT("Structure is name-stable under the replicated actor"), Structure->IsNameStableForNetworking());
		TestTrue(TEXT("Structure uses relative movement"), MovementBaseUtility::UseRelativeLocation(Structure));
	}
	ALevelMechanism* Lift = World->SpawnActor<ALevelMechanism>();
	if (TestNotNull(TEXT("Spawn lift mechanism"), Lift) && TestNotNull(TEXT("Lift has mesh"), Lift->Mesh.Get()))
	{
		TestTrue(TEXT("Lift actor replicates"), Lift->GetIsReplicated());
		TestTrue(TEXT("Lift remains a name-stable moving base"), Lift->Mesh->IsNameStableForNetworking() && MovementBaseUtility::UseRelativeLocation(Lift->Mesh));
	}
	TestFalse(TEXT("Reject missing structure"), State->PublishWorld(nullptr, Items->Fingerprint(), Error));
	TestFalse(TEXT("Reject unreplicated structure"), State->PublishWorld(First, Items->Fingerprint(), Error));
	First->SetReplicates(true);
	TestFalse(TEXT("Reject structure that may become irrelevant"), State->PublishWorld(First, Items->Fingerprint(), Error));
	First->bAlwaysRelevant = true;
	TestTrue(TEXT("Publish first world"), State->PublishWorld(First, Items->Fingerprint(), Error));
	TestEqual(TEXT("First publication starts epoch one"), State->WorldDescriptor.Epoch, 1);
	TestTrue(TEXT("Descriptor retains actual replicated structure"), State->WorldDescriptor.StructuralLevel == First);
	Next->Layout.Hash = FString::ChrN(40, TEXT('0'));
	TestFalse(TEXT("Reject invalid publication"), State->PublishWorld(Next, Items->Fingerprint(), Error));
	TestEqual(TEXT("Rejected publication retains epoch"), State->WorldDescriptor.Epoch, 1);
	TestEqual(TEXT("Rejected publication retains layout"), State->WorldDescriptor.LayoutHash, Approved[0].Hash);
	TestTrue(TEXT("Rejected publication retains structure"), State->WorldDescriptor.StructuralLevel == First);
	Next->Layout = Approved[1];
	TestTrue(TEXT("Publish next world"), State->PublishWorld(Next, Items->Fingerprint(), Error));
	TestEqual(TEXT("Each publication advances epoch"), State->WorldDescriptor.Epoch, 2);
	TestTrue(TEXT("New epoch names new structure"), State->WorldDescriptor.StructuralLevel == Next);
	State->WorldDescriptor.Epoch = MAX_int32;
	TestFalse(TEXT("Reject epoch overflow"), State->PublishWorld(First, Items->Fingerprint(), Error));
	TestEqual(TEXT("Overflow leaves published epoch intact"), State->WorldDescriptor.Epoch, MAX_int32);
	return true;
}
#endif
