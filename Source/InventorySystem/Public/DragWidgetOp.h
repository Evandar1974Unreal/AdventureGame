// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/DragDropOperation.h"
#include "DragWidgetOp.generated.h"

/**
 *
 */
UCLASS()
class INVENTORYSYSTEM_API UDragWidgetOp : public UDragDropOperation
{
	GENERATED_BODY()
public:
	UDragWidgetOp(const FObjectInitializer& ObjectInitializer);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DragWidget")
	class UUserWidget* WidgetToDrag = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DragWidget")
	FVector2D DragOffset = FVector2D(0, 0);

};
