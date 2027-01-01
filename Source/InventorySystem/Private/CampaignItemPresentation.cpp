#include "CampaignItemPresentation.h"
#include "Itemisation.h"
#include "Animation/AnimSequenceBase.h"
#include "Engine/SkeletalMesh.h"

const FCampaignItemVisual* UCampaignItemPresentation::Find(FName DefinitionId) const
{
	return Items.FindByPredicate([DefinitionId](const FCampaignItemVisual& Visual) { return Visual.DefinitionId == DefinitionId; });
}

bool UCampaignItemPresentation::Validate(const UItemCatalog& Catalog, FString& Error) const
{
	Error.Empty();
	TSet<FName> Seen;
	for (const FCampaignItemVisual& Visual : Items)
	{
		const FItemDefinition* Definition = Catalog.Definitions.FindByPredicate([&](const FItemDefinition& Item) { return Item.Id == Visual.DefinitionId; });
		if (Visual.DefinitionId.IsNone() || Seen.Contains(Visual.DefinitionId) || !Definition)
		{ Error = FString::Printf(TEXT("Unknown or duplicate item presentation definition: %s"), *Visual.DefinitionId.ToString()); return false; }
		Seen.Add(Visual.DefinitionId);
		if ((!Visual.PickupMesh && !Visual.Icon && !Visual.ArmourMesh && !Visual.WeaponMesh) ||
			(Visual.ArmourMesh && int32(Definition->Slot) >= int32(E_EquipmentSlot::ES_Weapon)) ||
			(Visual.WeaponMesh && (Definition->Slot != E_EquipmentSlot::ES_Weapon || Visual.WeaponSocket.IsNone() || !Visual.WeaponTransform.IsValid())) ||
			((Visual.WeaponAttackAnimation || Visual.WeaponReloadAnimation) && (!Visual.WeaponMesh || !Visual.WeaponMesh->GetSkeleton())) ||
			(Visual.WeaponAttackAnimation && Visual.WeaponMesh && Visual.WeaponAttackAnimation->GetSkeleton() != Visual.WeaponMesh->GetSkeleton()) ||
			(Visual.WeaponReloadAnimation && Visual.WeaponMesh && Visual.WeaponReloadAnimation->GetSkeleton() != Visual.WeaponMesh->GetSkeleton()))
		{ Error = FString::Printf(TEXT("Invalid or incompatible presentation for %s"), *Visual.DefinitionId.ToString()); return false; }
	}
	return true;
}
