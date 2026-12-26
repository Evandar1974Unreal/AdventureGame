#pragma once

#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "ValidateGeneratedLevelsCommandlet.generated.h"

UCLASS()
class INVENTORYSYSTEM_API UValidateGeneratedLevelsCommandlet : public UCommandlet
{
	GENERATED_BODY()
public:
	UValidateGeneratedLevelsCommandlet();
	virtual int32 Main(const FString& Parameters) override;
};
