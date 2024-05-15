// Fill out your copyright notice in the Description page of Project Settings.


#include "BaseInventoryManagementComponent.h"
#include "BaseInventoryComponent.h"
#include "CharacterInventoryComponent.h"
#include "InventoryLayoutWidget.h"
#include "InventoryWidget.h"
#include "MainInventoryInterface.h"
#include "EquipmentWidget.h"
#include "HotbarWidget.h"
#include "HotbarSlotWidget.h"
#include "ContainerWidget.h"
#include "InventorySlotWidget.h"
#include "ContainerSlotWidget.h"
#include "BaseWorldActor.h"
#include "BaseUsableActor.h"
#include "MainGamePlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Components/UniformGridSlot.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "InventoryLayoutWidget.h"
#include "MathUtil.h"
#include "Net/UnrealNetwork.h"

// Sets default values for this component's properties
UBaseInventoryManagementComponent::UBaseInventoryManagementComponent()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = true;
	PlayerInventory = CreateDefaultSubobject<UCharacterInventoryComponent>(TEXT("PlayerInventory"));
	ContainerInventory = CreateDefaultSubobject<UBaseInventoryComponent>(TEXT("ContainerInventory"));
	// ...
}


void UBaseInventoryManagementComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UBaseInventoryManagementComponent, InventoryCapacity);

}

// Called when the game starts
void UBaseInventoryManagementComponent::BeginPlay()
{
	Super::BeginPlay();

	// ...

}

#pragma region replicated events
// Called every frame
void UBaseInventoryManagementComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// ...
}

void UBaseInventoryManagementComponent::Server_InitInventory_Implementation()
{
	PlayerInventory->Server_InitInventory(InventoryCapacity);
}

void UBaseInventoryManagementComponent::Server_RefeshInventorySlots_Implementation()
{
	RefreshInventorySlots();
}

void UBaseInventoryManagementComponent::Server_UseInventoryItem_Implementation(int32 Index)
{
	UseInventoryItem(Index);
}

void UBaseInventoryManagementComponent::Server_MoveInventoryItem_Implementation(int32 Index, int32 NewIndex)
{
	MoveItem(PlayerInventory, Index, PlayerInventory, NewIndex);
}

void UBaseInventoryManagementComponent::Server_EquipFromInventory_Implementation(int32 Index, int32 NewIndex)
{
	EquipItem(PlayerInventory, Index, PlayerInventory, NewIndex);
}

void UBaseInventoryManagementComponent::Server_UnequipToInventory_Implementation(int32 Index, int32 NewIndex)
{
	UnequipItem(PlayerInventory, Index, PlayerInventory, NewIndex);
}

void UBaseInventoryManagementComponent::Server_DropItemFromInventory_Implementation(int32 Index)
{
	DropItem(PlayerInventory, Index);
}

void UBaseInventoryManagementComponent::Server_SplitInventoryItem_Implementation(int32 Index, int32 NewIndex, int32 Amount)
{
	SplitItem(PlayerInventory, Index, PlayerInventory, NewIndex, Amount);
}

void UBaseInventoryManagementComponent::Server_SplitItemFromInventory_Implementation(int32 Index, int32 NewIndex, int32 Amount)
{
	SplitItem(PlayerInventory, Index, ContainerInventory, NewIndex, Amount);
}

void UBaseInventoryManagementComponent::Server_IncreaseInventorySize_Implementation(int32 Amount)
{
	IncreaseInventorySize(PlayerInventory, Amount);
}

void UBaseInventoryManagementComponent::Server_DecreaseInventorySize_Implementation(int32 Amount)
{
	DecreaseInventorySize(PlayerInventory, Amount);
}

void UBaseInventoryManagementComponent::Server_UseContainer_Implementation(AActor* Container)
{
	UseContainer(Container);
}

void UBaseInventoryManagementComponent::Server_CloseContainer_Implementation()
{
	CloseContainer();
}

void UBaseInventoryManagementComponent::Server_MoveContainerItem_Implementation(int32 Index, int32 NewIndex)
{
	MoveItem(ContainerInventory, Index, ContainerInventory, NewIndex);
}

void UBaseInventoryManagementComponent::Server_UseContainerItem_Implementation(int32 Index)
{
	UseContainerItem(Index);
}

void UBaseInventoryManagementComponent::Server_TakeContainerItem_Implementation(int32 Index, int32 NewIndex)
{
	MoveItem(ContainerInventory, Index, PlayerInventory, NewIndex);
}

void UBaseInventoryManagementComponent::Server_DepositContainerItem_Implementation(int32 Index, int32 NewIndex)
{
	MoveItem(PlayerInventory, Index, ContainerInventory, NewIndex);
}

void UBaseInventoryManagementComponent::Server_EquipFromContainer_Implementation(int32 Index, int32 NewIndex)
{
	EquipItem(ContainerInventory, Index, PlayerInventory, NewIndex);
}

void UBaseInventoryManagementComponent::Server_UnequipToContainer_Implementation(int32 Index, int32 NewIndex)
{
	UnequipItem(PlayerInventory, Index, ContainerInventory, NewIndex);
}

