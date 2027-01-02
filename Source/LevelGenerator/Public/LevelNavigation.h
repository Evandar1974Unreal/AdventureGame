#pragma once

#include "CoreMinimal.h"
#include "AITypes.h"
#include "NavMesh/NavMeshBoundsVolume.h"
#include "NavMesh/RecastNavMesh.h"
#include "Navigation/NavLinkProxy.h"
#include "NavigationSystem.h"
#include "LevelNavigation.generated.h"

UCLASS()
class LEVELGENERATOR_API ULevelNavigationSystem : public UNavigationSystemV1
{
	GENERATED_BODY()
public:
	virtual void PostInitProperties() override;
};

UCLASS()
class LEVELGENERATOR_API ALevelNavigationBounds : public ANavMeshBoundsVolume
{
	GENERATED_BODY()
public:
	FBox Area = FBox(ForceInit);
	virtual FBox GetComponentsBoundingBox(bool bNonColliding = false, bool bIncludeFromChildActors = false) const override { return Area; }
};

UCLASS()
class LEVELGENERATOR_API ALevelNavigationData : public ARecastNavMesh
{
	GENERATED_BODY()
public:
	virtual void PostInitProperties() override;
};

USTRUCT()
struct FLevelLiftTicket
{
	GENERATED_BODY()
	UPROPERTY() TObjectPtr<class ACharacter> Character;
	UPROPERTY() FVector Destination = FVector::ZeroVector;
	TWeakObjectPtr<class UPathFollowingComponent> Path;
	FAIRequestID Request;
};

UCLASS()
class LEVELGENERATOR_API ALevelLiftLink : public ANavLinkProxy
{
	GENERATED_BODY()
public:
	ALevelLiftLink();
	UPROPERTY() TObjectPtr<class ALevelMechanism> Lift;
	UPROPERTY() TObjectPtr<class ACharacter> Passenger;
	FVector Destination = FVector::ZeroVector;
	TWeakObjectPtr<class UPathFollowingComponent> PassengerPath;
	FAIRequestID PassengerRequest;
	int32 Phase = 0;
	UPROPERTY() TArray<FLevelLiftTicket> Waiting;
	void Configure(class ALevelMechanism* InLift, const FVector& Start, const FVector& End);
	void CancelPassenger(class ACharacter* Character);
	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
private:
	void ReleasePassenger(class ACharacter* Character, class UPathFollowingComponent* Path, FAIRequestID Request);
	UFUNCTION() void Reached(AActor* Agent, const FVector& Point);
};
