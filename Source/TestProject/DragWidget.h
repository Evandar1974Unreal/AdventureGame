// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/DragDropOperation.h"
#include "DragWidget.generated.h"

/**
 *
 */
UCLASS()
class TESTPROJECT_API UDragWidget : public UDragDropOperation
{
	GENERATED_BODY()
public:
	UDragWidget(const FObjectInitializer& ObjectInitializer);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DragWidget")
	class UUserWidget* WidgetToDrag = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DragWidget")
	FVector2D DragOffset = FVector2D(0, 0);

};
