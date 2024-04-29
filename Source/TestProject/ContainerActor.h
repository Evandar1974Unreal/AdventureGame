// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UsableActor.h"
#include "InventoryInterface.h"
#include "InventoryComponent.h"
#include "ContainerActor.generated.h"

/**
 * 
 */
UCLASS()
class TESTPROJECT_API AContainerActor : public AUsableActor, public IInventoryInterface
{
	GENERATED_BODY()
	
	AContainerActor();
	public:


		bool BeginOutlineFocus_Implementation() override;


		bool EndOutlineFocus_Implementation() override;


		FText GetUseActionText_Implementation() override;


		bool OnActorUsed_Implementation(APlayerController* PlayerController) override;


		bool ContainerLooted_Implementation() override;


		bool GetCanStoreItems_Implementation() override;


		void GetContainerInventory_Implementation(class UInventoryComponent*& InventoryComponent) override;


		void GetContainerProperties_Implementation(FName& Name, uint8& SlotsPerRow, bool& bIsStorageContainer, int32& InventorySize) override;


		void GetPlayersViewing_Implementation(TArray<APlayerState*>& PlayersViewing) override;

		UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "ContainerActor")
		class UInventoryComponent* ContainerInventoryComponent;

		TArray<APlayerState*> ContainerPlayersViewing;
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ContainerActor")
		int32 ContainerInventorySize = 4;
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ContainerActor")
		uint8 ContainerSlotsPerRow = 4;
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ContainerActor")
		bool bCanStoreItems = true;


		void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;


		void OnConstruction(const FTransform& Transform) override;

		bool InitializeInventory();

		bool LoadInventoryItems(int32 InventorySize, TArray<F_InventoryItem> InventoryData);

protected:
	void BeginPlay() override;

};