void UBaseInventoryManagementComponent::Server_SplitContainerItem_Implementation(int32 Index, int32 NewIndex, int32 Amount)
{
	SplitItem(ContainerInventory, Index, ContainerInventory, NewIndex, Amount);
}

void UBaseInventoryManagementComponent::Server_SplitItemFromContainer_Implementation(int32 Index, int32 NewIndex, int32 Amount)
{
	SplitItem(ContainerInventory, Index, PlayerInventory, NewIndex, Amount);
}

void UBaseInventoryManagementComponent::Client_OpenInventory_Implementation()
{
	OpenInventoryWindow();
}

void UBaseInventoryManagementComponent::Client_CloseInventory_Implementation()
{
	CloseInventoryWindow();
}

void UBaseInventoryManagementComponent::Client_OpenEquipment_Implementation()
{
	OpenEquipmentWindow();
}

void UBaseInventoryManagementComponent::Client_CloseEquipment_Implementation()
{
	CloseEquipmentWindow();
}

void UBaseInventoryManagementComponent::Client_LoadInventory_Implementation()
{
	LoadInventory();
}

void UBaseInventoryManagementComponent::Client_ClearInventorySlotItems_Implementation()
{
	ClearInventorySlotItems();
}

void UBaseInventoryManagementComponent::Client_SetInventorySlotItem_Implementation(int32 Index, F_ItemInformation Item)
{
	SetInventorySlotItem(Index, Item);
}

void UBaseInventoryManagementComponent::Client_ClearInventorySlot_Implementation(int32 Index)
{
	ClearInventorySlotItem(Index);
}

void UBaseInventoryManagementComponent::Client_IncreaseInventorySlots_Implementation(int32 Amount)
{
	IncreaseInventorySlots(Amount);
}

void UBaseInventoryManagementComponent::Client_DecreaseInventorySlots_Implementation(int32 Amount)
{
	DecreaseInventorySlots(Amount);
}

void UBaseInventoryManagementComponent::Client_MoveHotbarSlotItem_Implementation(int32 Index, int32 NewIndex, bool bFromInventory, bool bFromHotbar)
{
	MoveHotbarSlotItem(Index, NewIndex, bFromInventory, bFromHotbar);
}

void UBaseInventoryManagementComponent::Client_UseHotbarSlot_Implementation(int32 Index)
{
	UseHotbarSlot(Index);
}

void UBaseInventoryManagementComponent::Client_ClearHotbarSlot_Implementation(int32 Index)
{
	ClearHotbarSlotItem(Index);
}

void UBaseInventoryManagementComponent::Client_OpenContainer_Implementation(F_ContainerInfo ContainerProperties, const TArray<F_ItemInformation>& ItemInformation)
{
	LoadContainerSlots(ContainerProperties, ItemInformation);
}

void UBaseInventoryManagementComponent::Client_CloseContainer_Implementation()
{
	CloseContainerWindow();
}

void UBaseInventoryManagementComponent::Client_SetContainerSlotItem_Implementation(int32 Index, F_ItemInformation ItemInformation)
{
	SetContainerSlotItem(Index, ItemInformation);
}

void UBaseInventoryManagementComponent::Client_ClearContainerSlotItem_Implementation(int32 Index)
{
	ClearContainerSlotItem(Index);
}


#pragma endregion

#pragma region HUD
void UBaseInventoryManagementComponent::OpenInventoryWindow()
{
	InventoryUI->Inventory->InventoryVisable = ESlateVisibility::Visible;
	bInventoryOpen = true;
}

void UBaseInventoryManagementComponent::CloseInventoryWindow()
{
	InventoryUI->Inventory->InventoryVisable = ESlateVisibility::Hidden;
	bInventoryOpen = false;
	uint8 byte = (uint8)E_EquipmentSlot::ES_TotalCount;
	auto LastIndex = InventoryUI->InventorySlots.Num() - 1;
	for (uint8 i = byte; i < LastIndex; i++)
	{
		UInventorySlotWidget* slot = InventoryUI->InventorySlots[i];
		slot->bIsHovered = false;
		slot->bIsRightButtonDown = false;
	}
}

void UBaseInventoryManagementComponent::OpenEquipmentWindow()
{
	InventoryUI->Equipment->EquipmentVisibility = ESlateVisibility::Visible;
	bEquipmentOpen = true;
}

void UBaseInventoryManagementComponent::CloseEquipmentWindow()
{
	InventoryUI->Equipment->EquipmentVisibility = ESlateVisibility::Hidden;
	bEquipmentOpen = false;
	auto LastIndex = InventoryUI->InventorySlots.Num() - 1;
	for (uint8 i = 0; i < LastIndex; i++)
	{
		UInventorySlotWidget* slot = InventoryUI->InventorySlots[i];
		slot->bIsHovered = false;
		slot->bIsRightButtonDown = false;
	}
}

void UBaseInventoryManagementComponent::OpenContainerWindow()
{
	InventoryUI->Container->ContainerVisibility = ESlateVisibility::Visible;
	bContainerOpen = true;
}

