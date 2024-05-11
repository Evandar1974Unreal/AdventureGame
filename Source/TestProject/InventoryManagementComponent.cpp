// Fill out your copyright notice in the Description page of Project Settings.


#include "InventoryManagementComponent.h"
#include "InventoryComponent.h"
#include "EquipmentInventoryComponent.h"
#include "InventoryLayout.h"
#include "Inventory.h"
#include "InventoryInterface.h"
#include "Equipment.h"
#include "Hotbar.h"
#include "HotbarSlot.h"
#include "Container.h"
#include "InventorySlot.h"
#include "ContainerSlot.h"
#include "WorldActor.h"
#include "UsableActor.h"
#include "AdventureGamePlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Components/UniformGridSlot.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "InventoryLayout.h"
#include "MathUtil.h"
#include "Net/UnrealNetwork.h"

// Sets default values for this component's properties
UInventoryManagementComponent::UInventoryManagementComponent()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = true;
	PlayerInventory = CreateDefaultSubobject<UEquipmentInventoryComponent>(TEXT("PlayerInventory"));
	ContainerInventory = CreateDefaultSubobject<UInventoryComponent>(TEXT("ContainerInventory"));
	// ...
}


void UInventoryManagementComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UInventoryManagementComponent, InventoryCapacity);

}

// Called when the game starts
void UInventoryManagementComponent::BeginPlay()
{
	Super::BeginPlay();

	// ...

}

#pragma region replicated events
// Called every frame
void UInventoryManagementComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// ...
}

void UInventoryManagementComponent::Server_InitInventory_Implementation()
{
	PlayerInventory->Server_InitInventory(InventoryCapacity);
}

void UInventoryManagementComponent::Server_RefeshInventorySlots_Implementation()
{
	RefreshInventorySlots();
}

void UInventoryManagementComponent::Server_UseInventoryItem_Implementation(int32 Index)
{
	UseInventoryItem(Index);
}

void UInventoryManagementComponent::Server_MoveInventoryItem_Implementation(int32 Index, int32 NewIndex)
{
	MoveItem(PlayerInventory, Index, PlayerInventory, NewIndex);
}

void UInventoryManagementComponent::Server_EquipFromInventory_Implementation(int32 Index, int32 NewIndex)
{
	EquipItem(PlayerInventory, Index, PlayerInventory, NewIndex);
}

void UInventoryManagementComponent::Server_UnequipToInventory_Implementation(int32 Index, int32 NewIndex)
{
	UnequipItem(PlayerInventory, Index, PlayerInventory, NewIndex);
}

void UInventoryManagementComponent::Server_DropItemFromInventory_Implementation(int32 Index)
{
	DropItem(PlayerInventory, Index);
}

void UInventoryManagementComponent::Server_SplitInventoryItem_Implementation(int32 Index, int32 NewIndex, int32 Amount)
{
	SplitItem(PlayerInventory, Index, PlayerInventory, NewIndex, Amount);
}

void UInventoryManagementComponent::Server_SplitItemFromInventory_Implementation(int32 Index, int32 NewIndex, int32 Amount)
{
	SplitItem(PlayerInventory, Index, ContainerInventory, NewIndex, Amount);
}

void UInventoryManagementComponent::Server_IncreaseInventorySize_Implementation(int32 Amount)
{
	IncreaseInventorySize(PlayerInventory, Amount);
}

void UInventoryManagementComponent::Server_DecreaseInventorySize_Implementation(int32 Amount)
{
	DecreaseInventorySize(PlayerInventory, Amount);
}

void UInventoryManagementComponent::Server_UseContainer_Implementation(AActor* Container)
{
	UseContainer(Container);
}

void UInventoryManagementComponent::Server_CloseContainer_Implementation()
{
	CloseContainer();
}

void UInventoryManagementComponent::Server_MoveContainerItem_Implementation(int32 Index, int32 NewIndex)
{
	MoveItem(ContainerInventory, Index, ContainerInventory, NewIndex);
}

void UInventoryManagementComponent::Server_UseContainerItem_Implementation(int32 Index)
{
	UseContainerItem(Index);
}

void UInventoryManagementComponent::Server_TakeContainerItem_Implementation(int32 Index, int32 NewIndex)
{
	MoveItem(ContainerInventory, Index, PlayerInventory, NewIndex);
}

void UInventoryManagementComponent::Server_DepositContainerItem_Implementation(int32 Index, int32 NewIndex)
{
	MoveItem(PlayerInventory, Index, ContainerInventory, NewIndex);
}

void UInventoryManagementComponent::Server_EquipFromContainer_Implementation(int32 Index, int32 NewIndex)
{
	EquipItem(ContainerInventory, Index, PlayerInventory, NewIndex);
}

void UInventoryManagementComponent::Server_UnequipToContainer_Implementation(int32 Index, int32 NewIndex)
{
	UnequipItem(PlayerInventory, Index, ContainerInventory, NewIndex);
}

void UInventoryManagementComponent::Server_SplitContainerItem_Implementation(int32 Index, int32 NewIndex, int32 Amount)
{
	SplitItem(ContainerInventory, Index, ContainerInventory, NewIndex, Amount);
}

void UInventoryManagementComponent::Server_SplitItemFromContainer_Implementation(int32 Index, int32 NewIndex, int32 Amount)
{
	SplitItem(ContainerInventory, Index, PlayerInventory, NewIndex, Amount);
}

void UInventoryManagementComponent::Client_OpenInventory_Implementation()
{
	OpenInventoryWindow();
}

void UInventoryManagementComponent::Client_CloseInventory_Implementation()
{
	CloseInventoryWindow();
}

void UInventoryManagementComponent::Client_OpenEquipment_Implementation()
{
	OpenEquipmentWindow();
}

void UInventoryManagementComponent::Client_CloseEquipment_Implementation()
{
	CloseEquipmentWindow();
}

void UInventoryManagementComponent::Client_LoadInventory_Implementation()
{
	LoadInventory();
}

void UInventoryManagementComponent::Client_ClearInventorySlotItems_Implementation()
{
	ClearInventorySlotItems();
}

void UInventoryManagementComponent::Client_SetInventorySlotItem_Implementation(int32 Index, F_ItemInformation Item)
{
	SetInventorySlotItem(Index, Item);
}

void UInventoryManagementComponent::Client_ClearInventorySlot_Implementation(int32 Index)
{
	ClearInventorySlotItem(Index);
}

void UInventoryManagementComponent::Client_IncreaseInventorySlots_Implementation(int32 Amount)
{
	IncreaseInventorySlots(Amount);
}

void UInventoryManagementComponent::Client_DecreaseInventorySlots_Implementation(int32 Amount)
{
	DecreaseInventorySlots(Amount);
}

void UInventoryManagementComponent::Client_MoveHotbarSlotItem_Implementation(int32 Index, int32 NewIndex, bool bFromInventory, bool bFromHotbar)
{
	MoveHotbarSlotItem(Index, NewIndex, bFromInventory, bFromHotbar);
}

void UInventoryManagementComponent::Client_UseHotbarSlot_Implementation(int32 Index)
{
	UseHotbarSlot(Index);
}

void UInventoryManagementComponent::Client_ClearHotbarSlot_Implementation(int32 Index)
{
	ClearHotbarSlotItem(Index);
}

void UInventoryManagementComponent::Client_OpenContainer_Implementation(F_ContainerInfo ContainerProperties, const TArray<F_ItemInformation>& ItemInformation)
{
	LoadContainerSlots(ContainerProperties, ItemInformation);
}

void UInventoryManagementComponent::Client_CloseContainer_Implementation()
{
	CloseContainerWindow();
}

void UInventoryManagementComponent::Client_SetContainerSlotItem_Implementation(int32 Index, F_ItemInformation ItemInformation)
{
	SetContainerSlotItem(Index, ItemInformation);
}

void UInventoryManagementComponent::Client_ClearContainerSlotItem_Implementation(int32 Index)
{
	ClearContainerSlotItem(Index);
}


#pragma endregion

#pragma region HUD
void UInventoryManagementComponent::OpenInventoryWindow()
{
	InventoryUI->Inventory->InventoryVisable = ESlateVisibility::Visible;
	bInventoryOpen = true;
}

void UInventoryManagementComponent::CloseInventoryWindow()
{
	InventoryUI->Inventory->InventoryVisable = ESlateVisibility::Hidden;
	bInventoryOpen = false;
	uint8 byte = (uint8)E_EquipmentSlot::ES_TotalCount;
	auto LastIndex = InventoryUI->InventorySlots.Num() - 1;
	for (uint8 i = byte; i < LastIndex; i++)
	{
		UInventorySlot* slot = InventoryUI->InventorySlots[i];
		slot->bIsHovered = false;
		slot->bIsRightButtonDown = false;
	}
}

