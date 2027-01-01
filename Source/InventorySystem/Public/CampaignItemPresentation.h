#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "CampaignItemPresentation.generated.h"

class UItemCatalog;
class UStaticMesh;
class USkeletalMesh;
class UTexture2D;
class UAnimSequenceBase;

USTRUCT(BlueprintType)
struct FCampaignItemVisual
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FName DefinitionId;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) TObjectPtr<UStaticMesh> PickupMesh;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) TObjectPtr<UTexture2D> Icon;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) TObjectPtr<UStaticMesh> ArmourMesh;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) TObjectPtr<USkeletalMesh> WeaponMesh;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) TObjectPtr<UAnimSequenceBase> WeaponAttackAnimation;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) TObjectPtr<UAnimSequenceBase> WeaponReloadAnimation;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FName WeaponSocket = TEXT("hand_r");
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FTransform WeaponTransform = FTransform::Identity;
};

UCLASS(BlueprintType)
class INVENTORYSYSTEM_API UCampaignItemPresentation : public UDataAsset
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly) TArray<FCampaignItemVisual> Items;
	bool Validate(const UItemCatalog& Catalog, FString& Error) const;
	const FCampaignItemVisual* Find(FName DefinitionId) const;
};