void UBaseInventoryManagementComponent::CloseContainerWindow()
{
	InventoryUI->Container->ContainerVisibility = ESlateVisibility::Hidden;
	bContainerOpen = false;
	int32 LastIndex = InventoryUI->Container->ContainerSlots.Num() - 1;

	for (uint8 i = 0; i < LastIndex; i++)
	{
		UContainerSlotWidget* slot = InventoryUI->Container->ContainerSlots[i];
		slot->bIsHovered = false;
		slot->bIsRightButtonDown = false;
	}
}
#pragma endregion

#pragma region Inventory
void UBaseInventoryManagementComponent::LoadInventory()
{
	InventoryUI->Inventory->InventoryGridPanel->ClearChildren();

	CreateInventorySlots(InventoryCapacity, InventorySlotsPerRow);
	Server_RefeshInventorySlots();
}

void UBaseInventoryManagementComponent::CreateInventorySlots(int32 RequiredInventorySize, uint8 SlotsPerRow)
{
	if (RequiredInventorySize <= 0) { return; }
	int32 LocalInventorySize = RequiredInventorySize;
	uint8 LocalMaxRowSize = SlotsPerRow;
	uint8 LocalSlotNumber = (uint8)E_EquipmentSlot::ES_TotalCount;
	uint8 LocalLoopCount = 0;
	uint8 LocalLoopMaxCount = FMathf::Max(FMathf::Ceil((float)LocalInventorySize / (float)LocalMaxRowSize), 0);
	for (uint8 i = 0; i <= LocalLoopMaxCount - 1; i++)
	{

		for (uint8 j = 0; j <= LocalMaxRowSize - 1; j++)
		{
			AddInventorySlot(i, j, LocalSlotNumber);
			LocalSlotNumber++;
			LocalLoopCount++;
			if (LocalLoopCount == LocalInventorySize) { break; }
		}
	}
}

void UBaseInventoryManagementComponent::ClearInventorySlotItem(int32 Index)
{
	InventoryUI->InventorySlots[Index]->ItemInformation = F_ItemInformation();
}

void UBaseInventoryManagementComponent::ClearInventorySlotItems()
{
	for (auto& slot : InventoryUI->InventorySlots)
	{
		slot->ItemInformation = F_ItemInformation();
	}
}

void UBaseInventoryManagementComponent::SetInventorySlotItem(int32 Index, F_ItemInformation Item)
{
	InventoryUI->InventorySlots[Index]->ItemInformation = Item;
}

F_ItemInformation UBaseInventoryManagementComponent::GetInventorySlotItem(int32 Index)
{
	UE_LOG(LogTemp, Warning, TEXT("GetInventorySlotItem %d"), Index);
	return InventoryUI->InventorySlots[Index]->ItemInformation;
}

void UBaseInventoryManagementComponent::IncreaseInventorySlots(int32 Amount)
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

void UBaseInventoryManagementComponent::DecreaseInventorySlots(int32 Amount)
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

void UBaseInventoryManagementComponent::AddInventorySlot(int32 Row, int32 Column, int32 Index)
{
	if (InventorySlotStyle == nullptr)
	{
		return;
	}
	int32 LocalRow = Row;
	int32 LocalColumn = Column;
	UInventorySlotWidget* LocalSlotReference;
	if (InventoryUI->InventorySlots.Num() < Index)
	{
		LocalSlotReference = InventoryUI->InventorySlots[Index];
		LocalSlotReference->ItemInformation = F_ItemInformation();
		UPanelSlot* slot = InventoryUI->Inventory->InventoryGridPanel->AddChild(LocalSlotReference);
		UUniformGridSlot* gridSlot = Cast<UUniformGridSlot>(slot);
		gridSlot->SetRow(LocalRow);
		gridSlot->SetColumn(LocalColumn);
		return;
	}
	LocalSlotReference = NewObject<UInventorySlotWidget>(this, InventorySlotStyle);
	LocalSlotReference->Index = Index;
	InventoryUI->InventorySlots.Add(LocalSlotReference);
	UPanelSlot* slot = InventoryUI->Inventory->InventoryGridPanel->AddChild(LocalSlotReference);
	UUniformGridSlot* gridSlot = Cast<UUniformGridSlot>(slot);
	gridSlot->SetRow(LocalRow);
	gridSlot->SetColumn(LocalColumn);
	return;
}

void UBaseInventoryManagementComponent::RemoveInventorySlot(int32 Index)
{
	int32 LocalIndex = Index;
	InventoryUI->InventorySlots.RemoveAt(LocalIndex);
	InventoryUI->Inventory->InventoryGridPanel->RemoveChildAt(LocalIndex - (uint8)E_EquipmentSlot::ES_TotalCount);

}