void UInventoryManagementComponent::OpenEquipmentWindow()
{
	InventoryUI->Equipment->EquipmentVisibility = ESlateVisibility::Visible;
	bEquipmentOpen = true;
}

void UInventoryManagementComponent::CloseEquipmentWindow()
{
	InventoryUI->Equipment->EquipmentVisibility = ESlateVisibility::Hidden;
	bEquipmentOpen = false;
	auto LastIndex = InventoryUI->InventorySlots.Num() - 1;
	for (uint8 i = 0; i < LastIndex; i++)
	{
		UInventorySlot* slot = InventoryUI->InventorySlots[i];
		slot->bIsHovered = false;
		slot->bIsRightButtonDown = false;
	}
}

void UInventoryManagementComponent::OpenContainerWindow()
{
	InventoryUI->Container->ContainerVisibility = ESlateVisibility::Visible;
	bContainerOpen = true;
}

void UInventoryManagementComponent::CloseContainerWindow()
{
	InventoryUI->Container->ContainerVisibility = ESlateVisibility::Hidden;
	bContainerOpen = false;
	int32 LastIndex = InventoryUI->Container->ContainerSlots.Num() - 1;

	for (uint8 i = 0; i < LastIndex; i++)
	{
		UContainerSlot* slot = InventoryUI->Container->ContainerSlots[i];
		slot->bIsHovered = false;
		slot->bIsRightButtonDown = false;
	}
}
#pragma endregion

#pragma region Inventory
void UInventoryManagementComponent::LoadInventory()
{
	UE_LOG(LogTemp, Warning, TEXT("Loading Inventory"));

	InventoryUI->Inventory->InventoryGridPanel->ClearChildren();

	CreateInventorySlots(InventoryCapacity, InventorySlotsPerRow);
	Server_RefeshInventorySlots();
}

void UInventoryManagementComponent::CreateInventorySlots(int32 RequiredInventorySize, uint8 SlotsPerRow)
{
	if (RequiredInventorySize <= 0) { return; }
	int32 LocalInventorySize = RequiredInventorySize;
	uint8 LocalMaxRowSize = SlotsPerRow;
	uint8 LocalSlotNumber = (uint8)E_EquipmentSlot::ES_TotalCount;
	uint8 LocalLoopCount = 0;
	UE_LOG(LogTemp,Warning, TEXT("%f"), (LocalInventorySize / LocalMaxRowSize));
	uint8 LocalLoopMaxCount = FMathf::Max(FMathf::Ceil((float)LocalInventorySize / (float)LocalMaxRowSize), 0);
	UE_LOG(LogTemp, Warning, TEXT("Adding %d Inventory Slots to Existing Equipment Slots %d on %d rows"), LocalInventorySize,LocalSlotNumber,LocalLoopMaxCount);
	for (uint8 i = 0; i <= LocalLoopMaxCount-1; i++)
	{

		for (uint8 j = 0; j <= LocalMaxRowSize - 1; j++)
		{
			AddInventorySlot(i, j, LocalSlotNumber);
			UE_LOG(LogTemp, Warning, TEXT("SlotNumber: %d LoopCount %d"), LocalSlotNumber, LocalLoopCount);
			LocalSlotNumber++;
			LocalLoopCount++;
			if (LocalLoopCount == LocalInventorySize) { break; }
		}
	}
}

void UInventoryManagementComponent::ClearInventorySlotItem(int32 Index)
{
	InventoryUI->InventorySlots[Index]->ItemInformation = F_ItemInformation();
}

void UInventoryManagementComponent::ClearInventorySlotItems()
{
	for (auto& slot : InventoryUI->InventorySlots)
	{
		slot->ItemInformation = F_ItemInformation();
	}
}

void UInventoryManagementComponent::SetInventorySlotItem(int32 Index, F_ItemInformation Item)
{
	UE_LOG(LogTemp, Warning, TEXT("Setting Item: %s"), *Item.Name.ToString());
	InventoryUI->InventorySlots[Index]->ItemInformation = Item;
}

F_ItemInformation UInventoryManagementComponent::GetInventorySlotItem(int32 Index)
{
	return InventoryUI->InventorySlots[Index]->ItemInformation;
}

void UInventoryManagementComponent::IncreaseInventorySlots(int32 Amount)
{
	if (Amount <= 0) { return; }
	int32 LocalAmount = Amount;
	int32 LocalNewInventorySize = InventoryUI->InventorySlots.Num() + LocalAmount;
	int32 LocalSlotNumber = InventoryUI->InventorySlots.Num();
	int32 GridChildCount = InventoryUI->Inventory->InventoryGridPanel->GetChildrenCount() - 1;
	UWidget* LastIndex = InventoryUI->Inventory->InventoryGridPanel->GetChildAt(GridChildCount);
	UUniformGridSlot* LastSlot = Cast<UUniformGridSlot>(LastIndex->Slot);

	int32 LocalRow = 0;
	int32 LocalColumn = 0;
	if (LastIndex->IsValidLowLevel())
	{
		LocalRow = LastSlot->GetRow();
		LocalColumn = LastSlot->GetColumn() + 1;
	}
	int32 LocalLoopCount = 0;
	int32 LocalLoopMaxCount = FMathf::Max(FMathf::Ceil(LocalNewInventorySize / InventorySlotsPerRow) - 1, 0);
	for (int32 i = LocalRow; i < LocalLoopMaxCount; i++)
	{
		for (int32 j = LocalColumn; j < InventorySlotsPerRow; j++)
		{
			AddInventorySlot(i, j, LocalSlotNumber);
			LocalSlotNumber++;
			LocalLoopCount++;
			if (LocalLoopCount >= LocalAmount) { break; }
		}
		LocalColumn = 0;
		if (LocalLoopCount >= LocalAmount) { break; }
	}
}

void UInventoryManagementComponent::DecreaseInventorySlots(int32 Amount)
{
	if (Amount <= 0) { return; }
	int32 FirstIndex = InventoryUI->InventorySlots.Num() - Amount;
	int32 LastIndex = InventoryUI->InventorySlots.Num() - 1;
	TArray<int32> LocalAmountIndexes;
	for (int32 i = FirstIndex; i <= LastIndex; i++)
	{
		LocalAmountIndexes.Add(i);
	}
	for (int32 i = 0; i < LocalAmountIndexes.Last(); i++)
	{
		RemoveInventorySlot(LocalAmountIndexes[LocalAmountIndexes.Last() - i]);
	}
}

void UInventoryManagementComponent::AddInventorySlot(int32 Row, int32 Column, int32 Index)
{
	if (InventorySlotStyle == nullptr)
	{
		UE_LOG(LogTemp, Warning, TEXT("InventorySlotStyle is nullptr"));
		return;
	}
	int32 LocalRow = Row;
	int32 LocalColumn = Column;
	UInventorySlot* LocalSlotReference;
	if (InventoryUI->InventorySlots.Num() < Index)
	{
		UE_LOG(LogTemp, Warning, TEXT("InventorySlots if: %d"), InventoryUI->InventorySlots.Num());
		LocalSlotReference = InventoryUI->InventorySlots[Index];
		LocalSlotReference->ItemInformation = F_ItemInformation();
		UPanelSlot* slot = InventoryUI->Inventory->InventoryGridPanel->AddChild(LocalSlotReference);
		UUniformGridSlot* gridSlot = Cast<UUniformGridSlot>(slot);
		gridSlot->SetRow(LocalRow);
		gridSlot->SetColumn(LocalColumn);
		return;
	}
	UE_LOG(LogTemp, Warning, TEXT("InventorySlots: %d"), InventoryUI->InventorySlots.Num());

	LocalSlotReference = NewObject<UInventorySlot>(this, InventorySlotStyle);
	LocalSlotReference->Index = Index;
	InventoryUI->InventorySlots.Add(LocalSlotReference);
	UPanelSlot* slot = InventoryUI->Inventory->InventoryGridPanel->AddChild(LocalSlotReference);
	UUniformGridSlot* gridSlot = Cast<UUniformGridSlot>(slot);
	gridSlot->SetRow(LocalRow);
	gridSlot->SetColumn(LocalColumn);
	return;
}

