#pragma once

#include "CoreMinimal.h"
#include "BaseUsableActor.h"
#include "LevelRecipe.h"
#include "GeneratedChargingPoint.generated.h"

UENUM(BlueprintType)
enum class EChargingPointKind : uint8 { Console, WallSocket };

UCLASS()
class INVENTORYSYSTEM_API AGeneratedChargingPoint : public ABaseUsableActor
{
	GENERATED_BODY()
public:
	AGeneratedChargingPoint();
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) EChargingPointKind Kind = EChargingPointKind::Console;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<class UStaticMeshComponent> Socket;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<class UTextRenderComponent> Label;
	UPROPERTY() TObjectPtr<class AGeneratedLevel> Level;
	UPROPERTY(VisibleAnywhere) int32 RequiredFlags = 0;
	UPROPERTY(VisibleAnywhere) int32 StableId = 0;
	float Rate() const { return Kind == EChargingPointKind::Console ? 20.f : 5.f; }
	bool ChargesInternal() const { return Droid.IsValid() && TargetIndex == INDEX_NONE; }
	void Configure(EChargingPointKind InKind, class AGeneratedLevel* InLevel, int32 RoomId, int32 Flags);
	static bool Placement(const FLevelLayout& Layout, const FLevelRoom& Room, EChargingPointKind Kind, FTransform& Transform);
	bool Connect(class AGeneratedCampaignController* Controller, int32 BagIndex = INDEX_NONE);
	virtual bool OnActorUsed_Implementation(APlayerController* Controller) override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
private:
	TWeakObjectPtr<class AGeneratedCampaignPlayer> Droid;
	TWeakObjectPtr<class AGeneratedCampaignController> User;
	int32 TargetIndex = INDEX_NONE;
	FGuid TargetIdentity;
	bool InReach(const class AGeneratedCampaignPlayer& Player) const;
	void Disconnect(const FString& Reason);
};
