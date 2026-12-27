#include "LevelMechanism.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Engine/OverlapResult.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "EngineUtils.h"
#include "UObject/ConstructorHelpers.h"
#include "Net/UnrealNetwork.h"

ALevelMechanism::ALevelMechanism()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true; bAlwaysRelevant = true; SetReplicateMovement(true);
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	Mesh->SetStaticMesh(Cube.Object);
	Mesh->SetMobility(EComponentMobility::Movable);
	Mesh->SetCollisionProfileName(TEXT("BlockAll"));
}

bool ALevelMechanism::Use(int32 Flags, bool bUpperCall, FString& Error, bool bTravel)
{
	if (!HasAuthority()) { Error = TEXT("Mechanisms can only be operated by the server."); return false; }
	if ((Flags & RequiredFlags) != RequiredFlags)
	{
		Error = TEXT("Locked: find the keycard, activate the switch, or restore power.");
		return false;
	}
	if (bLift)
	{
		Target = bTravel ? 1.0f - Target : bUpperCall ? 1.0f : 0.0f;
		return true;
	}
	if (bOpen)
	{
		TArray<FOverlapResult> Overlaps;
		FCollisionQueryParams Query(SCENE_QUERY_STAT(LevelDoorClose), false, this);
		if (GetWorld()->OverlapMultiByObjectType(Overlaps, Bottom, GetActorQuat(), FCollisionObjectQueryParams(ECC_Pawn),
			FCollisionShape::MakeBox(Mesh->GetStaticMesh()->GetBounds().BoxExtent * GetActorScale3D()), Query))
		{
			Error = TEXT("Doorway obstructed.");
			return false;
		}
	}
	bOpen = !bOpen;
	Mesh->SetCollisionEnabled(bOpen ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryAndPhysics);
	Mesh->SetVisibility(!bOpen);
	return true;
}

void ALevelMechanism::Restore(float Position, float Destination, bool Open)
{
	Travel = Position; Target = Destination; bOpen = Open;
	if (bLift) { SetActorLocation(FMath::Lerp(Bottom, Top, Travel)); }
	else
	{
		Mesh->SetCollisionEnabled(bOpen ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryAndPhysics);
		Mesh->SetVisibility(!bOpen);
	}
}

void ALevelMechanism::OnRep_Open()
{
	Mesh->SetCollisionEnabled(bOpen ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryAndPhysics);
	Mesh->SetVisibility(!bOpen);
}

void ALevelMechanism::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ALevelMechanism, StableId); DOREPLIFETIME(ALevelMechanism, bLift); DOREPLIFETIME(ALevelMechanism, bOpen);
	DOREPLIFETIME(ALevelMechanism, bBlocked); DOREPLIFETIME(ALevelMechanism, RequiredFlags);
	DOREPLIFETIME(ALevelMechanism, Bottom); DOREPLIFETIME(ALevelMechanism, Top);
	DOREPLIFETIME(ALevelMechanism, Travel); DOREPLIFETIME(ALevelMechanism, Target);
}

void ALevelMechanism::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!HasAuthority() || !bLift || FMath::IsNearlyEqual(Travel, Target)) { return; }
	for (TActorIterator<ACharacter> It(GetWorld()); It; ++It)
	{
		Mesh->IgnoreActorWhenMoving(*It, It->GetCharacterMovement()->GetMovementBase() == Mesh);
	}
	const float Next = FMath::FInterpConstantTo(Travel, Target, DeltaSeconds, 0.25f);
	FHitResult Hit;
	SetActorLocation(FMath::Lerp(Bottom, Top, Next), true, &Hit);
	if (Hit.bBlockingHit && !bBlocked)
	{
		UE_LOG(LogTemp, Warning, TEXT("Lift %d obstructed by %s; waiting for clearance."), StableId, *GetNameSafe(Hit.GetActor()));
	}
	bBlocked = Hit.bBlockingHit;
	if (!bBlocked) { Travel = Next; }
}