void UInventoryManagementComponent::RemoveInventorySlot(int32 Index)
{
	int32 LocalIndex = Index;
	InventoryUI->InventorySlots.RemoveAt(LocalIndex);
	InventoryUI->Inventory->InventoryGridPanel->RemoveChildAt(LocalIndex - (uint8)E_EquipmentSlot::ES_TotalCount);

}

void UInventoryManagementComponent::RefreshInventorySlots()
{
	Client_ClearInventorySlotItems();
	TArray<F_InventoryItem> LocalInventoryItems;
	PlayerInventory->GetInventoryItems(LocalInventoryItems);
	for (int32 i = 0; i < LocalInventoryItems.Num(); i++)
	{
		if (LocalInventoryItems[i].StaticStruct())
		{
			Client_SetInventorySlotItem(i, ItemToItemInfo(LocalInventoryItems[i]));
		}
	}
	UpdateEquipedStats();
}
#pragma endregion

#pragma region Container
void UInventoryManagementComponent::LoadContainerSlots(F_ContainerInfo ContainerProperties, const TArray<F_ItemInformation> ItemInformation)
{
	UE_LOG(LogTemp, Warning, TEXT("LoadContainerSlots"));
	TArray<F_ItemInformation> LocalItemInformation = ItemInformation;
	InventoryUI->Container->ContainerName = ContainerProperties.Name;
	InventoryUI->Container->bIsStorageContainer = ContainerProperties.bIsStorageContainer;
	if (ContainerProperties.bIsStorageContainer)
	{
		CreateContainerSlots(ContainerProperties.StorageInventorySize, ContainerProperties.SlotsPerRow);
	}
	if (!ContainerProperties.bIsStorageContainer)
	{
		CreateContainerSlots(LocalItemInformation.Num(), ContainerProperties.SlotsPerRow);
	}
	if (LocalItemInformation.Num() > 0)
	{
		for (int32 i = 0; i < LocalItemInformation.Num(); i++)
		{
			UE_LOG(LogTemp, Warning, TEXT("Item: %s"), *LocalItemInformation[i].Name.ToString());
			SetContainerSlotItem(i, LocalItemInformation[i]);
		}
	}
	UE_LOG(LogTemp, Warning, TEXT("OpenContainerWindow"));
	OpenContainerWindow();
}

void UInventoryManagementComponent::CreateContainerSlots(int32 ContainerSize, uint8 SlotsPerRow)
{
	ClearContainerSlots();
	if (ContainerSize <= 0) { return; }
	int32 LocalContainerSize = ContainerSize;
	int32 LocalLoopCount = 0;
	bool bIsStorageContainer = InventoryUI->Container->bIsStorageContainer;
	int32 LocalSlotsPerRow = SlotsPerRow;
	int32 LastIndex = FMathf::Max(FMathf::Ceil(LocalContainerSize / LocalSlotsPerRow) - 1, 0);
	UE_LOG(LogTemp, Warning, TEXT("LastIndex: %d"), LastIndex);
	for (int32 i = 0; i <= LastIndex; i++)
	{
		for (int32 j = 0; j <= LocalSlotsPerRow - 1; j++)
		{
			AddContainerSlot(i, j, LocalLoopCount, bIsStorageContainer);
			LocalLoopCount++;
			UE_LOG(LogTemp, Warning, TEXT("LocalLoopCount: %d"), LocalLoopCount);
			if (LocalLoopCount == LocalContainerSize) { break; }
		}
	}
}

void UInventoryManagementComponent::ClearContainerSlots()
{
	InventoryUI->Container->ContainerSlots.Empty();
	InventoryUI->Container->GridPanel->ClearChildren();
}

void UInventoryManagementComponent::SetContainerSlotItem(int32 Index, F_ItemInformation Item)
{
	int32 LocalIndex = Index;
	InventoryUI->Container->ContainerSlots[LocalIndex]->ItemInformation = Item;
	if (InventoryUI->Container->bIsStorageContainer) { return; }
	UE_LOG(LogTemp, Warning, TEXT("Hiding Slot"));
	if (Item.Icon != nullptr) { return; }
	InventoryUI->Container->GridPanel->GetChildAt(LocalIndex)->SetVisibility(ESlateVisibility::Collapsed);
}

void UInventoryManagementComponent::ClearContainerSlotItem(int32 Index)
{
	int32 LocalIndex = Index;
	InventoryUI->Container->ContainerSlots[LocalIndex]->ItemInformation = F_ItemInformation();
	if (InventoryUI->Container->bIsStorageContainer) { return; }
	InventoryUI->Container->GridPanel->GetChildAt(LocalIndex)->SetVisibility(ESlateVisibility::Collapsed);
}

void UInventoryManagementComponent::SetViewersContainerSlot(int32 Index, F_ItemInformation Item)
{
	int32 LocalIndex = Index;
	F_ItemInformation LocalItem = Item;
	TArray<APlayerState*> LocalViewers;
	if (CurrentContainer->Implements<UInventoryInterface>())
	{
		IInventoryInterface::Execute_GetPlayersViewing(CurrentContainer, LocalViewers);
	}
	if (LocalViewers.Num() <= 0) { return; }
	for (int32 i = 0; i < LocalViewers.Num(); i++)
	{
		AAdventureGamePlayerController* LocalPlayerController = Cast<AAdventureGamePlayerController>(LocalViewers[i]->GetOwner());
		if (LocalPlayerController != nullptr)
		{
			LocalPlayerController->InventoryManagementComponent->Client_SetContainerSlotItem(LocalIndex, LocalItem);
		}
	}
}

void UInventoryManagementComponent::ClearViewersContainerSlot(int32 Index)
{
	int32 LocalIndex = Index;
	TArray<APlayerState*> LocalViewers;

	if (!CurrentContainer->Implements<UInventoryInterface>()) { return; }
	IInventoryInterface::Execute_GetPlayersViewing(CurrentContainer, LocalViewers);

	for (int32 i = 0; i < LocalViewers.Num(); i++)
	{
		AAdventureGamePlayerController* LocalPlayerController = Cast<AAdventureGamePlayerController>(LocalViewers[i]->GetOwner());
		if (LocalPlayerController->IsValidLowLevel())
		{
			LocalPlayerController->InventoryManagementComponent->Client_ClearContainerSlotItem(LocalIndex);
		}
	}
	if (IInventoryInterface::Execute_GetCanStoreItems(CurrentContainer)) { return; }
	UInventoryComponent* LocalInventory;
	IInventoryInterface::Execute_GetContainerInventory(CurrentContainer, LocalInventory);
	if (LocalInventory->GetInventoryItemCount() > 0) { return; }
	IInventoryInterface::Execute_ContainerLooted(CurrentContainer);
}

void UInventoryManagementComponent::AddContainerSlot(int32 Row, int32 Column, int32 Slot, bool bIsStorage)
{
	bool LocalbIsStorage = bIsStorage;
	UContainerSlot* LocalSlotReference;
	LocalSlotReference = NewObject<UContainerSlot>(this, ContainerSlotStyle);
	//UE_LOG(LogTemp, Warning, TEXT("Slot: %d"), Slot);
	LocalSlotReference->Index = Slot;
	UPanelSlot* slot = InventoryUI->Container->GridPanel->AddChild(LocalSlotReference);

	UGridSlot* gridSlot = Cast<UGridSlot>(slot);
	gridSlot->SetRow(Row);
	gridSlot->SetColumn(Column);

	int32 LocalIndex = InventoryUI->Container->ContainerSlots.Add(LocalSlotReference);

	InventoryUI->Container->ContainerSlots[LocalIndex]->bIsStorageSlot = LocalbIsStorage;
}

#pragma endregion

#pragma region Hotbar
void UInventoryManagementComponent::GetHotbarSlotItem(int32 Index, F_ItemInformation& Item)
{
	F_ItemInformation LocalItem = Item;
	InventoryUI->Hotbar->HotbarSlots[Index]->ItemInformation = LocalItem;
	Item = LocalItem;
}

void UInventoryManagementComponent::SetHotbarSlotItem(int32 Index, F_ItemInformation Item)
{
	InventoryUI->Hotbar->HotbarSlots[Index]->ItemInformation = Item;
}

void UInventoryManagementComponent::ClearHotbarSlotItem(int32 Index)
{
	InventoryUI->Hotbar->HotbarSlots[Index]->ItemInformation = F_ItemInformation();
}

