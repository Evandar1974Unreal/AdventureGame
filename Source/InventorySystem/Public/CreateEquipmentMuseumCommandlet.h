#pragma once

#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "CreateEquipmentMuseumCommandlet.generated.h"

UCLASS()
class INVENTORYSYSTEM_API UCreateEquipmentMuseumCommandlet : public UCommandlet
{
	GENERATED_BODY()
public:
	UCreateEquipmentMuseumCommandlet();
	virtual int32 Main(const FString& Parameters) override;
};
