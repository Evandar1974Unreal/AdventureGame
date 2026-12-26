#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LevelMechanism.generated.h"

UCLASS()
class LEVELGENERATOR_API ALevelMechanism : public AActor
{
	GENERATED_BODY()
public:
	ALevelMechanism();
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<class UStaticMeshComponent> Mesh;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) int32 StableId = 0;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) bool bLift = false;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) bool bOpen = false;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) bool bBlocked = false;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) int32 RequiredFlags = 0;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) FVector Bottom = FVector::ZeroVector;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) FVector Top = FVector::ZeroVector;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) float Travel = 0;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) float Target = 0;
	bool Use(int32 Flags, bool bUpperCall, FString& Error, bool bTravel = false);
	void Restore(float Position, float Destination, bool Open);
	virtual void Tick(float DeltaSeconds) override;
};