void UInventoryManagementComponent::MoveHotbarSlotItem(int32 Index, int32 NewIndex, bool bFromInventory, bool bFromHotbar)
{
	int32 LocalIndex = Index;
	int32 LocalNewIndex = NewIndex;
	F_ItemInformation LocalItemInfo = F_ItemInformation();
	if (bFromInventory)
	{
		SetHotbarSlotItem(NewIndex, GetInventorySlotItem(Index));
		return;
	}
	if (bFromHotbar)
	{

		GetHotbarSlotItem(Index, LocalItemInfo);
		F_ItemInformation LocalSwapItemInfo = F_ItemInformation();
		GetHotbarSlotItem(NewIndex, LocalSwapItemInfo);
		if (LocalSwapItemInfo.Icon->IsValidLowLevel())
		{
			ClearHotbarSlotItem(Index);
			SetHotbarSlotItem(NewIndex, LocalItemInfo);
			SetHotbarSlotItem(Index, LocalSwapItemInfo);
			return;
		}
		SetHotbarSlotItem(NewIndex, LocalItemInfo);
		ClearHotbarSlotItem(Index);
	}
}

void UInventoryManagementComponent::UseHotbarSlot(int32 Index)
{
	int32 LocalIndex = Index;
	bool bLocalSuccess = false;
	F_ItemInformation LocalItemInfo = F_ItemInformation();
	GetHotbarSlotItem(Index, LocalItemInfo);
	if (LocalItemInfo.Icon->IsValidLowLevel())
	{
		for (int32 i = 0; i < InventoryUI->InventorySlots.Num(); i++)
		{
			if (InventoryUI->InventorySlots[i]->ItemInformation.ID == LocalItemInfo.ID)
			{
				LocalIndex = i;
				bLocalSuccess = true;
				break;
			}
		}
		if (bLocalSuccess)
		{
			Server_UseInventoryItem(LocalIndex);
		}
	}
}

#pragma endregion

#pragma region Stacks
int32 UInventoryManagementComponent::FindAndAddAmountToStacks(UInventoryComponent* Inventory, FName name, int32 Amount)
{
	UInventoryComponent* LocalInventory = Inventory;
	FName LocalItemID = name;
	int32 LocalAmount = Amount;
	for (int32 i = 0; i < Inventory->Inventory.Num(); i++)
	{
		if (Inventory->Inventory[i].ID == name)
		{
			LocalAmount = AddItemToStack(Inventory, i, LocalAmount);
			if (LocalAmount == 0)
			{
				return 0;
			}
		}
	}
	return LocalAmount;
}

int32 UInventoryManagementComponent::AddItemToStack(UInventoryComponent* Inventory, int32 index, int32 Amount)
{
	UInventoryComponent* LocalInventory = Inventory;
	int32 LocalIndex = index;
	int32 LocalAmount = Amount;
	int32 LocalRemainingAmount = LocalAmount;
	F_InventoryItem LocalInventoryItem = LocalInventory->GetInventoryItem(LocalIndex);
	if (LocalInventoryItem.Amount < LocalInventoryItem.MaxStackSize)
	{
		int32 freeSpace = LocalInventoryItem.MaxStackSize - LocalInventoryItem.Amount;
		if (LocalAmount <= freeSpace)
		{
			LocalRemainingAmount = 0;
			F_InventoryItem outItem = AddToItemAmount(LocalInventoryItem, LocalAmount);
			AddItem(LocalInventory, outItem, LocalAmount);
			return LocalRemainingAmount;
		}
		LocalRemainingAmount = LocalAmount - freeSpace;
		F_InventoryItem outItem = AddToItemAmount(LocalInventoryItem, freeSpace);
		AddItem(LocalInventory, outItem, freeSpace);
		return LocalRemainingAmount;
	}
	return LocalRemainingAmount;
}

F_InventoryItem UInventoryManagementComponent::SetItemAmount(F_InventoryItem Item, int32 Amount)
{
	Item.Amount = Amount;
	return Item;
}

F_InventoryItem UInventoryManagementComponent::AddToItemAmount(F_InventoryItem Item, int32 Amount)
{
	Item.Amount += Amount;
	return Item;
}

void UInventoryManagementComponent::RemoveFromItemAmount(F_InventoryItem Item, int32 Amount, bool& bWasFullAmountRemoved, F_InventoryItem& OutInventoryItem, int32& AmountRemoved)
{
	if (Amount >= Item.Amount)
	{
		AmountRemoved = Item.Amount;
		OutInventoryItem = F_InventoryItem();
		bWasFullAmountRemoved = true;
		return;
	}
	int32 LocalAmountRemoved = Amount;
	F_InventoryItem LocalItem = SetItemAmount(Item, Item.Amount - LocalAmountRemoved);
	OutInventoryItem = LocalItem;
	AmountRemoved = LocalAmountRemoved;
	bWasFullAmountRemoved = false;
}

#pragma endregion

#pragma region Inventory
void UInventoryManagementComponent::AddItem(UInventoryComponent* Inventory, F_InventoryItem Item, int32 Index)
{
	
	//UE_LOG(LogTemp, Warning, TEXT("AddItem"));
	int32 LocalIndex = Index;
	if (PlayerInventory == Inventory)
	{
		//UE_LOG(LogTemp, Warning, TEXT("AddItem PlayerInventory"));
		PlayerInventory->SetInventoryItem(LocalIndex, Item);
		F_ItemInformation ItemInformation = ItemToItemInfo(Item);
		Client_SetInventorySlotItem(LocalIndex, ItemInformation);
		return;
	}
	else
	{
		//UE_LOG(LogTemp, Warning, TEXT("AddItem OtherInventory"));
		Inventory->SetInventoryItem(LocalIndex, Item);
		F_ItemInformation ItemInformation = ItemToItemInfo(Item);
		SetViewersContainerSlot(LocalIndex, ItemInformation);
	}
}

void UInventoryManagementComponent::RemoveItem(UInventoryComponent* Inventory, int32 Index)
{
	//UE_LOG(LogTemp, Warning, TEXT("RemoveItem %d"),Index);
	int32 LocalIndex = Index;	
	if (PlayerInventory == Inventory)
	{
		PlayerInventory->SetInventoryItem(LocalIndex, F_InventoryItem());
		Client_ClearInventorySlot(LocalIndex);
		return;
	}
	Inventory->SetInventoryItem(LocalIndex, F_InventoryItem());
	ClearViewersContainerSlot(LocalIndex);
}

void UInventoryManagementComponent::MoveItem(UInventoryComponent* Inventory, int32 Index, UInventoryComponent* NewInventory, int32 NewIndex)
{

	F_InventoryItem LocalItem;
	if ((Inventory == NewInventory) && (Index == NewIndex))
	{
		return;
	}
	UInventoryComponent* LocalInventory = Inventory;
	int32 LocalIndex = Index;
	UInventoryComponent* LocalNewInventory = NewInventory;
	int32 LocalNewIndex = NewIndex;
	if (!CanContainerStoreItems(LocalNewInventory)) { return; }

	LocalItem = LocalInventory->GetInventoryItem(LocalIndex);

	if (LocalItem.ItemType == E_ItemType::IT_Curency)
	{
		AddGold(LocalItem.Amount);
		RemoveItem(LocalInventory, LocalIndex);
	}

	F_InventoryItem LocalNewInventoryItem = LocalNewInventory->GetInventoryItem(LocalNewIndex);
	if (!ItemIsValid(LocalNewInventoryItem))
	{
		AddItem(LocalNewInventory, LocalItem, LocalNewIndex);
		RemoveItem(LocalInventory, LocalIndex);
		return;
	}
	F_InventoryItem LocalSwapItem = LocalNewInventoryItem;
	if (ItemIsSame(LocalItem, LocalSwapItem) && ItemIsStackable(LocalSwapItem) && ItemFreeStackSpace(LocalSwapItem) > 0)
	{
		int32 AmountRemaining = AddItemToStack(LocalNewInventory, LocalNewIndex, ItemAmount(LocalItem));
		if (AmountRemaining > 0)
		{
			F_InventoryItem LocalItemRemaining = SetItemAmount(LocalItem, AmountRemaining);
			AddItem(LocalInventory, LocalItemRemaining, LocalIndex);
			return;
		}
		RemoveItem(LocalInventory, LocalIndex);
		return;
	}

}