void UBaseInventoryManagementComponent::RefreshInventorySlots()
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
void UBaseInventoryManagementComponent::LoadContainerSlots(F_ContainerInfo ContainerProperties, const TArray<F_ItemInformation> ItemInformation)
{
	UE_LOG(LogTemp, Warning, TEXT("Loading Container Slots"));
	TArray<F_ItemInformation> LocalItemInformation = ItemInformation;
	InventoryUI->Container->ContainerName = ContainerProperties.Name;
	InventoryUI->Container->bIsStorageContainer = ContainerProperties.bIsStorageContainer;
	if (ContainerProperties.bIsStorageContainer)
	{
		UE_LOG(LogTemp, Warning, TEXT("Creating Storage Container Slots"));
		CreateContainerSlots(ContainerProperties.StorageInventorySize, ContainerProperties.SlotsPerRow);
	}
	if (!ContainerProperties.bIsStorageContainer)
	{
		UE_LOG(LogTemp, Warning, TEXT("Creating Container Slots"));
		CreateContainerSlots(LocalItemInformation.Num(), ContainerProperties.SlotsPerRow);
	}
	if (LocalItemInformation.Num() > 0)
	{
		for (int32 i = 0; i < LocalItemInformation.Num(); i++)
		{
			UE_LOG(LogTemp, Warning, TEXT("Setting Container Slot Item %d"), i);
			SetContainerSlotItem(i, LocalItemInformation[i]);
		}
	}
	OpenContainerWindow();
}

void UBaseInventoryManagementComponent::CreateContainerSlots(int32 ContainerSize, uint8 SlotsPerRow)
{
	ClearContainerSlots();
	if (ContainerSize <= 0) { return; }
	int32 LocalContainerSize = ContainerSize;
	int32 LocalLoopCount = 0;
	bool bIsStorageContainer = InventoryUI->Container->bIsStorageContainer;
	int32 LocalSlotsPerRow = SlotsPerRow;
	int32 LastIndex = FMathf::Max(FMathf::Ceil(LocalContainerSize / LocalSlotsPerRow) - 1, 0);
	for (int32 i = 0; i <= LastIndex; i++)
	{
		for (int32 j = 0; j <= LocalSlotsPerRow - 1; j++)
		{
			AddContainerSlot(i, j, LocalLoopCount, bIsStorageContainer);
			LocalLoopCount++;
			if (LocalLoopCount == LocalContainerSize) { break; }
		}
	}
}

void UBaseInventoryManagementComponent::ClearContainerSlots()
{
	InventoryUI->Container->ContainerSlots.Empty();
	InventoryUI->Container->GridPanel->ClearChildren();
}

void UBaseInventoryManagementComponent::SetContainerSlotItem(int32 Index, F_ItemInformation Item)
{
	int32 LocalIndex = Index;
	F_ItemInformation LocalItem = Item;
	InventoryUI->Container->ContainerSlots[LocalIndex]->ItemInformation = LocalItem;

	if (InventoryUI->Container->bIsStorageContainer) { return; }
	UE_LOG(LogTemp, Warning, TEXT("Hiding Non Storage Slots"));
	if (Item.Icon != nullptr) { return; }
	InventoryUI->Container->GridPanel->GetChildAt(LocalIndex)->SetVisibility(ESlateVisibility::Collapsed);
}

void UBaseInventoryManagementComponent::ClearContainerSlotItem(int32 Index)
{
	int32 LocalIndex = Index;
	InventoryUI->Container->ContainerSlots[LocalIndex]->ItemInformation = F_ItemInformation();
	if (InventoryUI->Container->bIsStorageContainer) { return; }
	InventoryUI->Container->GridPanel->GetChildAt(LocalIndex)->SetVisibility(ESlateVisibility::Collapsed);
}

void UBaseInventoryManagementComponent::SetViewersContainerSlot(int32 Index, F_ItemInformation Item)
{
	int32 LocalIndex = Index;
	F_ItemInformation LocalItem = Item;
	TArray<APlayerState*> LocalViewers;
	if (CurrentContainer->Implements<UMainInventoryInterface>())
	{
		IMainInventoryInterface::Execute_GetPlayersViewing(CurrentContainer, LocalViewers);
	}
	if (LocalViewers.Num() <= 0) { return; }
	for (int32 i = 0; i < LocalViewers.Num(); i++)
	{
		AMainGamePlayerController* LocalPlayerController = Cast<AMainGamePlayerController>(LocalViewers[i]->GetOwner());
		if (LocalPlayerController != nullptr)
		{
			LocalPlayerController->InventoryManagementComponent->Client_SetContainerSlotItem(LocalIndex, LocalItem);
		}
	}
}

void UBaseInventoryManagementComponent::ClearViewersContainerSlot(int32 Index)
{
	int32 LocalIndex = Index;
	TArray<APlayerState*> LocalViewers;

	if (!CurrentContainer->Implements<UMainInventoryInterface>()) { return; }
	IMainInventoryInterface::Execute_GetPlayersViewing(CurrentContainer, LocalViewers);

	for (int32 i = 0; i < LocalViewers.Num(); i++)
	{
		AMainGamePlayerController* LocalPlayerController = Cast<AMainGamePlayerController>(LocalViewers[i]->GetOwner());
		if (LocalPlayerController->IsValidLowLevel())
		{
			LocalPlayerController->InventoryManagementComponent->Client_ClearContainerSlotItem(LocalIndex);
		}
	}
	if (IMainInventoryInterface::Execute_GetCanStoreItems(CurrentContainer)) { return; }
	UBaseInventoryComponent* LocalInventory;
	IMainInventoryInterface::Execute_GetContainerInventory(CurrentContainer, LocalInventory);
	if (LocalInventory->GetInventoryItemCount() > 0) { return; }
	IMainInventoryInterface::Execute_ContainerLooted(CurrentContainer);
}

