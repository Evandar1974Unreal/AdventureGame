#include "LevelNavigation.h"
#include "LevelMechanism.h"
#include "GeneratedLevel.h"
#include "NavLinkCustomComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Navigation/PathFollowingComponent.h"

namespace
{
	UPathFollowingComponent* LiftPath(const ACharacter* Character)
	{
		return Character && Character->GetController() ? Character->GetController()->FindComponentByClass<UPathFollowingComponent>() : nullptr;
	}

	bool LiftRequestCurrent(const ACharacter* Character, const UPathFollowingComponent* Path, FAIRequestID Request)
	{
		return !Request.IsValid() || (Path && LiftPath(Character) == Path &&
			Path->GetCurrentRequestId().GetID() == Request.GetID() && Path->GetStatus() == EPathFollowingStatus::Paused);
	}
}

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

void ALevelNavigationData::PostInitProperties()
{
	Super::PostInitProperties();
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
	if (Passenger == Character || Waiting.ContainsByPredicate([Character](const FLevelLiftTicket& Ticket) { return Ticket.Character == Character; })) { return; }
	FAIRequestID Request;
	UPathFollowingComponent* Path = LiftPath(Character);
	if (Path && Path->GetStatus() == EPathFollowingStatus::Moving)
	{
		Request = Path->GetCurrentRequestId();
		Path->PauseMove(Request, EPathFollowingVelocityMode::Reset);
	}
	if (IsValid(Passenger))
	{
		FLevelLiftTicket Ticket;
		Ticket.Character = Character; Ticket.Destination = Point; Ticket.Path = Path; Ticket.Request = Request;
		Waiting.Add(Ticket);
		return;
	}
	Passenger = Character;
	PassengerPath = Path;
	PassengerRequest = Request;
	Destination = Point;
	Phase = 0;
}

void ALevelLiftLink::ReleasePassenger(ACharacter* Character, UPathFollowingComponent* Path, FAIRequestID Request)
{
	if (!Request.IsValid()) { if (IsValid(Character)) { ResumePathFollowing(Character); } return; }
	if (!IsValid(Path) || Path->GetCurrentRequestId().GetID() != Request.GetID() || Path->GetStatus() != EPathFollowingStatus::Paused) { return; }
	Path->FinishUsingCustomLink(GetSmartLinkComp());
	if (IsValid(Character) && LiftPath(Character) == Path) { Path->ResumeMove(Request); }
	else { Path->AbortMove(*this, FPathFollowingResultFlags::OwnerFinished, Request); }
}

void ALevelLiftLink::CancelPassenger(ACharacter* Character)
{
	for (const FLevelLiftTicket& Ticket : Waiting)
	{ if (Ticket.Character == Character) { ReleasePassenger(Character, Ticket.Path.Get(), Ticket.Request); } }
	Waiting.RemoveAll([Character](const FLevelLiftTicket& Ticket) { return Ticket.Character == Character; });
	if (Passenger == Character)
	{
		ReleasePassenger(Character, PassengerPath.Get(), PassengerRequest);
		Passenger = nullptr;
		PassengerPath.Reset();
		PassengerRequest = FAIRequestID();
		Phase = 0;
	}
}

void ALevelLiftLink::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (IsValid(Passenger)) { ReleasePassenger(Passenger, PassengerPath.Get(), PassengerRequest); }
	for (const FLevelLiftTicket& Ticket : Waiting) { ReleasePassenger(Ticket.Character, Ticket.Path.Get(), Ticket.Request); }
	Passenger = nullptr; PassengerPath.Reset(); PassengerRequest = FAIRequestID(); Waiting.Empty();
	Super::EndPlay(EndPlayReason);
}

void ALevelLiftLink::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!IsValid(Lift))
	{
		if (IsValid(Passenger)) { CancelPassenger(Passenger); }
		while (!Waiting.IsEmpty()) { CancelPassenger(Waiting[0].Character); }
		SetSmartLinkEnabled(false);
		return;
	}
	const AGeneratedLevel* Level = Cast<AGeneratedLevel>(GetOwner());
	const bool Powered = Level && (Level->ProgressFlags & Lift->RequiredFlags) == Lift->RequiredFlags;
	if (IsValid(Passenger) && (!Passenger->GetActorEnableCollision() || !LiftRequestCurrent(Passenger, PassengerPath.Get(), PassengerRequest)))
	{
		ReleasePassenger(Passenger, PassengerPath.Get(), PassengerRequest);
		Passenger = nullptr;
		PassengerPath.Reset();
		PassengerRequest = FAIRequestID();
	}
	while (!IsValid(Passenger) && !Waiting.IsEmpty())
	{
		const FLevelLiftTicket Ticket = Waiting[0];
		Waiting.RemoveAt(0);
		if (IsValid(Ticket.Character) && Ticket.Character->GetActorEnableCollision() && LiftRequestCurrent(Ticket.Character, Ticket.Path.Get(), Ticket.Request))
		{
			Passenger = Ticket.Character; PassengerPath = Ticket.Path; PassengerRequest = Ticket.Request; Destination = Ticket.Destination; Phase = 0;
		}
		else { ReleasePassenger(Ticket.Character, Ticket.Path.Get(), Ticket.Request); }
	}
	SetSmartLinkEnabled(Powered);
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
	if (Phase == 1 && FVector::DistSquared2D(Passenger->GetActorLocation(), TargetPoint) < 2500 &&
		Passenger->GetCharacterMovement()->GetMovementBase() == Lift->Mesh)
	{
		Passenger->GetCharacterMovement()->StopMovementKeepPathing();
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
			Passenger->GetCharacterMovement()->StopMovementKeepPathing();
			ReleasePassenger(Passenger, PassengerPath.Get(), PassengerRequest);
			Passenger = nullptr;
			PassengerPath.Reset();
			PassengerRequest = FAIRequestID();
		}
	}
}
