#include "LevelNavigation.h"
#include "LevelMechanism.h"
#include "GeneratedLevel.h"
#include "NavLinkCustomComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

void ULevelNavigationSystem::PostInitProperties()
{
	Super::PostInitProperties();
	FNavDataConfig Agent(34, 176);
	Agent.Name = TEXT("GeneratedDroid");
	Agent.SetNavDataClass(ALevelNavigationData::StaticClass());
	SupportedAgents = { Agent };
	SupportedAgentsMask.Empty();
	SupportedAgentsMask.Set(0);
	SupportedAgentsMask.MarkInitialized();
	DefaultAgentName = Agent.Name;
}

ALevelNavigationData::ALevelNavigationData()
{
	RuntimeGeneration = ERuntimeGenerationType::Dynamic;
}

ALevelLiftLink::ALevelLiftLink()
{
	PrimaryActorTick.bCanEverTick = true;
	bSmartLinkIsRelevant = true;
	PointLinks.Empty();
	OnSmartLinkReached.AddDynamic(this, &ALevelLiftLink::Reached);
}

void ALevelLiftLink::Configure(ALevelMechanism* InLift, const FVector& Start, const FVector& End)
{
	Lift = InLift;
	GetSmartLinkComp()->SetLinkData(Start - GetActorLocation(), End - GetActorLocation(), ENavLinkDirection::BothWays);
	SetSmartLinkEnabled(false);
}

void ALevelLiftLink::Reached(AActor* Agent, const FVector& Point)
{
	ACharacter* Character = Cast<ACharacter>(Agent);
	if (!Character)
	{
		ResumePathFollowing(Agent);
		return;
	}
	if (IsValid(Passenger))
	{
		if (Passenger != Character && !Waiting.ContainsByPredicate([Character](const FLevelLiftTicket& T) { return T.Character == Character; }))
		{
			FLevelLiftTicket Ticket;
			Ticket.Character = Character; Ticket.Destination = Point;
			Waiting.Add(Ticket);
		}
		return;
	}
	Passenger = Character;
	Destination = Point;
	Phase = 0;
}

void ALevelLiftLink::CancelPassenger(ACharacter* Character)
{
	Waiting.RemoveAll([Character](const FLevelLiftTicket& Ticket) { return Ticket.Character == Character; });
	if (Passenger == Character)
	{
		ResumePathFollowing(Character);
		Passenger = nullptr;
		Phase = 0;
	}
}

void ALevelLiftLink::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!IsValid(Lift)) { return; }
	const AGeneratedLevel* Level = Cast<AGeneratedLevel>(GetOwner());
	const bool Powered = Level && (Level->ProgressFlags & Lift->RequiredFlags) == Lift->RequiredFlags;
	if (IsValid(Passenger) && !Passenger->GetActorEnableCollision())
	{
		ResumePathFollowing(Passenger);
		Passenger = nullptr;
	}
	while (!IsValid(Passenger) && !Waiting.IsEmpty())
	{
		const FLevelLiftTicket Ticket = Waiting[0];
		Waiting.RemoveAt(0);
		if (IsValid(Ticket.Character) && Ticket.Character->GetActorEnableCollision())
		{
			Passenger = Ticket.Character; Destination = Ticket.Destination; Phase = 0;
		}
	}
	SetSmartLinkEnabled(Powered && !IsValid(Passenger));
	if (!IsValid(Passenger) || !Powered) { return; }
	const bool UpperDestination = Destination.Z > Lift->Bottom.Z + 100;
	const float DestinationTravel = UpperDestination ? 1.0f : 0.0f;
	const float BoardingTravel = 1.0f - DestinationTravel;
	FVector TargetPoint = Lift->GetActorLocation();
	if (Phase == 0)
	{
		Lift->Target = BoardingTravel;
		if (!FMath::IsNearlyEqual(Lift->Travel, BoardingTravel, 0.01f)) { return; }
		Phase = 1;
	}
	if (Phase == 1 && FVector::DistSquared2D(Passenger->GetActorLocation(), TargetPoint) < 2500)
	{
		Passenger->SetBase(Lift->Mesh);
		Lift->Target = DestinationTravel;
		Phase = 2;
	}
	if (Phase == 2)
	{
		if (!FMath::IsNearlyEqual(Lift->Travel, DestinationTravel, 0.01f)) { return; }
		Phase = 3;
	}
	if (Phase == 3) { TargetPoint = Destination; }
	if (Phase == 1 || Phase == 3)
	{
		const FVector Direction = FVector(TargetPoint.X - Passenger->GetActorLocation().X, TargetPoint.Y - Passenger->GetActorLocation().Y, 0);
		Passenger->AddMovementInput(Direction.GetSafeNormal());
		if (Phase == 3 && Direction.SizeSquared() < 2500)
		{
			ResumePathFollowing(Passenger);
			Passenger = nullptr;
		}
	}
}
