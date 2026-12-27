#pragma once

#include "CoreMinimal.h"
#include "GlobalValues.h"
#include "DroidInstructionTypes.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "DroidInstructions.generated.h"

UCLASS()
class INVENTORYSYSTEM_API UDroidInstructions : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
public:
	UFUNCTION(BlueprintPure, Category="Droid|Chip") static int32 Capacity(int32 Mark);
	UFUNCTION(BlueprintPure, Category="Droid|Chip") static bool IsChip(const F_InventoryItem& Item);
	UFUNCTION(BlueprintCallable, Category="Droid|Chip") static bool ValidateProgram(const FDroidProgram& Program, int32 Mark, FString& Error);
	UFUNCTION(BlueprintCallable, Category="Droid|Chip") static bool SetProgram(F_InventoryItem& Chip, const FDroidProgram& Program, FString& Error);
	UFUNCTION(BlueprintCallable, Category="Droid|Chip") static int32 SelectRule(const FDroidProgram& Program, const FDroidRuleContext& Context);
	UFUNCTION(BlueprintPure, Category="Droid|Chip") static FString DescribeRule(const FDroidInstruction& Rule);
	UFUNCTION(BlueprintPure, Category="Droid|Chip") static FDroidProgram StarterProgram();
};
