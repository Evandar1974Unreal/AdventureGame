// Fill out your copyright notice in the Description page of Project Settings.


#include "UsableActor.h"
#include <Components/StaticMeshComponent.h>
#include <Components/SceneComponent.h>
#include <Sound/SoundBase.h>
#include "Sound/SoundCue.h"
#include "Kismet/GameplayStatics.h"

// Sets default values
AUsableActor::AUsableActor()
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
void AUsableActor::BeginPlay()
{
	Super::BeginPlay();
	
}

// Called every frame
void AUsableActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}


void AUsableActor::OnRep_WasUsed()
{
	OnWasUsed();
}

bool AUsableActor::OnWasUsed()
{
	if (UsedSound)
	{
		UGameplayStatics::PlaySoundAtLocation(GetWorld(), UsedSound, GetActorLocation());
	}
	return true;
}

void AUsableActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	
}

void AUsableActor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);	
}

bool AUsableActor::OnActorUsed_Implementation(APlayerController* PlayerController)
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

FText AUsableActor::GetUseActionText_Implementation()
{
	FText ActionText = FText::FromString(FString::Printf(TEXT("%s %s"), *Action.ToString(), *FText::FromName(ActorName).ToString()));
	UE_LOG(LogTemp, Warning, TEXT("Action: %s"), *ActionText.ToString());
	return ActionText;
}

bool AUsableActor::GetIsActorUsable_Implementation()
{
	return bIsUsable;
}

bool AUsableActor::EndOutlineFocus_Implementation()
{
	StaticMesh->SetRenderCustomDepth(false);
	return true;
}

bool AUsableActor::BeginOutlineFocus_Implementation()
{
	StaticMesh->SetRenderCustomDepth(true);
	return true;
}

