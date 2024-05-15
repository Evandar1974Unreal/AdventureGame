// Fill out your copyright notice in the Description page of Project Settings.


#include "BaseUsableActor.h"
#include <Components/StaticMeshComponent.h>
#include <Components/SceneComponent.h>
#include <Sound/SoundBase.h>
#include "Sound/SoundCue.h"
#include "Kismet/GameplayStatics.h"

// Sets default values
ABaseUsableActor::ABaseUsableActor()
{
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	bReplicates = true;
	RootComponent = Root;
	StaticMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("StaticMesh"));
	StaticMesh->SetupAttachment(Root);
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	//PrimaryActorTick.bCanEverTick = true;

}

// Called when the game starts or when spawned
void ABaseUsableActor::BeginPlay()
{
	Super::BeginPlay();
	
}

// Called every frame
void ABaseUsableActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}


void ABaseUsableActor::OnRep_WasUsed()
{
	OnWasUsed();
}

bool ABaseUsableActor::OnWasUsed()
{
	if (UsedSound)
	{
		UGameplayStatics::PlaySoundAtLocation(GetWorld(), UsedSound, GetActorLocation());
	}
	return true;
}

void ABaseUsableActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	
}

void ABaseUsableActor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);	
}

bool ABaseUsableActor::OnActorUsed_Implementation(APlayerController* PlayerController)
{
	if (HasAuthority())
	{
		if (bWasUsed)
		{
			bWasUsed = false;
			return true;
		}
		bWasUsed = true;
		return true;
	}
	return false;
}

FText ABaseUsableActor::GetUseActionText_Implementation()
{
	FText ActionText = FText::FromString(FString::Printf(TEXT("%s %s"), *Action.ToString(), *FText::FromName(ActorName).ToString()));
	return ActionText;
}

bool ABaseUsableActor::GetIsActorUsable_Implementation()
{
	return bIsUsable;
}

bool ABaseUsableActor::EndOutlineFocus_Implementation()
{
	StaticMesh->SetRenderCustomDepth(false);
	return true;
}

bool ABaseUsableActor::BeginOutlineFocus_Implementation()
{
	StaticMesh->SetRenderCustomDepth(true);
	return true;
}

