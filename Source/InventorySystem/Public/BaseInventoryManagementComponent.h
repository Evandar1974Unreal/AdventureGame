// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GlobalValues.h"
#include "Components/ActorComponent.h"
#include "InventorySlotWidget.h"
#include "ContainerSlotWidget.h"
#include "DraggedItemWidget.h"
#include "BaseWorldActor.h"
#include "BaseInventoryManagementComponent.generated.h"



UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class INVENTORYSYSTEM_API UBaseInventoryManagementComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	// Sets default values for this component's properties
	UBaseInventoryManagementComponent();
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UserInterface")
	class UInventoryLayoutWidget* InventoryUI;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UserInterface")
	TSubclassOf<UInventorySlotWidget> InventorySlotStyle;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UserInterface")
	TSubclassOf<UContainerSlotWidget> ContainerSlotStyle;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UserInterface")
	TSubclassOf<UDraggedItemWidget> DragWidgetStyle;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UserInterface")
	TSubclassOf<ABaseWorldActor> WorldActorStyle;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UserInterface")
	bool bInventoryOpen = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UserInterface")
	bool bContainerOpen = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UserInterface")
	bool bEquipmentOpen = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UserInterface")
	uint8 InventorySlotsPerRow = 6;

	UPROPERTY(Replicated, EditAnywhere, BlueprintReadWrite, Category = "Game")
	int32 InventoryCapacity =0;
	UPROPERTY(Replicated, EditAnywhere, BlueprintReadWrite, Category = "Game")
	int32 Curency = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Game")
	bool bIsSinglePlayer = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Game")
	AActor* CurrentContainer;

	UPROPERTY(Replicated, EditAnywhere, BlueprintReadWrite, Category = "Game")
	int32 Damage =0;
	UPROPERTY(Replicated, EditAnywhere, BlueprintReadWrite, Category = "Game")
	int32 Armour =0;
	UPROPERTY(Replicated, EditAnywhere, BlueprintReadWrite, Category = "Game")
	int32 Strength =0;
	UPROPERTY(Replicated, EditAnywhere, BlueprintReadWrite, Category = "Game")
	int32 Dexterity =0;
	UPROPERTY(Replicated, EditAnywhere, BlueprintReadWrite, Category = "Game")
	int32 Intelligence =0;

	

	void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	// Called when the game starts
	virtual void BeginPlay() override;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Components")
	class UCharacterInventoryComponent* PlayerInventory;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Components")
	class UBaseInventoryComponent* ContainerInventory;