void UInventoryManagementComponent::DropItem(UInventoryComponent* Inventory, int32 Index)
{
	UInventoryComponent* LocalInventory = Inventory;
	int32 LocalIndex = Index;
	F_InventoryItem LocalItem = LocalInventory->GetInventoryItem(LocalIndex);
	if (LocalItem.bIsDropable)
	{
		UE_LOG(LogTemp, Warning, TEXT("Dropping Item"));
		FTransform DropTransform;
		RandomizeDropLocation(DropTransform);
		FName LocalID;
		int32 LocalAmount;
		FName LocalName;
		ItemToWorldItem(LocalItem, LocalID, LocalAmount, LocalName);
		AWorldActor* DroppedItem = GetWorld()->SpawnActorDeferred<AWorldActor>(WorldActorStyle, DropTransform);
		DroppedItem->ID = LocalID;
		DroppedItem->Amount = LocalAmount;
		UGameplayStatics::FinishSpawningActor(DroppedItem, DropTransform);
		if (bIsSinglePlayer)
		{
			FVector Torque = FVector(FMath::RandRange(-100, 100), FMath::RandRange(-100, 100), FMath::RandRange(-100, 100));
			DroppedItem->StaticMesh->AddTorqueInDegrees(Torque);
		}
		RemoveItem(LocalInventory, LocalIndex);
		return;
	}
	UE_LOG(LogTemp, Warning, TEXT("Destroying Item"));
	RemoveItem(LocalInventory, LocalIndex);
}

void UInventoryManagementComponent::HasItem(UInventoryComponent* Inventory, FName ItemID, bool& bHasItem, int32& InventorySlot)
{
	FName LocalItemID = ItemID;
	bool bLocalSuccess = false;
	int32 LocalInventorySlot = 0;
	for (int32 i = 0; i < Inventory->Inventory.Num(); i++)
	{
		if (Inventory->Inventory[i].ID == LocalItemID)
		{
			bLocalSuccess = true;
			LocalInventorySlot = i;
			break;
		}
	}
	bHasItem = bLocalSuccess;
	InventorySlot = LocalInventorySlot;
}

void UInventoryManagementComponent::AddGold(int32 amount)
{
	Curency += amount;
}

void UInventoryManagementComponent::SplitItem(UInventoryComponent* Inventory, int32 Index, UInventoryComponent* ToInventory, int32 NewIndex, int32 Amount)
{
	if ((Inventory == ToInventory) && (Index == NewIndex)) { return; }
	int32 LocalSplitAmount = Amount;
	UInventoryComponent* LocalFromInventory = Inventory;
	int32 LocalFromIndex = Index;
	UInventoryComponent* LocalToInventory = ToInventory;
	int32 LocalToIndex = NewIndex;
	if (!CanContainerStoreItems(LocalToInventory)) { return; }
	F_InventoryItem LocalItem = LocalFromInventory->GetInventoryItem(LocalFromIndex);
	if ((LocalItem.Amount == LocalSplitAmount) || (!LocalItem.bStackable))
	{
		MoveItem(LocalFromInventory, LocalFromIndex, LocalToInventory, LocalToIndex);
		return;
	}
	F_InventoryItem LocalNewItem = SetItemAmount(LocalItem, LocalSplitAmount);
	if (ItemIsValid(LocalNewItem))
	{
		F_InventoryItem LocalSwapInventoryItem = LocalNewItem;
		if (ItemIsSame(LocalItem, LocalSwapInventoryItem) && ItemIsStackable(LocalSwapInventoryItem) && ItemFreeStackSpace(LocalSwapInventoryItem) > 0)
		{
			int32 AmountToRemove = LocalSplitAmount - AddItemToStack(LocalToInventory, LocalToIndex, LocalSplitAmount);
			bool bWasFullAmountRemoved = false;
			F_InventoryItem OutInventoryItem;
			int32 outAmount;
			RemoveFromItemAmount(LocalItem, AmountToRemove, bWasFullAmountRemoved, OutInventoryItem, outAmount);
			bWasFullAmountRemoved ? RemoveItem(LocalFromInventory, LocalFromIndex) : AddItem(LocalFromInventory, OutInventoryItem, LocalFromIndex);
			return;
		}
		UE_LOG(LogTemp, Warning, TEXT("Can Not Swap While Splitting"));
		return;
	}
	int32 AmountToRemove = LocalSplitAmount;
	bool bWasFullAmountRemoved = false;
	F_InventoryItem OutInventoryItem;
	int32 outAmount;
	RemoveFromItemAmount(LocalItem, AmountToRemove, bWasFullAmountRemoved, OutInventoryItem, outAmount);
	F_InventoryItem NewInventoryItem = SetItemAmount(LocalItem, outAmount);
	AddItem(LocalToInventory, NewInventoryItem, LocalToIndex);
	bWasFullAmountRemoved ? RemoveItem(LocalFromInventory, LocalFromIndex) : AddItem(LocalFromInventory, OutInventoryItem, LocalFromIndex);
}

void UInventoryManagementComponent::IncreaseInventorySize(UInventoryComponent* Inventory, int32 Amount)
{
	if (Amount <= 0) { return; }
	IncreaseInventorySize(Inventory, Amount);
	if (PlayerInventory != Inventory) { return; }
	Client_IncreaseInventorySlots(Amount);
	InventoryCapacity = Amount + InventoryCapacity;
}

void UInventoryManagementComponent::DecreaseInventorySize(UInventoryComponent* Inventory, int32 Amount)
{
	if (Amount <= 0) { return; }
	UInventoryComponent* LocalInventory = Inventory;
	int32 LocalAmount = 0;
	if (PlayerInventory == LocalInventory)
	{
		LocalAmount = Amount;
		UEquipmentInventoryComponent* EquipmentInventoryComponent = Cast<UEquipmentInventoryComponent>(LocalInventory);
		if (EquipmentInventoryComponent)
		{
			if (CheckSlotsForItems(LocalInventory, LocalAmount))
			{
				UE_LOG(LogTemp, Warning, TEXT("You Must Remove Items From The Last %d Slots"), LocalAmount);
				return;
			}
			if ((LocalInventory->Inventory.Num() - LocalAmount) >= (uint8)E_EquipmentSlot::ES_TotalCount)
			{
				DecreaseInventorySize(LocalInventory, LocalAmount);
				Client_DecreaseInventorySlots(LocalAmount);
				InventoryCapacity = InventoryCapacity - LocalAmount;
				return;
			}
		}
	}
	DecreaseInventorySize(LocalInventory, LocalAmount);
	InventoryCapacity = InventoryCapacity - LocalAmount;
}

bool UInventoryManagementComponent::CheckSlotsForItems(UInventoryComponent* Inventory, int32 Amount)
{
	UInventoryComponent* LocalInventory = Inventory;
	int32 LocalFirstIndex = LocalInventory->Inventory.Num() - Amount;
	int32 LocalLastIndex = LocalInventory->Inventory.Num() - 1;
	bool bLocalSuccess = false;
	for (int32 i = LocalFirstIndex; i <= LocalLastIndex; i++)
	{
		if (ItemIsValid(LocalInventory->GetInventoryItem(i)))
		{
			bLocalSuccess = true;
			break;
		}
	}
	return bLocalSuccess;
}

#pragma endregion

#pragma region Container
void UInventoryManagementComponent::UseContainer(AActor* Container)
{
	if (Container->Implements<UInventoryInterface>())
	{
		CurrentContainer == Container ? Server_CloseContainer() : OpenContainer(Container);
	}
}

void UInventoryManagementComponent::CloseContainer()
{
	UE_LOG(LogTemp, Warning, TEXT("Close Container"))
		TArray<APlayerState*> LocalPlayerStates;
	IInventoryInterface::Execute_GetPlayersViewing(CurrentContainer, LocalPlayerStates);
	AAdventureGamePlayerController* LocalPlayerController = Cast<AAdventureGamePlayerController>(GetOwner());
	if (LocalPlayerController)
	{
		LocalPlayerStates.Remove(LocalPlayerController->PlayerState);
	}
	CurrentContainer = nullptr;
	ContainerInventory = nullptr;
	Client_CloseContainer();
}

void UInventoryManagementComponent::OpenContainer(AActor* Container)
{
	UE_LOG(LogTemp, Warning, TEXT("Open Container"))
		TArray<F_ItemInformation> LocalItemInformation;
	if (Container->Implements<UInventoryInterface>())
	{
		CurrentContainer = Container;
		FName Name;
		uint8 SlotsPerRow;
		bool bIsStorageContainer;
		int32 LocalInventorySize;
		IInventoryInterface::Execute_GetContainerProperties(Container, Name, SlotsPerRow, bIsStorageContainer, LocalInventorySize);
		F_ContainerInfo ContainerInfo = F_ContainerInfo();
		ContainerInfo.Name = Name;
		ContainerInfo.SlotsPerRow = SlotsPerRow;
		ContainerInfo.bIsStorageContainer = bIsStorageContainer;
		ContainerInfo.StorageInventorySize = InventoryCapacity;
		IInventoryInterface::Execute_GetContainerInventory(Container, ContainerInventory);

		for (int32 i = 0; i < ContainerInventory->Inventory.Num(); i++)
		{
			UE_LOG(LogTemp, Warning, TEXT("Container Inventory Item %d"), i);
			LocalItemInformation.Add(ItemToItemInfo(ContainerInventory->Inventory[i]));
		}
		UE_LOG(LogTemp, Warning, TEXT("Client Open Container"))
			Client_OpenContainer(ContainerInfo, LocalItemInformation);
	}
}

