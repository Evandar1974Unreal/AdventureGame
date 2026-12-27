#pragma once

#include "CoreMinimal.h"
#include "BaseContainerActor.h"
#include "GeneratedChest.generated.h"

UCLASS()
class INVENTORYSYSTEM_API AGeneratedChest : public ABaseContainerActor
{
	GENERATED_BODY()
public:
	AGeneratedChest();
	UPROPERTY() int32 StableId = INDEX_NONE;
	UPROPERTY() TObjectPtr<class AGeneratedLevel> Level;
	bool CanAccess(const class AGeneratedCampaignController* Controller, FString& Error) const;
	void SetViewer(class AGeneratedCampaignController* Controller);
	void ClearViewer(const class AGeneratedCampaignController* Controller);
	virtual bool OnActorUsed_Implementation(APlayerController* Controller) override;
	virtual void Tick(float DeltaSeconds) override;
protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
private:
	TWeakObjectPtr<class AGeneratedCampaignController> Viewer;
};