public:
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	//Server Inventory Events
	UFUNCTION(BlueprintCallable, Server, Reliable)
	void Server_InitInventory();
	UFUNCTION(BlueprintCallable, Server, Reliable)
	void Server_RefeshInventorySlots();
	UFUNCTION(BlueprintCallable, Server, Reliable)
	void Server_UseInventoryItem(int32 Index);
	UFUNCTION(BlueprintCallable, Server, Reliable)
	void Server_MoveInventoryItem(int32 Index, int32 NewIndex);
	UFUNCTION(BlueprintCallable, Server, Reliable)
	void Server_EquipFromInventory(int32 Index, int32 NewIndex);
	UFUNCTION(BlueprintCallable, Server, Reliable)
	void Server_UnequipToInventory(int32 Index, int32 NewIndex);
	UFUNCTION(BlueprintCallable, Server, Reliable)
	void Server_DropItemFromInventory(int32 Index);
	UFUNCTION(BlueprintCallable, Server, Reliable)
	void Server_SplitInventoryItem(int32 Index, int32 NewIndex, int32 Amount);
	UFUNCTION(BlueprintCallable, Server, Reliable)
	void Server_SplitItemFromInventory(int32 Index, int32 NewIndex, int32 Amount);
	UFUNCTION(BlueprintCallable, Server, Reliable)
	void Server_IncreaseInventorySize(int32 Amount);
	UFUNCTION(BlueprintCallable, Server, Reliable)
	void Server_DecreaseInventorySize(int32 Amount);

	//Client Container Events
	UFUNCTION(BlueprintCallable, Server, Reliable)
	void Server_UseContainer(AActor* Container);
	UFUNCTION(BlueprintCallable, Client, Reliable)
	void Server_CloseContainer();
	UFUNCTION(BlueprintCallable, Server, Reliable)
	void Server_MoveContainerItem(int32 Index, int32 NewIndex);
	UFUNCTION(BlueprintCallable, Server, Reliable)
	void Server_UseContainerItem(int32 Index);
	UFUNCTION(BlueprintCallable, Server, Reliable)
	void Server_TakeContainerItem(int32 Index, int32 NewIndex);
	UFUNCTION(BlueprintCallable, Server, Reliable)
	void Server_DepositContainerItem(int32 Index, int32 NewIndex);
	UFUNCTION(BlueprintCallable, Server, Reliable)
	void Server_EquipFromContainer(int32 Index, int32 NewIndex);
	UFUNCTION(BlueprintCallable, Server, Reliable)
	void Server_UnequipToContainer(int32 Index, int32 NewIndex);
	UFUNCTION(BlueprintCallable, Server, Reliable)
	void Server_SplitContainerItem(int32 Index, int32 NewIndex, int32 Amount);
	UFUNCTION(BlueprintCallable, Server, Reliable)
	void Server_SplitItemFromContainer(int32 Index, int32 NewIndex, int32 Amount);

	//Client only input events
	UFUNCTION(BlueprintCallable, Client, Reliable)
	void Client_OpenInventory();
	UFUNCTION(BlueprintCallable, Client, Reliable)
	void Client_CloseInventory();
	UFUNCTION(BlueprintCallable, Client, Reliable)
	void Client_OpenEquipment();
	UFUNCTION(BlueprintCallable, Client, Reliable)
	void Client_CloseEquipment();

	//Client Inventory UI Events
	UFUNCTION(BlueprintCallable, Client, Reliable)
	void Client_LoadInventory();
	UFUNCTION(BlueprintCallable, Client, Reliable)
	void Client_ClearInventorySlotItems();
	UFUNCTION(BlueprintCallable, Client, Reliable)
	void Client_SetInventorySlotItem(int32 Index, F_ItemInformation Item);
	UFUNCTION(BlueprintCallable, Client, Reliable)
	void Client_ClearInventorySlot(int32 Index);
	UFUNCTION(BlueprintCallable, Client, Reliable)
	void Client_IncreaseInventorySlots(int32 Amount);
	UFUNCTION(BlueprintCallable, Client, Reliable)
	void Client_DecreaseInventorySlots(int32 Amount);

	//client hotbar events
	UFUNCTION(BlueprintCallable, Client, Reliable)
	void Client_MoveHotbarSlotItem(int32 Index, int32 NewIndex, bool bFromInventory, bool bFromHotbar);
	UFUNCTION(BlueprintCallable, Client, Reliable)
	void Client_UseHotbarSlot(int32 Index);
	UFUNCTION(BlueprintCallable, Client, Reliable)
	void Client_ClearHotbarSlot(int32 Index);

	UFUNCTION(BlueprintCallable, Client, Reliable)
	void Client_OpenContainer(F_ContainerInfo ContainerProperties, const TArray<F_ItemInformation>& ItemInformation);
	UFUNCTION(BlueprintCallable, Client, Reliable)
	void Client_CloseContainer();
	UFUNCTION(BlueprintCallable, Client, Reliable)
	void Client_SetContainerSlotItem(int32 Index, F_ItemInformation ItemInformation);
	UFUNCTION(BlueprintCallable, Client, Reliable)
	void Client_ClearContainerSlotItem(int32 Index);



	//ui functions

	UFUNCTION(BlueprintCallable, Category = "UserInterface|Private|HUD")
	void OpenInventoryWindow();
	UFUNCTION(BlueprintCallable, Category = "UserInterface|Private|HUD")
	void CloseInventoryWindow();
	UFUNCTION(BlueprintCallable, Category = "UserInterface|Private|HUD")
	void OpenEquipmentWindow();
	UFUNCTION(BlueprintCallable, Category = "UserInterface|Private|HUD")
	void CloseEquipmentWindow();
	UFUNCTION(BlueprintCallable, Category = "UserInterface|Private|HUD")
	void OpenContainerWindow();
	UFUNCTION(BlueprintCallable, Category = "UserInterface|Private|HUD")
	void CloseContainerWindow();

	UFUNCTION(BlueprintCallable, Category = "UserInterface|Private|Inventory")
	void LoadInventory();
	UFUNCTION(BlueprintCallable, Category = "UserInterface|Private|Inventory")
	void CreateInventorySlots(int32 RequitredInventorySize, uint8 SlotsPerRow);
	UFUNCTION(BlueprintCallable, Category = "UserInterface|Private|Inventory")
	void ClearInventorySlotItem(int32 Index);
	UFUNCTION(BlueprintCallable, Category = "UserInterface|Private|Inventory")
	void SetInventorySlotItem(int32 Index, F_ItemInformation Item);
	UFUNCTION(BlueprintCallable, Category = "UserInterface|Private|Inventory")
	F_ItemInformation GetInventorySlotItem(int32 Index);
	UFUNCTION(BlueprintCallable, Category = "UserInterface|Private|Inventory")
	void IncreaseInventorySlots(int32 Amount);
	UFUNCTION(BlueprintCallable, Category = "UserInterface|Private|Inventory")
	void DecreaseInventorySlots(int32 Amount);
	UFUNCTION(BlueprintCallable, Category = "UserInterface|Private|Inventory")
	void AddInventorySlot(int32 Row, int32 Column, int32 Index);
	UFUNCTION(BlueprintCallable, Category = "UserInterface|Private|Inventory")
	void RemoveInventorySlot(int32 Index);
	UFUNCTION(BlueprintCallable, Category = "UserInterface|Private|Inventory")
	void RefreshInventorySlots();
	UFUNCTION(BlueprintCallable, Category = "UserInterface|Private|Inventory")
	void ClearInventorySlotItems();

	UFUNCTION(BlueprintCallable, Category = "UserInterface|Private|Container")
	void LoadContainerSlots(F_ContainerInfo ContainerProperties, const TArray<F_ItemInformation> ItemInformation);
	UFUNCTION(BlueprintCallable, Category = "UserInterface|Private|Container")
	void CreateContainerSlots(int32 ContainerSize, uint8 SlotsPerRow);
	UFUNCTION(BlueprintCallable, Category = "UserInterface|Private|Container")
	void ClearContainerSlots();
	UFUNCTION(BlueprintCallable, Category = "UserInterface|Private|Container")
	void SetContainerSlotItem(int32 Index, F_ItemInformation Item);
	UFUNCTION(BlueprintCallable, Category = "UserInterface|Private|Container")
	void ClearContainerSlotItem(int32 Index);
	UFUNCTION(BlueprintCallable, Category = "UserInterface|Private|Container")
	void SetViewersContainerSlot(int32 Index, F_ItemInformation Item);
	UFUNCTION(BlueprintCallable, Category = "UserInterface|Private|Container")
	void ClearViewersContainerSlot(int32 Index);
	UFUNCTION(BlueprintCallable, Category = "UserInterface|Private|Container")
	void AddContainerSlot(int32 Row, int32 Column, int32 Slot, bool bIsStorage);

	UFUNCTION(BlueprintCallable, Category = "UserInterface|Private|Hotbar")
	void GetHotbarSlotItem(int32 Index, F_ItemInformation& Item);
	UFUNCTION(BlueprintCallable, Category = "UserInterface|Private|Hotbar")
	void SetHotbarSlotItem(int32 Index, F_ItemInformation Item);
	UFUNCTION(BlueprintCallable, Category = "UserInterface|Private|Hotbar")
	void ClearHotbarSlotItem(int32 Index);
	UFUNCTION(BlueprintCallable, Category = "UserInterface|Private|Hotbar")
	void MoveHotbarSlotItem(int32 Index, int32 NewIndex, bool bFromInventory, bool bFromHotbar);
	UFUNCTION(BlueprintCallable, Category = "UserInterface|Private|Hotbar")
	void UseHotbarSlot(int32 Index);

	UFUNCTION(BlueprintCallable, Category = "Manager|Private|Stacks")
	int32 FindAndAddAmountToStacks(UBaseInventoryComponent* Inventory, FName name, int32 Amount);
	UFUNCTION(BlueprintCallable, Category = "Manager|Private|Stacks")
	int32 AddItemToStack(UBaseInventoryComponent* Inventory, int32 index, int32 Amount);
	UFUNCTION(BlueprintCallable, Category = "Manager|Private|Stacks")
	F_InventoryItem SetItemAmount(F_InventoryItem Item, int32 Amount);
	UFUNCTION(BlueprintCallable, Category = "Manager|Private|Stacks")
	F_InventoryItem AddToItemAmount(F_InventoryItem Item, int32 Amount);
	UFUNCTION(BlueprintCallable, Category = "Manager|Private|Stacks")
	void RemoveFromItemAmount(F_InventoryItem Item, int32 Amount, bool& bWasFullAmountRemoved, F_InventoryItem& OutInventoryItem, int32& AmountRemoved);

	UFUNCTION(BlueprintCallable, Category = "Manager|Private|Inventory")
	void AddItem(UBaseInventoryComponent* Inventory, F_InventoryItem Item, int32 Amount);
	UFUNCTION(BlueprintCallable, Category = "Manager|Private|Inventory")
	void RemoveItem(UBaseInventoryComponent* Inventory, int32 Index);
	UFUNCTION(BlueprintCallable, Category = "Manager|Private|Inventory")
	void MoveItem(UBaseInventoryComponent* Inventory, int32 Index, UBaseInventoryComponent* NewInventory,  int32 NewIndex);
	UFUNCTION(BlueprintCallable, Category = "Manager|Private|Inventory")
	void DropItem(UBaseInventoryComponent* Inventory, int32 Index);
	UFUNCTION(BlueprintCallable, Category = "Manager|Private|Inventory")
	void HasItem(UBaseInventoryComponent* Inventory, FName name, bool& bHasItem, int32& InventorySllot);
	UFUNCTION(BlueprintCallable, Category = "Manager|Private|Inventory")
	void AddGold(int32 Amount);
	UFUNCTION(BlueprintCallable, Category = "Manager|Private|Inventory")
	void SplitItem(UBaseInventoryComponent* Inventory, int32 Index, UBaseInventoryComponent* ToInventory, int32 NewIndex, int32 Amount);
	UFUNCTION(BlueprintCallable, Category = "Manager|Private|Inventory")
	void IncreaseInventorySize(UBaseInventoryComponent* Inventory, int32 Amount);
	UFUNCTION(BlueprintCallable, Category = "Manager|Private|Inventory")
	void DecreaseInventorySize(UBaseInventoryComponent* Inventory, int32 Amount);
	UFUNCTION(BlueprintCallable, Category = "Manager|Private|Inventory")
	bool CheckSlotsForItems(UBaseInventoryComponent* Inventory, int32 Amount);

	UFUNCTION(BlueprintCallable, Category = "Manager|Private|Container")
	void UseContainer(AActor* Container);
	UFUNCTION(BlueprintCallable, Category = "Manager|Private|Container")
	void CloseContainer();
	UFUNCTION(BlueprintCallable, Category = "Manager|Private|Container")
	void OpenContainer(AActor* Container);
	UFUNCTION(BlueprintCallable, Category = "Manager|Private|Container")
	void UseContainerItem(int32 Index);

	UFUNCTION(BlueprintCallable, Category = "Manager|Private|Items")
	void UseInventoryItem(int32 Index);
	UFUNCTION(BlueprintCallable, Category = "Manager|Private|Items")
	void UseEquipmentItem(int32 Index, F_InventoryItem InventoryItem, UBaseInventoryComponent* ToInventory);
	UFUNCTION(BlueprintCallable, Category = "Manager|Private|Items")
	void UseConsumableItem(int32 Index, F_InventoryItem InventoryItem);

	UFUNCTION(BlueprintCallable, Category = "Manager|Private|Equipment")
	void EquipItem(UBaseInventoryComponent* Inventory, int32 Index, UBaseInventoryComponent* ToInventory, int32 NewIndex);
	UFUNCTION(BlueprintCallable, Category = "Manager|Private|Equipment")
	void UnequipItem(UBaseInventoryComponent* Inventory, int32 Index, UBaseInventoryComponent* ToInventory, int32 NewIndex);
	UFUNCTION(BlueprintCallable, Category = "Manager|Private|Equipment")
	void UpdateEquipedStats();

	UFUNCTION(BlueprintCallable, Category = "Manager|Private")
	E_EquipmentSlotType GetEquipmentTypeBySlot(int32 Index);
	UFUNCTION(BlueprintCallable, Category = "Manager|Private")
	int32 GetEquipmentSlotByType(E_EquipmentSlotType Type);
	UFUNCTION(BlueprintCallable, Category = "Manager|Private")
	void GetEmptyEquipmentSlotByType(E_EquipmentSlotType Type, bool& bFound, int32& Index);
	UFUNCTION(BlueprintCallable, Category = "Manager|Private")
	bool CanContainerStoreItems(UBaseInventoryComponent* Inventory);
	UFUNCTION(BlueprintCallable, Category = "Manager|Private")
	void RandomizeDropLocation(FTransform& OutLocation);

	UFUNCTION(BlueprintCallable, Category = "Manager|Public")
	void InitialzeInventoryManager(UCharacterInventoryComponent* CurrentPlayerInventory);
	UFUNCTION(BlueprintCallable, Category = "Manager|Public")
	void InitializeInventoryManagerUI(UInventoryLayoutWidget* InventoryLayout);
	UFUNCTION(BlueprintCallable, Category = "Manager|Public")
	void TryToAddItemToInventory(F_InventoryItem Item, UBaseInventoryComponent* Inventory, bool& bSuccess, F_InventoryItem& OutItem);
	UFUNCTION(BlueprintCallable, Category = "Manager|Public")
	void TryToRemoveItemFromInventory(UBaseInventoryComponent* Inventory, FName ItemID, int32 Amount, bool& bSuccess);
	UFUNCTION(BlueprintCallable, Category = "Manager|Public")
	void CheckInventoryForItemAmount(UBaseInventoryComponent* Inventory, FName ItemID, int32 Amount, bool& bSuccess);


	bool ItemIsValid(F_InventoryItem Item);
	E_ItemType ItemType(F_InventoryItem Item);
	bool ItemIsSame(F_InventoryItem Item1, F_InventoryItem Item2);
	bool ItemIsStackable(F_InventoryItem Item);
	int32 ItemAmount(F_InventoryItem Item);
	int32 ItemMaxStackSize(F_InventoryItem Item);
	int32 ItemFreeStackSpace(F_InventoryItem Item);
	E_EquipmentSlotType ItemEquipSlot(F_InventoryItem Item);
	bool ItemIsDroppable(F_InventoryItem Item);
	F_ItemInformation ItemToItemInfo(F_InventoryItem Item);
	void ItemToWorldItem(F_InventoryItem Item, FName& ID, int32& Amount, FName& Name);	

};






