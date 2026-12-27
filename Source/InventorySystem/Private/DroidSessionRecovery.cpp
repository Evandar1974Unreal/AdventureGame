#include "DroidSessionRecovery.h"
#include "GeneratedCampaign.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

void UDroidSessionRecovery::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	if (GEngine)
	{
		GEngine->OnNetworkFailure().AddUObject(this, &UDroidSessionRecovery::NetworkFailure);
		GEngine->OnTravelFailure().AddUObject(this, &UDroidSessionRecovery::TravelFailure);
	}
}

void UDroidSessionRecovery::Deinitialize()
{
	if (GEngine) { GEngine->OnNetworkFailure().RemoveAll(this); GEngine->OnTravelFailure().RemoveAll(this); }
	if (RecoveryTicker.IsValid()) { FTSTicker::GetCoreTicker().RemoveTicker(RecoveryTicker); }
	Super::Deinitialize();
}

void UDroidSessionRecovery::BeginJoin(const FString& SourceSlot)
{
	Slot = SourceSlot; Failure.Empty(); FailedWorld.Reset(); Armed = true; Returning = false;
	UE_LOG(LogTemp, Display, TEXT("SessionRecovery armed for source campaign."));
}

void UDroidSessionRecovery::BeginHost(const FString& SourceSlot)
{
	Slot = SourceSlot; Failure.Empty(); FailedWorld.Reset(); Armed = true; Returning = false;
}

bool UDroidSessionRecovery::CanReturn(UWorld* World) const
{
	return World && World->GetGameInstance() == GetGameInstance() && Armed && !Returning && !Slot.IsEmpty();
}

bool UDroidSessionRecovery::RequestReturn(UWorld* World, const FString& Message, FString& Error)
{
	if (!CanReturn(World))
	{ Error = TEXT("No verified source campaign is available for session exit; remain in the session."); return false; }
	Failure = Message; FailedWorld = World; Armed = false; Returning = true;
	RecoveryTicker = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &UDroidSessionRecovery::ReturnToCampaign), 0.1f);
	return true;
}

void UDroidSessionRecovery::NetworkFailure(UWorld* World, UNetDriver* Driver, ENetworkFailure::Type, const FString& Error)
{
	if (!World && GEngine && Driver)
	{
		const FWorldContext* Context = GEngine->GetWorldContextFromPendingNetGameNetDriver(Driver);
		if (Context && Context->OwningGameInstance == GetGameInstance()) { World = Context->World(); }
	}
	RecordFailure(World, Error);
}

void UDroidSessionRecovery::TravelFailure(UWorld* World, ETravelFailure::Type, const FString& Error)
{
	if (Returning && World && World->GetGameInstance() == GetGameInstance())
	{
		if (AGeneratedCampaignGameMode* Mode = World->GetAuthGameMode<AGeneratedCampaignGameMode>(); Mode && Mode->IsSessionEnding()) { Mode->AbortSessionEnd(); }
		Returning = false; Armed = true;
		Failure = TEXT("Session exit travel failed: ") + (Error.IsEmpty() ? TEXT("No further details.") : Error) + TEXT(". Retry returning to the source campaign.");
		FailedWorld.Reset();
		UE_LOG(LogTemp, Warning, TEXT("%s"), *Failure);
		return;
	}
	RecordFailure(World, Error);
}

void UDroidSessionRecovery::RecordFailure(UWorld* World, const FString& Error)
{
	if (!Armed || Returning || !World || World->GetGameInstance() != GetGameInstance()) { return; }
	UE_LOG(LogTemp, Display, TEXT("SessionRecovery captured connection failure."));
	Armed = false; Failure = TEXT("Connection failed or was lost: ") + (Error.IsEmpty() ? TEXT("No further details.") : Error) +
		TEXT(" Returned to the saved source campaign. Guest profiles remain locked until their transfer is safely recovered.");
	FailedWorld = World;
	RecoveryTicker = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &UDroidSessionRecovery::ReturnToCampaign), 1.0f);
}

bool UDroidSessionRecovery::ReturnToCampaign(float)
{
	UWorld* World = GetGameInstance() ? GetGameInstance()->GetWorld() : nullptr;
	APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	if (!PC) { return true; }
	Returning = true;
	UE_LOG(LogTemp, Display, TEXT("SessionRecovery returning to source campaign."));
	PC->ClientTravel(TEXT("/Game/Generated/CampaignEntry?CampaignSlot=") + Slot, TRAVEL_Absolute);
	return false;
}

bool UDroidSessionRecovery::TakeFailure(UWorld* World, FString& OutMessage)
{
	if (!World || Failure.IsEmpty()) { return false; }
	if (!Returning && Armed && !FailedWorld.IsValid()) { OutMessage = MoveTemp(Failure); return true; }
	if (!Returning || World == FailedWorld.Get() || World->GetNetMode() != NM_Standalone ||
		!World->GetMapName().Contains(TEXT("CampaignEntry"))) { return false; }
	OutMessage = MoveTemp(Failure); Returning = false; Armed = false; FailedWorld.Reset(); return true;
}