void UInventoryManagementComponent::UseContainerItem(int32 Index)
{
	int32 LocalIndex = Index;
	F_InventoryItem LocalItem = ContainerInventory->GetInventoryItem(LocalIndex);
	bool bSuccess = false;
	F_InventoryItem OutItem;
	TryToAddItemToInventory(LocalItem, PlayerInventory, bSuccess, OutItem);
	if (bSuccess)
	{
		RemoveItem(ContainerInventory, LocalIndex);
		return;
	}
	AddItem(ContainerInventory, OutItem, LocalIndex);
}

#pragma endregion

#pragma region Items
void UInventoryManagementComponent::UseInventoryItem(int32 Index)
{
	int32 LocalIndex = Index;
	F_InventoryItem LocalItem = PlayerInventory->GetInventoryItem(LocalIndex);
	if (!CurrentContainer->Implements<UInventoryInterface>()) { return; }
	if (CurrentContainer->IsValidLowLevel() && IInventoryInterface::Execute_GetCanStoreItems(CurrentContainer))
	{
		switch (LocalItem.ItemType)
		{
		case E_ItemType::IT_Equipment:
		{
			if (LocalIndex < (uint8)E_EquipmentSlot::ES_TotalCount)
			{
				UseEquipmentItem(LocalIndex, LocalItem, ContainerInventory);
				break;
			}
			bool bSuccess = false;
			F_InventoryItem OutItem;
			TryToAddItemToInventory(LocalItem, ContainerInventory, bSuccess, OutItem);
			if (bSuccess)
			{
				RemoveItem(PlayerInventory, LocalIndex);
				break;
			}
			AddItem(PlayerInventory, OutItem, LocalIndex);
			break;
		}
		case E_ItemType::IT_Consumable:
		{
			bool bSuccess = false;
			F_InventoryItem OutItem;
			TryToAddItemToInventory(LocalItem, ContainerInventory, bSuccess, OutItem);
			if (bSuccess)
			{
				RemoveItem(PlayerInventory, LocalIndex);
				break;
			}
			AddItem(PlayerInventory, OutItem, LocalIndex);
			break;
		}
		case E_ItemType::IT_Misc:
		{
			bool bSuccess = false;
			F_InventoryItem OutItem;
			TryToAddItemToInventory(LocalItem, ContainerInventory, bSuccess, OutItem);
			if (bSuccess)
			{
				RemoveItem(PlayerInventory, LocalIndex);
				break;
			}
			AddItem(PlayerInventory, OutItem, LocalIndex);
			break;
		}
		case E_ItemType::IT_Curency:
		{
			bool bSuccess = false;
			F_InventoryItem OutItem;
			TryToAddItemToInventory(LocalItem, ContainerInventory, bSuccess, OutItem);
			if (bSuccess)
			{
				RemoveItem(PlayerInventory, LocalIndex);
				break;
			}
			AddItem(PlayerInventory, OutItem, LocalIndex);
			break;
		}
		}
	}
}

void UInventoryManagementComponent::UseEquipmentItem(int32 Index, F_InventoryItem InventoryItem, UInventoryComponent* ToInventory)
{
	int32 LocalIndex = Index;
	F_InventoryItem LocalItem = InventoryItem;
	UInventoryComponent* LocalInventory = ToInventory;
	if (LocalIndex < (uint8)E_EquipmentSlot::ES_TotalCount)
	{
		int32 OutIndex;
		bool bSuccess = false;
		LocalInventory->GetEmptyInventorySpace(OutIndex, bSuccess);
		if (bSuccess) { UnequipItem(PlayerInventory, LocalIndex, LocalInventory, OutIndex); }
		return;
	}
	E_EquipmentSlotType slotType = ItemEquipSlot(LocalItem);
	int32 InventorySlot;
	bool bFound = false;
	GetEmptyEquipmentSlotByType(slotType, bFound, InventorySlot);
	bFound ? Server_EquipFromInventory(LocalIndex, InventorySlot) : Server_EquipFromInventory(LocalIndex, GetEquipmentSlotByType(slotType));
}

void UInventoryManagementComponent::UseConsumableItem(int32 Index, F_InventoryItem InventoryItem)
{
	UE_LOG(LogTemp, Warning, TEXT("Use Consumable Item"));
	int32 LocalIndex = Index;
	F_InventoryItem LocalItem = InventoryItem;
	int32 LocalHealth = LocalItem.Health;
	float Duration = LocalItem.Duration;
	AAdventureGamePlayerController* PlayerController = Cast<AAdventureGamePlayerController>(GetOwner());
	if (PlayerController->ServerSethealth(LocalHealth, Duration))
	{
		bool bOutWasFullAmountRemoved = false;
		int32 OutAmountRemoved;
		F_InventoryItem OutinventoryItem;
		RemoveFromItemAmount(LocalItem, 1, bOutWasFullAmountRemoved, OutinventoryItem, OutAmountRemoved);
		bOutWasFullAmountRemoved ? RemoveItem(PlayerInventory, LocalIndex) : AddItem(PlayerInventory, OutinventoryItem, LocalIndex);
	}
}

#pragma endregion

#pragma region Equipment
void UInventoryManagementComponent::EquipItem(UInventoryComponent* Inventory, int32 Index, UInventoryComponent* ToInventory, int32 NewIndex)
{
	UE_LOG(LogTemp, Warning, TEXT("Equip Item"));
	if (Inventory == ToInventory && Index == NewIndex) { return; }
	UInventoryComponent* LocalFromInventory = Inventory;
	int32 LocalFromIndex = Index;
	UInventoryComponent* LocalToInventory = ToInventory;
	int32 LocalToIndex = NewIndex;
	F_InventoryItem LocalItem = LocalFromInventory->GetInventoryItem(LocalFromIndex);
	E_EquipmentSlotType LocalSlotType = ItemEquipSlot(LocalItem);
	F_InventoryItem LocalSwapInventoryItem;
	if (LocalItem.ItemType == E_ItemType::IT_Equipment)
	{
		UE_LOG(LogTemp, Warning, TEXT("Item is Equipment"));
		if (GetEquipmentTypeBySlot(LocalToIndex) == LocalSlotType)
		{
			UE_LOG(LogTemp, Warning, TEXT("Equipment Slot Matches"));
			LocalSwapInventoryItem = LocalToInventory->GetInventoryItem(LocalToIndex);
			if (ItemIsValid(LocalSwapInventoryItem))
			{
				UE_LOG(LogTemp, Warning, TEXT("Swap Item is Valid"));
				if (CanContainerStoreItems(LocalFromInventory))
				{
					UE_LOG(LogTemp, Warning, TEXT("Container Can Store Items"));
					AddItem(LocalToInventory, LocalItem, LocalToIndex);
					AddItem(LocalFromInventory, LocalSwapInventoryItem, LocalFromIndex);
					UpdateEquipedStats();
					return;
				}
			}
			UE_LOG(LogTemp, Warning, TEXT("Item Invallid"));
			AddItem(LocalToInventory, LocalItem, LocalToIndex);
			RemoveItem(LocalFromInventory, LocalFromIndex);
			UpdateEquipedStats();
			return;
		}
		UE_LOG(LogTemp, Warning, TEXT("Equipment Slot Does Not Match"));
	}
	UE_LOG(LogTemp, Warning, TEXT("Item is Not Equipment"));
}

