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
	UPROPERTY(Replicated, VisibleAnywhere, BlueprintReadOnly) int32 StableId = 0;
	UPROPERTY(Replicated, VisibleAnywhere, BlueprintReadOnly) bool bLift = false;
	UPROPERTY(ReplicatedUsing=OnRep_Open, VisibleAnywhere, BlueprintReadOnly) bool bOpen = false;
	UPROPERTY(Replicated, VisibleAnywhere, BlueprintReadOnly) bool bBlocked = false;
	UPROPERTY(Replicated, VisibleAnywhere, BlueprintReadOnly) int32 RequiredFlags = 0;
	UPROPERTY(Replicated, VisibleAnywhere, BlueprintReadOnly) FVector Bottom = FVector::ZeroVector;
	UPROPERTY(Replicated, VisibleAnywhere, BlueprintReadOnly) FVector Top = FVector::ZeroVector;
	UPROPERTY(Replicated, VisibleAnywhere, BlueprintReadOnly) float Travel = 0;
	UPROPERTY(Replicated, VisibleAnywhere, BlueprintReadOnly) float Target = 0;
	bool Use(int32 Flags, bool bUpperCall, FString& Error, bool bTravel = false);
	void Restore(float Position, float Destination, bool Open);
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
private:
	UFUNCTION() void OnRep_Open();
};