void UBaseInventoryManagementComponent::AddContainerSlot(int32 Row, int32 Column, int32 Slot, bool bIsStorage)
{
	bool LocalbIsStorage = bIsStorage;
	UContainerSlotWidget* LocalSlotReference;
	LocalSlotReference = NewObject<UContainerSlotWidget>(this, ContainerSlotStyle);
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
void UBaseInventoryManagementComponent::GetHotbarSlotItem(int32 Index, F_ItemInformation& Item)
{
	UE_LOG(LogTemp, Warning, TEXT("Getting Hotbar Slot Item %d"), Index);
	F_ItemInformation LocalItem;
	LocalItem = InventoryUI->Hotbar->HotbarSlots[Index]->ItemInformation;
	Item = LocalItem;
}

void UBaseInventoryManagementComponent::SetHotbarSlotItem(int32 Index, F_ItemInformation Item)
{
	UE_LOG(LogTemp, Warning, TEXT("Setting Hotbar Slot Item %s"), *Item.Name.ToString());
	InventoryUI->Hotbar->HotbarSlots[Index]->ItemInformation = Item;
}

void UBaseInventoryManagementComponent::ClearHotbarSlotItem(int32 Index)
{
	InventoryUI->Hotbar->HotbarSlots[Index]->ItemInformation = F_ItemInformation();
}

void UBaseInventoryManagementComponent::MoveHotbarSlotItem(int32 Index, int32 NewIndex, bool bFromInventory, bool bFromHotbar)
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

void UBaseInventoryManagementComponent::UseHotbarSlot(int32 Index)
{
	UE_LOG(LogTemp, Warning, TEXT("Using Hotbar Slot %d"), Index);
	int32 LocalIndex = Index;
	bool bLocalSuccess = false;
	F_ItemInformation LocalItemInfo;
	GetHotbarSlotItem(Index, LocalItemInfo);
	if (LocalItemInfo.Icon != nullptr)
	{
		UE_LOG(LogTemp, Warning, TEXT("Item Found %s"), *LocalItemInfo.Name.ToString());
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
int32 UBaseInventoryManagementComponent::FindAndAddAmountToStacks(UBaseInventoryComponent* Inventory, FName name, int32 Amount)
{
	UBaseInventoryComponent* LocalInventory = Inventory;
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

int32 UBaseInventoryManagementComponent::AddItemToStack(UBaseInventoryComponent* Inventory, int32 index, int32 Amount)
{
	UBaseInventoryComponent* LocalInventory = Inventory;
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

F_InventoryItem UBaseInventoryManagementComponent::SetItemAmount(F_InventoryItem Item, int32 Amount)
{
	Item.Amount = Amount;
	return Item;
}

F_InventoryItem UBaseInventoryManagementComponent::AddToItemAmount(F_InventoryItem Item, int32 Amount)
{
	Item.Amount += Amount;
	return Item;
}

void UBaseInventoryManagementComponent::RemoveFromItemAmount(F_InventoryItem Item, int32 Amount, bool& bWasFullAmountRemoved, F_InventoryItem& OutInventoryItem, int32& AmountRemoved)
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
void UBaseInventoryManagementComponent::AddItem(UBaseInventoryComponent* Inventory, F_InventoryItem Item, int32 Index)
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

void UBaseInventoryManagementComponent::RemoveItem(UBaseInventoryComponent* Inventory, int32 Index)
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

void UBaseInventoryManagementComponent::MoveItem(UBaseInventoryComponent* Inventory, int32 Index, UBaseInventoryComponent* NewInventory, int32 NewIndex)
{

	F_InventoryItem LocalItem;
	if ((Inventory == NewInventory) && (Index == NewIndex))
	{
		return;
	}
	UBaseInventoryComponent* LocalInventory = Inventory;
	int32 LocalIndex = Index;
	UBaseInventoryComponent* LocalNewInventory = NewInventory;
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

void UBaseInventoryManagementComponent::DropItem(UBaseInventoryComponent* Inventory, int32 Index)
{
	UBaseInventoryComponent* LocalInventory = Inventory;
	int32 LocalIndex = Index;
	F_InventoryItem LocalItem = LocalInventory->GetInventoryItem(LocalIndex);
	if (LocalItem.bIsDropable)
	{
		FTransform DropTransform;
		RandomizeDropLocation(DropTransform);
		FName LocalID;
		int32 LocalAmount;
		FName LocalName;
		ItemToWorldItem(LocalItem, LocalID, LocalAmount, LocalName);
		ABaseWorldActor* DroppedItem = GetWorld()->SpawnActorDeferred<ABaseWorldActor>(WorldActorStyle, DropTransform);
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
	RemoveItem(LocalInventory, LocalIndex);
}

void UBaseInventoryManagementComponent::HasItem(UBaseInventoryComponent* Inventory, FName ItemID, bool& bHasItem, int32& InventorySlot)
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

void UBaseInventoryManagementComponent::AddGold(int32 amount)
{
	Curency += amount;
}

void UBaseInventoryManagementComponent::SplitItem(UBaseInventoryComponent* Inventory, int32 Index, UBaseInventoryComponent* ToInventory, int32 NewIndex, int32 Amount)
{
	if ((Inventory == ToInventory) && (Index == NewIndex)) { return; }
	int32 LocalSplitAmount = Amount;
	UBaseInventoryComponent* LocalFromInventory = Inventory;
	int32 LocalFromIndex = Index;
	UBaseInventoryComponent* LocalToInventory = ToInventory;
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

void UBaseInventoryManagementComponent::IncreaseInventorySize(UBaseInventoryComponent* Inventory, int32 Amount)
{
	if (Amount <= 0) { return; }
	IncreaseInventorySize(Inventory, Amount);
	if (PlayerInventory != Inventory) { return; }
	Client_IncreaseInventorySlots(Amount);
	InventoryCapacity = Amount + InventoryCapacity;
}

void UBaseInventoryManagementComponent::DecreaseInventorySize(UBaseInventoryComponent* Inventory, int32 Amount)
{
	if (Amount <= 0) { return; }
	UBaseInventoryComponent* LocalInventory = Inventory;
	int32 LocalAmount = 0;
	if (PlayerInventory == LocalInventory)
	{
		LocalAmount = Amount;
		UCharacterInventoryComponent* EquipmentInventoryComponent = Cast<UCharacterInventoryComponent>(LocalInventory);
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

bool UBaseInventoryManagementComponent::CheckSlotsForItems(UBaseInventoryComponent* Inventory, int32 Amount)
{
	UBaseInventoryComponent* LocalInventory = Inventory;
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
void UBaseInventoryManagementComponent::UseContainer(AActor* Container)
{
	if (Container->Implements<UMainInventoryInterface>())
	{
		CurrentContainer == Container ? Server_CloseContainer() : OpenContainer(Container);
	}
}

void UBaseInventoryManagementComponent::CloseContainer()
{

	TArray<APlayerState*> LocalPlayerStates;
	IMainInventoryInterface::Execute_GetPlayersViewing(CurrentContainer, LocalPlayerStates);
	AMainGamePlayerController* LocalPlayerController = Cast<AMainGamePlayerController>(GetOwner());
	if (LocalPlayerController)
	{
		LocalPlayerStates.Remove(LocalPlayerController->PlayerState);
	}
	CurrentContainer = nullptr;
	ContainerInventory = nullptr;
	Client_CloseContainer();
}

void UBaseInventoryManagementComponent::OpenContainer(AActor* Container)
{
	UE_LOG(LogTemp, Warning, TEXT("Opening Container"));
	TArray<F_ItemInformation> LocalItemInformation;
	if (Container->Implements<UMainInventoryInterface>())
	{
		CurrentContainer = Container;
		FName Name;
		uint8 SlotsPerRow;
		bool bIsStorageContainer;
		int32 LocalInventorySize;
		IMainInventoryInterface::Execute_GetContainerProperties(Container, Name, SlotsPerRow, bIsStorageContainer, LocalInventorySize);
		F_ContainerInfo ContainerInfo = F_ContainerInfo();
		ContainerInfo.Name = Name;
		ContainerInfo.SlotsPerRow = SlotsPerRow;
		ContainerInfo.bIsStorageContainer = bIsStorageContainer;
		ContainerInfo.StorageInventorySize = InventoryCapacity;
		IMainInventoryInterface::Execute_GetContainerInventory(Container, ContainerInventory);
		for (int32 i = 0; i < ContainerInventory->Inventory.Num(); i++)
		{
			LocalItemInformation.Add(ItemToItemInfo(ContainerInventory->Inventory[i]));
		}
		Client_OpenContainer(ContainerInfo, LocalItemInformation);
	}
}

void UBaseInventoryManagementComponent::UseContainerItem(int32 Index)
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
void UBaseInventoryManagementComponent::UseInventoryItem(int32 Index)
{
	int32 LocalIndex = Index;
	F_InventoryItem LocalItem = PlayerInventory->GetInventoryItem(LocalIndex);
	if (CurrentContainer != nullptr && IMainInventoryInterface::Execute_GetCanStoreItems(CurrentContainer))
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
		return;
	}
	switch (LocalItem.ItemType)
	{
	case E_ItemType::IT_Equipment:
	{

		UseEquipmentItem(LocalIndex, LocalItem, PlayerInventory);
		break;

	}
	case E_ItemType::IT_Consumable:
	{
		UseConsumableItem(LocalIndex, LocalItem);
		break;
	}
	default:
		break;
	}
}

void UBaseInventoryManagementComponent::UseEquipmentItem(int32 Index, F_InventoryItem InventoryItem, UBaseInventoryComponent* ToInventory)
{
	int32 LocalIndex = Index;
	F_InventoryItem LocalItem = InventoryItem;
	UBaseInventoryComponent* LocalInventory = ToInventory;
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

void UBaseInventoryManagementComponent::UseConsumableItem(int32 Index, F_InventoryItem InventoryItem)
{
	UE_LOG(LogTemp, Warning, TEXT("Use Consumable Item: %s"), *InventoryItem.ID.ToString());
	int32 LocalIndex = Index;
	F_InventoryItem LocalItem = InventoryItem;
	int32 LocalHealth = LocalItem.Health;
	float Duration = LocalItem.Duration;
	AMainGamePlayerController* PlayerController = Cast<AMainGamePlayerController>(GetWorld()->GetFirstPlayerController());
	if (PlayerController->ServerSethealth(LocalHealth, Duration))
	{
		UE_LOG(LogTemp, Warning, TEXT("Health Set"));
		bool bOutWasFullAmountRemoved = false;
		int32 OutAmountRemoved;
		F_InventoryItem OutinventoryItem;
		RemoveFromItemAmount(LocalItem, 1, bOutWasFullAmountRemoved, OutinventoryItem, OutAmountRemoved);
		bOutWasFullAmountRemoved ? RemoveItem(PlayerInventory, LocalIndex) : AddItem(PlayerInventory, OutinventoryItem, LocalIndex);
		return;
	}
	UE_LOG(LogTemp, Warning, TEXT("Health Not Set"));
}

#pragma endregion

#pragma region Equipment
void UBaseInventoryManagementComponent::EquipItem(UBaseInventoryComponent* Inventory, int32 Index, UBaseInventoryComponent* ToInventory, int32 NewIndex)
{
	if (Inventory == ToInventory && Index == NewIndex) { return; }
	UBaseInventoryComponent* LocalFromInventory = Inventory;
	int32 LocalFromIndex = Index;
	UBaseInventoryComponent* LocalToInventory = ToInventory;
	int32 LocalToIndex = NewIndex;
	F_InventoryItem LocalItem = LocalFromInventory->GetInventoryItem(LocalFromIndex);
	E_EquipmentSlotType LocalSlotType = ItemEquipSlot(LocalItem);
	F_InventoryItem LocalSwapInventoryItem;
	if (LocalItem.ItemType == E_ItemType::IT_Equipment)
	{
		if (GetEquipmentTypeBySlot(LocalToIndex) == LocalSlotType)
		{
			LocalSwapInventoryItem = LocalToInventory->GetInventoryItem(LocalToIndex);
			if (ItemIsValid(LocalSwapInventoryItem))
			{
				if (CanContainerStoreItems(LocalFromInventory))
				{
					AddItem(LocalToInventory, LocalItem, LocalToIndex);
					AddItem(LocalFromInventory, LocalSwapInventoryItem, LocalFromIndex);
					UpdateEquipedStats();
					return;
				}
			}
			AddItem(LocalToInventory, LocalItem, LocalToIndex);
			RemoveItem(LocalFromInventory, LocalFromIndex);
			UpdateEquipedStats();
			return;
		}

	}

}

void UBaseInventoryManagementComponent::UnequipItem(UBaseInventoryComponent* Inventory, int32 Index, UBaseInventoryComponent* ToInventory, int32 NewIndex)
{

	if (Inventory == ToInventory && Index == NewIndex) { return; }
	UBaseInventoryComponent* LocalFromInventory = Inventory;
	int32 LocalFromIndex = Index;
	UBaseInventoryComponent* LocalToInventory = ToInventory;
	int32 LocalToIndex = NewIndex;
	F_InventoryItem LocalItem = LocalFromInventory->GetInventoryItem(LocalFromIndex);
	E_EquipmentSlotType LocalSlotType = ItemEquipSlot(LocalItem);
	F_InventoryItem LocalSwapInventoryItem = LocalToInventory->GetInventoryItem(LocalToIndex);
	if (ItemIsValid(LocalSwapInventoryItem))
	{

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

				return;
			}

			return;
		}

		return;
	}
	UCharacterInventoryComponent* LocalEquipmentInventory = Cast<UCharacterInventoryComponent>(LocalToInventory);
	if (LocalEquipmentInventory)
	{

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

		AddItem(LocalToInventory, LocalItem, LocalToIndex);
		RemoveItem(LocalFromInventory, LocalFromIndex);
		UpdateEquipedStats();
		return;
	}
	UBaseInventoryComponent* LocalInventory = Cast<UBaseInventoryComponent>(LocalToInventory);
	if (LocalInventory)
	{

		AddItem(LocalToInventory, LocalItem, LocalToIndex);
		RemoveItem(LocalFromInventory, LocalFromIndex);
		UpdateEquipedStats();
		return;

	}

}

void UBaseInventoryManagementComponent::UpdateEquipedStats()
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
E_EquipmentSlotType UBaseInventoryManagementComponent::GetEquipmentTypeBySlot(int32 Index)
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

int32 UBaseInventoryManagementComponent::GetEquipmentSlotByType(E_EquipmentSlotType Type)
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

void UBaseInventoryManagementComponent::GetEmptyEquipmentSlotByType(E_EquipmentSlotType Type, bool& bFound, int32& Index)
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

bool UBaseInventoryManagementComponent::CanContainerStoreItems(UBaseInventoryComponent* Inventory)
{
	if (CurrentContainer == nullptr) { return true; }
	if (CurrentContainer->Implements<UMainInventoryInterface>())
	{
		UBaseInventoryComponent* LocalContainer;
		IMainInventoryInterface::Execute_GetContainerInventory(CurrentContainer, LocalContainer);
		if (LocalContainer == Inventory)
		{
			return IMainInventoryInterface::Execute_GetCanStoreItems(CurrentContainer);
		}
		return true;
	}
	return true;
}

void UBaseInventoryManagementComponent::RandomizeDropLocation(FTransform& OutLocation)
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

void UBaseInventoryManagementComponent::InitialzeInventoryManager(UCharacterInventoryComponent* CurrentPlayerInventory)
{
	PlayerInventory = CurrentPlayerInventory;
}

void UBaseInventoryManagementComponent::InitializeInventoryManagerUI(UInventoryLayoutWidget* InventoryLayout)
{
	InventoryUI = InventoryLayout;
}

void UBaseInventoryManagementComponent::TryToAddItemToInventory(F_InventoryItem Item, UBaseInventoryComponent* Inventory, bool& bSuccess, F_InventoryItem& OutItem)
{
	if (Cast<UCharacterInventoryComponent>(Inventory))
	{
		UCharacterInventoryComponent* LocalInventory = Cast<UCharacterInventoryComponent>(Inventory);
		F_InventoryItem LocalItem = Item;
		FName LocalItemID = LocalItem.ID;
		int32 LocalAmount = LocalItem.Amount;
		bool LocalSuccess = false;
		F_InventoryItem LocalOutItem = F_InventoryItem();
		if (LocalItem.ItemType == E_ItemType::IT_Curency)
		{

			AddGold(LocalAmount);
			LocalSuccess = true;
			bSuccess = LocalSuccess;
			OutItem = LocalOutItem;
			return;
		}
		if (LocalItem.bStackable)
		{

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
	UBaseInventoryComponent* LocalInventory = Inventory;
	F_InventoryItem LocalItem = Item;
	FName LocalItemID = LocalItem.ID;
	int32 LocalAmount = LocalItem.Amount;
	bool LocalSuccess = false;
	F_InventoryItem LocalOutItem = F_InventoryItem();
	if (LocalItem.ItemType == E_ItemType::IT_Curency)
	{

		AddGold(LocalAmount);
		LocalSuccess = true;
		bSuccess = LocalSuccess;
		OutItem = LocalOutItem;
		return;
	}
	if (LocalItem.bStackable)
	{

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

void UBaseInventoryManagementComponent::TryToRemoveItemFromInventory(UBaseInventoryComponent* Inventory, FName ItemID, int32 Amount, bool& bSuccess)
{
	UBaseInventoryComponent* LocalInventory = Inventory;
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

void UBaseInventoryManagementComponent::CheckInventoryForItemAmount(UBaseInventoryComponent* Inventory, FName ItemID, int32 Amount, bool& bSuccess)
{
	UBaseInventoryComponent* LocalInventory = Inventory;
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

bool UBaseInventoryManagementComponent::ItemIsValid(F_InventoryItem Item)
{
	return Item.Icon != nullptr;
}

E_ItemType UBaseInventoryManagementComponent::ItemType(F_InventoryItem Item)
{
	return Item.ItemType;
}

bool UBaseInventoryManagementComponent::ItemIsSame(F_InventoryItem Item1, F_InventoryItem Item2)
{
	return Item1.ID == Item2.ID && Item1.Icon == Item2.Icon;
}

bool UBaseInventoryManagementComponent::ItemIsStackable(F_InventoryItem Item)
{
	return Item.bStackable;
}

int32 UBaseInventoryManagementComponent::ItemAmount(F_InventoryItem Item)
{
	return Item.Amount;
}

int32 UBaseInventoryManagementComponent::ItemMaxStackSize(F_InventoryItem Item)
{
	return Item.MaxStackSize;
}

int32 UBaseInventoryManagementComponent::ItemFreeStackSpace(F_InventoryItem Item)
{
	return Item.MaxStackSize - Item.Amount;
}

E_EquipmentSlotType UBaseInventoryManagementComponent::ItemEquipSlot(F_InventoryItem Item)
{
	return Item.EquipmentSlotType;
}

bool UBaseInventoryManagementComponent::ItemIsDroppable(F_InventoryItem Item)
{
	return Item.bIsDropable;
}

F_ItemInformation UBaseInventoryManagementComponent::ItemToItemInfo(F_InventoryItem Item)
{
	F_ItemInformation ItemInfo = F_ItemInformation();
	ItemInfo.ID = Item.ID;
	ItemInfo.Name = Item.Name;
	ItemInfo.Type = Item.ItemType;
	ItemInfo.Icon = Item.Icon;
	ItemInfo.Amount = Item.Amount;
	return ItemInfo;

}

void UBaseInventoryManagementComponent::ItemToWorldItem(F_InventoryItem Item, FName& ID, int32& Amount, FName& Name)
{
	ID = Item.ID;
	Amount = Item.Amount;
	Name = Item.Name;
}

#pragma endregion