void UInventoryManagementComponent::UnequipItem(UInventoryComponent* Inventory, int32 Index, UInventoryComponent* ToInventory, int32 NewIndex)
{
	UE_LOG(LogTemp, Warning, TEXT("Unequip Item"));
	if (Inventory == ToInventory && Index == NewIndex) { return; }
	UInventoryComponent* LocalFromInventory = Inventory;
	int32 LocalFromIndex = Index;
	UInventoryComponent* LocalToInventory = ToInventory;
	int32 LocalToIndex = NewIndex;
	F_InventoryItem LocalItem = LocalFromInventory->GetInventoryItem(LocalFromIndex);
	E_EquipmentSlotType LocalSlotType = ItemEquipSlot(LocalItem);
	F_InventoryItem LocalSwapInventoryItem = LocalToInventory->GetInventoryItem(LocalToIndex);
	if (ItemIsValid(LocalSwapInventoryItem))
	{
		UE_LOG(LogTemp, Warning, TEXT("Swap Item is Valid"));
		if (CanContainerStoreItems(LocalToInventory))
		{
			if (LocalSwapInventoryItem.ItemType == E_ItemType::IT_Equipment)
			{
				if (GetEquipmentTypeBySlot(LocalFromIndex) == LocalSlotType)
				{
					AddItem(LocalToInventory, LocalItem, LocalToIndex);
					AddItem(LocalFromInventory, LocalSwapInventoryItem, LocalFromIndex);
					UpdateEquipedStats();
					return;
				}
				UE_LOG(LogTemp, Warning, TEXT("Item is not equipable in that slot"));
				return;
			}
			UE_LOG(LogTemp, Warning, TEXT("Item is not equipable"));
			return;
		}
		UE_LOG(LogTemp, Warning, TEXT("Container Cannot Store Items"));
		return;
	}
	UEquipmentInventoryComponent* LocalEquipmentInventory = Cast<UEquipmentInventoryComponent>(LocalToInventory);
	if (LocalEquipmentInventory)
	{
		UE_LOG(LogTemp, Warning, TEXT("Equipment Inventory Valid"));
		if (LocalToIndex < (uint8)E_EquipmentSlot::ES_TotalCount)
		{
			if (GetEquipmentTypeBySlot(LocalToIndex) == LocalSlotType)
			{
				AddItem(LocalToInventory, LocalItem, LocalToIndex);
				RemoveItem(LocalFromInventory, LocalFromIndex);
				UpdateEquipedStats();
				return;
			}
			UE_LOG(LogTemp, Warning, TEXT("Item is not equipable in that slot"));
			return;
		}
		UE_LOG(LogTemp, Warning, TEXT("Moving item to Inventory Slot"));
		AddItem(LocalToInventory, LocalItem, LocalToIndex);
		RemoveItem(LocalFromInventory, LocalFromIndex);
		UpdateEquipedStats();
		return;
	}
	UInventoryComponent* LocalInventory = Cast<UInventoryComponent>(LocalToInventory);
	if (LocalInventory)
	{
		UE_LOG(LogTemp, Warning, TEXT("Inventory Valid"));
			AddItem(LocalToInventory, LocalItem, LocalToIndex);
			RemoveItem(LocalFromInventory, LocalFromIndex);
			UpdateEquipedStats();
			return;

	}
	UE_LOG(LogTemp, Warning, TEXT("Inventory Slot Invalid"));
}

void UInventoryManagementComponent::UpdateEquipedStats()
{
	int32 LocalDamage = 0;
	int32 LocalArmor = 0;
	int32 LocalStrength = 0;
	int32 LocalDexterity = 0;
	int32 LocalIntelligence = 0;
	for (int32 i = 0; i < (uint8)E_EquipmentSlot::ES_TotalCount; i++)
	{
		F_InventoryItem LocalItem = PlayerInventory->GetInventoryItem(i);
		if (ItemIsValid(LocalItem))
		{
			LocalDamage += LocalItem.Damage;
			LocalArmor += LocalItem.Armor;
			LocalStrength += LocalItem.Strength;
			LocalDexterity += LocalItem.Dexterity;
			LocalIntelligence += LocalItem.Intelligence;
		}

	}
	Damage = LocalDamage;
	Armour = LocalArmor;
	Strength = LocalStrength;
	Dexterity = LocalDexterity;
	Intelligence = LocalIntelligence;
}

#pragma endregion

#pragma region public
E_EquipmentSlotType UInventoryManagementComponent::GetEquipmentTypeBySlot(int32 Index)
{

	switch (Index)
	{
	case 0:
		return E_EquipmentSlotType::EST_Head;
		break;
	case 1:
		return E_EquipmentSlotType::EST_Neck;
		break;
	case 2:
		return E_EquipmentSlotType::EST_Torso;
		break;
	case 3:
		return E_EquipmentSlotType::EST_LeftShoulder;
		break;
	case 4:
		return E_EquipmentSlotType::EST_RightShoulder;
		break;
	case 5:
		return E_EquipmentSlotType::EST_Pelvis;
		break;
	case 6:
		return E_EquipmentSlotType::EST_Belly;
		break;
	case 7:
		return E_EquipmentSlotType::EST_LeftUpperArm;
		break;
	case 8:
		return E_EquipmentSlotType::EST_RightUpperArm;
		break;
	case 9:
		return E_EquipmentSlotType::EST_LeftLowerArm;
		break;
	case 10:
		return E_EquipmentSlotType::EST_RightLowerArm;
		break;
	case 11:
		return E_EquipmentSlotType::EST_LeftHand;
		break;
	case 12:
		return E_EquipmentSlotType::EST_RightHand;
		break;
	case 13:
		return E_EquipmentSlotType::EST_LeftUpperLeg;
		break;
	case 14:
		return E_EquipmentSlotType::EST_RightUpperLeg;
		break;
	case 15:
		return E_EquipmentSlotType::EST_LeftLowerLeg;
		break;
	case 16:
		return E_EquipmentSlotType::EST_RightLowerLeg;
		break;
	case 17:
		return E_EquipmentSlotType::EST_LeftFoot;
		break;
	case 18:
		return E_EquipmentSlotType::EST_RightFoot;
		break;
	case 19:
		return E_EquipmentSlotType::EST_LeftToes;
		break;
	case 20:
		return E_EquipmentSlotType::EST_RightToes;
		break;
	case 21:
		return E_EquipmentSlotType::EST_Weapon;
		break;
	case 22:
		return E_EquipmentSlotType::EST_Accessory;
		break;
	case 23:
		return E_EquipmentSlotType::EST_Module;
		break;
	case 24:
		return E_EquipmentSlotType::EST_Upgrade;
		break;
	case 25:
		return E_EquipmentSlotType::EST_Misc;
		break;
	default:
		return E_EquipmentSlotType::EST_Misc;
		break;
	}

}

int32 UInventoryManagementComponent::GetEquipmentSlotByType(E_EquipmentSlotType Type)
{
	E_EquipmentSlotType LocalType = Type;
	int32 LocalInventorySlot = 0;
	for (int32 i = 0; i < (uint8)E_EquipmentSlot::ES_TotalCount; i++)
	{
		if (GetEquipmentTypeBySlot(i) == LocalType)
		{
			LocalInventorySlot = i;
			break;
		}
	}
	return LocalInventorySlot;
}

void UInventoryManagementComponent::GetEmptyEquipmentSlotByType(E_EquipmentSlotType Type, bool& bFound, int32& Index)
{
	E_EquipmentSlotType LocalType = Type;
	bool LocalFound = false;
	int32 LocalIndex = 0;
	for (int32 i = 0; i < (uint8)E_EquipmentSlot::ES_TotalCount; i++)
	{
		LocalIndex = i;
		if (GetEquipmentTypeBySlot(i) == LocalType && !ItemIsValid(PlayerInventory->GetInventoryItem(i)))
		{
			LocalFound = true;
			LocalIndex = i;
			break;
		}
	}
	bFound = LocalFound;
	Index = LocalIndex;
}

bool UInventoryManagementComponent::CanContainerStoreItems(UInventoryComponent* Inventory)
{
	if (CurrentContainer == nullptr) { return true; }
	if (CurrentContainer->Implements<UInventoryInterface>())
	{
		UInventoryComponent* LocalContainer;
		IInventoryInterface::Execute_GetContainerInventory(CurrentContainer, LocalContainer);
		if (LocalContainer == Inventory)
		{
			return IInventoryInterface::Execute_GetCanStoreItems(CurrentContainer);
		}
		return true;
	}
	return true;
}

void UInventoryManagementComponent::RandomizeDropLocation(FTransform& OutLocation)
{
	FVector LocalLocation = FVector(0, 0, -96);
	if (bIsSinglePlayer)
	{
		LocalLocation = FVector(0, 0, -16);
	}
	FVector LALocation = Cast<AController>(GetOwner())->GetPawn()->GetActorLocation();
	FVector Random = FVector(FMath::RandRange(64, 96), 0, 0);
	FVector Rotated = Random.RotateAngleAxis(FMath::RandRange(-180, 180), FVector(0, 0, 1));
	FVector FinalLocation = LALocation + LocalLocation + Rotated;
	FRotator FinalRotation = FRotator(0, 0, FMath::RandRange(-18, 18));
	OutLocation = FTransform(FinalRotation, FinalLocation, FVector(1, 1, 1));
}

