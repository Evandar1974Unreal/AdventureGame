#include "GeneratedCampaign.h"
#include "BaseInventoryComponent.h"
#include "Animation/AnimInstance.h"
#include "Engine/SkeletalMesh.h"
#include "DragItemOp.h"
#include "AIController.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/WorldSettings.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDroidSwitchTest, "Adventure.Squad.Switching",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FDroidSwitchTest::RunTest(const FString& Parameters)
{
	UWorld::InitializationValues Settings; Settings.CreateNavigation(false);
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr, true, ERHIFeatureLevel::Num, &Settings);
	GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
	World->InitializeActorsForPlay(FURL()); World->BeginPlay();
	World->GetWorldSettings()->NotifyBeginPlay(); World->GetWorldSettings()->NotifyMatchStarted();
	AGeneratedCampaignGameMode* Mode = World->SpawnActor<AGeneratedCampaignGameMode>();
	AGeneratedCampaignController* PC = World->SpawnActor<AGeneratedCampaignController>();
	FActorSpawnParameters Spawn; Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	for (int32 Slot = 0; Slot < 4; ++Slot)
	{
		AGeneratedCampaignPlayer* Droid = World->SpawnActor<AGeneratedCampaignPlayer>(FVector(Slot * 200, 0, 100), FRotator::ZeroRotator, Spawn);
		const USkeletalMesh* ExpectedFrame = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/InventorySystem/Items/Frames/BR_Frame01/Mesh/BR_Frame01_SK.BR_Frame01_SK"));
		const UClass* ExpectedAnimation = LoadClass<UAnimInstance>(nullptr, TEXT("/Game/Characters/Droid/ABP_DroidTest.ABP_DroidTest_C"));
		TestTrue(TEXT("Each droid has the animated BR_Frame01 frame"), ExpectedFrame && ExpectedAnimation && Droid->GetMesh()->GetSkeletalMeshAsset() == ExpectedFrame && Droid->GetMesh()->GetAnimClass() == ExpectedAnimation);
		TInlineComponentArray<UStaticMeshComponent*> Components(Droid);
		int32 ArmourSlots = 0;
		for (UStaticMeshComponent* Part : Components)
		{
			if (Part && Part->GetAttachParent() == Droid->GetMesh())
			{
				++ArmourSlots;
				TestTrue(TEXT("Each armour slot attaches to an existing frame socket"), Droid->GetMesh()->DoesSocketExist(Part->GetAttachSocketName()));
			}
		}
		TestEqual(TEXT("All 21 armour attachment components are present"), ArmourSlots, 21);
		Droid->DroidId = FGuid(1, 2, 3, Slot + 1); Droid->SquadSlot = Slot; Droid->Health = 90 - Slot * 10;
		Droid->Items->Energy = 20 + Slot; Droid->Items->AttackWait = .1f * Slot;
		F_InventoryItem Item; Item.ID = FName(*FString::Printf(TEXT("Unique.%d"), Slot));
		Droid->Bag->Inventory[63] = Item;
		Mode->Squad.Add(Droid);
		if (Slot != 0) { Droid->SpawnDefaultController(); }
	}
	PC->SetAsLocalPlayerController(); PC->Possess(Mode->Squad[0]);
	UDragItemOp* Drag = NewObject<UDragItemOp>(PC);
	Drag->SourceDroidId = Mode->Squad[0]->DroidId; Drag->bIsDraggedFromInventory = true; Drag->Index = 89;
	Drag->DraggedItemInformation.ID = FName(TEXT("Unique.0")); Drag->DraggedItemInformation.Amount = 1;
	TestTrue(TEXT("Drag stays bound to its exact selected droid and source slot"), PC->ValidateDrag(Drag));
	TestTrue(TEXT("Current droid identity accepted"), PC->ControlsDroid(Mode->Squad[0]->DroidId));
	TestFalse(TEXT("Invalid droid identity rejected"), PC->ControlsDroid(FGuid()));
	for (int32 Slot = 1; Slot < 4; ++Slot)
	{
		const FGuid PreviousId = Mode->Squad[Slot - 1]->DroidId;
		TestTrue(TEXT("Switch to living member"), Mode->SwitchDroid(PC, Slot));
		TestFalse(TEXT("Stale possession identity rejected"), PC->ControlsDroid(PreviousId));
		TestTrue(TEXT("Current possession identity accepted"), PC->ControlsDroid(Mode->Squad[Slot]->DroidId));
		TestFalse(TEXT("Drag payload from previous droid is stale after switch"), PC->ValidateDrag(Drag));
		TestTrue(TEXT("Controlled pawn"), PC->GetPawn() == Mode->Squad[Slot].Get());
		TestEqual(TEXT("Controller bag follows possession"), PC->Inventory.Get(), Mode->Squad[Slot]->Bag.Get());
		TestEqual(TEXT("Bag remains droid-owned"), PC->Inventory->Inventory[63].ID, FName(*FString::Printf(TEXT("Unique.%d"), Slot)));
		TestEqual(TEXT("Health retained"), Mode->Squad[Slot]->Health, float(90 - Slot * 10));
		TestEqual(TEXT("Energy retained"), Mode->Squad[Slot]->Items->Energy, float(20 + Slot));
	}
	Mode->Squad[1]->Health = 0;
	TestFalse(TEXT("Disabled member cannot be possessed"), Mode->SwitchDroid(PC, 1));
	TestTrue(TEXT("Rejected switch retains control"), PC->GetPawn() == Mode->Squad[3].Get());
	const float Health = Mode->Squad[2]->Health;
	UGameplayStatics::ApplyDamage(Mode->Squad[2], 25, PC, Mode->Squad[3], nullptr);
	TestEqual(TEXT("Squad-origin damage rejected"), Mode->Squad[2]->Health, Health);
	TestTrue(TEXT("Switch back"), Mode->SwitchDroid(PC, 0));
	TestEqual(TEXT("Original bag survived round trip"), PC->Inventory->Inventory[63].ID, FName(TEXT("Unique.0")));
	FDroidGuestTransfer Reservation; Reservation.Slot = 2; Mode->GuestTransfers.Add(Reservation);
	TestFalse(TEXT("Unresolved guest reservation rejects claims"), Mode->SwitchDroid(PC, 2));
	TestTrue(TEXT("Rejected reserved claim retains control"), PC->GetPawn() == Mode->Squad[0].Get());
	Mode->GuestTransfers.Reset();
	TestTrue(TEXT("Released slot can be claimed"), Mode->SwitchDroid(PC, 2));
	World->EndPlay(EEndPlayReason::Quit);
	World->DestroyWorld(false); GEngine->DestroyWorldContext(World);
	return true;
}
#endif