void UInventoryManagementComponent::InitialzeInventoryManager(UEquipmentInventoryComponent* CurrentPlayerInventory)
{
	PlayerInventory = CurrentPlayerInventory;
}

void UInventoryManagementComponent::InitializeInventoryManagerUI(UInventoryLayout* InventoryLayout)
{
	InventoryUI = InventoryLayout;
}

void UInventoryManagementComponent::TryToAddItemToInventory(F_InventoryItem Item, UInventoryComponent* Inventory, bool& bSuccess, F_InventoryItem& OutItem)
{
	if (Cast<UEquipmentInventoryComponent>(Inventory))
	{
		UEquipmentInventoryComponent* LocalInventory = Cast<UEquipmentInventoryComponent>(Inventory);
		F_InventoryItem LocalItem = Item;
		FName LocalItemID = LocalItem.ID;
		int32 LocalAmount = LocalItem.Amount;
		bool LocalSuccess = false;
		F_InventoryItem LocalOutItem = F_InventoryItem();
		if (LocalItem.ItemType == E_ItemType::IT_Curency)
		{
			UE_LOG(LogTemp, Warning, TEXT("Adding Gold"));
			AddGold(LocalAmount);
			LocalSuccess = true;
			bSuccess = LocalSuccess;
			OutItem = LocalOutItem;
			return;
		}
		if (LocalItem.bStackable)
		{
			UE_LOG(LogTemp, Warning, TEXT("Stackable Item"));
			LocalAmount = FindAndAddAmountToStacks(LocalInventory, LocalItemID, LocalAmount);
			if (LocalAmount == 0)
			{
				LocalSuccess = true;
				bSuccess = LocalSuccess;
				OutItem = LocalOutItem;
				return;
			}
			LocalItem = SetItemAmount(LocalItem, LocalAmount);
		}
		int32 Index = 0;
		bool Success = false;
		LocalInventory->GetEmptyInventorySpace(Index, Success);
		if (Success)
		{
			UE_LOG(LogTemp, Warning, TEXT("Adding Item to index %d"), Index);
			AddItem(LocalInventory, LocalItem, Index);
			LocalSuccess = true;
			bSuccess = LocalSuccess;
			OutItem = LocalOutItem;
			return;
		}
		bSuccess = false;
		OutItem = LocalItem;
		return;
	}
	UInventoryComponent* LocalInventory = Inventory;
	F_InventoryItem LocalItem = Item;
	FName LocalItemID = LocalItem.ID;
	int32 LocalAmount = LocalItem.Amount;
	bool LocalSuccess = false;
	F_InventoryItem LocalOutItem = F_InventoryItem();
	if (LocalItem.ItemType == E_ItemType::IT_Curency)
	{
		UE_LOG(LogTemp, Warning, TEXT("Adding Gold"));
		AddGold(LocalAmount);
		LocalSuccess = true;
		bSuccess = LocalSuccess;
		OutItem = LocalOutItem;
		return;
	}
	if (LocalItem.bStackable)
	{
		UE_LOG(LogTemp, Warning, TEXT("Stackable Item"));
		LocalAmount = FindAndAddAmountToStacks(LocalInventory, LocalItemID, LocalAmount);
		if (LocalAmount == 0)
		{
			LocalSuccess = true;
			bSuccess = LocalSuccess;
			OutItem = LocalOutItem;
			return;
		}
		LocalItem = SetItemAmount(LocalItem, LocalAmount);
	}
	int32 Index = 0;
	bool Success = false;
	LocalInventory->GetEmptyInventorySpace(Index, Success);
	if (Success)
	{
		UE_LOG(LogTemp, Warning, TEXT("Adding Item to index %d"), Index);
		AddItem(LocalInventory, LocalItem, Index);
		LocalSuccess = true;
		bSuccess = LocalSuccess;
		OutItem = LocalOutItem;
		return;
	}
	bSuccess = false;
	OutItem = LocalItem;
	return;
}

void UInventoryManagementComponent::TryToRemoveItemFromInventory(UInventoryComponent* Inventory, FName ItemID, int32 Amount, bool& bSuccess)
{
	UInventoryComponent* LocalInventory = Inventory;
	FName LocalItemID = ItemID;
	int32 LocalAmount = Amount;
	bool LocalSuccess = false;
	CheckInventoryForItemAmount(LocalInventory, LocalItemID, LocalAmount, LocalSuccess);
	if (LocalSuccess)
	{
		for (int32 i = 0; i < LocalInventory->Inventory.Num(); i++)
		{
			int32 LocalInventorySlot = i;
			if (LocalItemID == LocalInventory->Inventory[i].ID)
			{
				bool LocalWasFullAmountRemoved = false;
				F_InventoryItem LocalItem = LocalInventory->Inventory[i];
				F_InventoryItem LocalOutItem = F_InventoryItem();
				int32 OutAmountRemoved = 0;
				RemoveFromItemAmount(LocalItem, LocalAmount, LocalWasFullAmountRemoved, LocalOutItem, OutAmountRemoved);
				LocalAmount = LocalAmount - OutAmountRemoved;
				if (LocalWasFullAmountRemoved)
				{
					RemoveItem(LocalInventory, LocalInventorySlot);
					if (LocalAmount <= 0) { break; }
				}
				AddItem(LocalInventory, LocalOutItem, LocalInventorySlot);
				if (LocalAmount <= 0) { break; }
			}

		}
		bSuccess = true;
		return;
	}
	bSuccess = LocalSuccess;
	return;
}

void UInventoryManagementComponent::CheckInventoryForItemAmount(UInventoryComponent* Inventory, FName ItemID, int32 Amount, bool& bSuccess)
{
	UInventoryComponent* LocalInventory = Inventory;
	FName LocalItemID = ItemID;
	int32 LocalAmount = Amount;
	bool LocalSuccess = false;
	int32 LocalAmountInInventory = 0;
	for (int32 i = 0; i < LocalInventory->Inventory.Num(); i++)
	{
		if (LocalItemID == LocalInventory->Inventory[i].ID)
		{
			LocalAmountInInventory = LocalAmountInInventory + LocalInventory->Inventory[i].Amount;
			if (LocalAmountInInventory >= LocalAmount)
			{
				LocalSuccess = true;
			}
		}
	}
	bSuccess = LocalSuccess;
}
#pragma endregion

#pragma region MACROS

bool UInventoryManagementComponent::ItemIsValid(F_InventoryItem Item)
{
	return Item.Icon != nullptr;
}

E_ItemType UInventoryManagementComponent::ItemType(F_InventoryItem Item)
{
	return Item.ItemType;
}

bool UInventoryManagementComponent::ItemIsSame(F_InventoryItem Item1, F_InventoryItem Item2)
{
	return Item1.ID == Item2.ID && Item1.Icon == Item2.Icon;
}

bool UInventoryManagementComponent::ItemIsStackable(F_InventoryItem Item)
{
	return Item.bStackable;
}

int32 UInventoryManagementComponent::ItemAmount(F_InventoryItem Item)
{
	return Item.Amount;
}

int32 UInventoryManagementComponent::ItemMaxStackSize(F_InventoryItem Item)
{
	return Item.MaxStackSize;
}

int32 UInventoryManagementComponent::ItemFreeStackSpace(F_InventoryItem Item)
{
	return Item.MaxStackSize - Item.Amount;
}

E_EquipmentSlotType UInventoryManagementComponent::ItemEquipSlot(F_InventoryItem Item)
{
	return Item.EquipmentSlotType;
}

bool UInventoryManagementComponent::ItemIsDroppable(F_InventoryItem Item)
{
	return Item.bIsDropable;
}

F_ItemInformation UInventoryManagementComponent::ItemToItemInfo(F_InventoryItem Item)
{
	F_ItemInformation ItemInfo = F_ItemInformation();
	ItemInfo.ID = Item.ID;
	ItemInfo.Name = Item.Name;
	ItemInfo.Type = Item.ItemType;
	ItemInfo.Icon = Item.Icon;
	ItemInfo.Amount = Item.Amount;
	UE_LOG(LogTemp, Warning, TEXT("ItemToItemInfo: %s"), *ItemInfo.Name.ToString());
	return ItemInfo;

}

void UInventoryManagementComponent::ItemToWorldItem(F_InventoryItem Item, FName& ID, int32& Amount, FName& Name)
{
	ID = Item.ID;
	Amount = Item.Amount;
	Name = Item.Name;
}

#pragma endregion

