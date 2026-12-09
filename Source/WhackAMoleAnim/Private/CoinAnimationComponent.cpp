// CoinAnimationComponent.cpp

#include "CoinAnimationComponent.h"
#include "Components/SceneComponent.h"
#include "GameFramework/Actor.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundAttenuation.h"

UCoinAnimationComponent::UCoinAnimationComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

void UCoinAnimationComponent::BeginPlay()
{
	Super::BeginPlay();

	AActor* Owner = GetOwner();
	if (!Owner)
	{
		return;
	}

	OriginalScale = Owner->GetActorScale3D();
	if (OriginalScale.IsNearlyZero())
	{
		OriginalScale = FVector::OneVector;
	}
	bCapturedOriginalScale = true;

	if (const USceneComponent* Root = Owner->GetRootComponent())
	{
		if (Root->Mobility != EComponentMobility::Movable)
		{
			UE_LOG(LogTemp, Error, TEXT("CoinAnimationComponent on '%s': RootComponent Mobility is not Movable! Set Mobility to Movable so the coin can animate."), *Owner->GetName());
		}
	}

	if (bAutoPlayOnBeginPlay)
	{
		PlayCoinAnimation(Owner->GetActorLocation());
	}
}

void UCoinAnimationComponent::PlayCoinAnimation(FVector SpawnLocation)
{
	AActor* Owner = GetOwner();
	if (!Owner)
	{
		return;
	}

	if (!bCapturedOriginalScale)
	{
		OriginalScale = Owner->GetActorScale3D();
		if (OriginalScale.IsNearlyZero())
		{
			OriginalScale = FVector::OneVector;
		}
		bCapturedOriginalScale = true;
	}

	StartLocation = SpawnLocation;
	EndLocation = SpawnLocation + FVector(0.0f, 0.0f, FloatUpHeight);
	AnimTimer = 0.0f;
	bIsPlaying = true;

	Owner->SetActorLocation(StartLocation);
	Owner->SetActorScale3D(OriginalScale);
	Owner->SetActorHiddenInGame(false);
	SetComponentTickEnabled(true);

	if (CoinSpawnSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, CoinSpawnSound.Get(), StartLocation, 1.0f, 1.0f, 0.0f, SoundAttenuation.Get());
	}
}

void UCoinAnimationComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!bIsPlaying)
	{
		SetComponentTickEnabled(false);
		return;
	}

	AActor* Owner = GetOwner();
	if (!Owner)
	{
		bIsPlaying = false;
		SetComponentTickEnabled(false);
		return;
	}

	AnimTimer += DeltaTime;
	const float Alpha = FMath::Clamp(AnimTimer / FMath::Max(0.05f, AnimDuration), 0.0f, 1.0f);

	// Float upward with cubic ease-out while drifting outward smoothly on multi-coin bursts
	const float EasedAlpha = 1.0f - FMath::Pow(1.0f - Alpha, 3.0f);
	const float LateralAlpha = 1.0f - FMath::Pow(1.0f - Alpha, 2.0f);
	const FVector NewLocation = FMath::Lerp(StartLocation, EndLocation, EasedAlpha) + (LateralDriftOffset * LateralAlpha);
	Owner->SetActorLocation(NewLocation);

	// Spin cleanly around World Z (avoids Euler gimbal lock when the Coin mesh is tilted upright by 90 degrees)
	Owner->AddActorWorldRotation(FRotator(0.0f, SpinSpeed * DeltaTime, 0.0f));

	// Scale down smoothly from OriginalScale to zero in the last 30%
	if (Alpha > 0.7f)
	{
		const float FadeAlpha = (Alpha - 0.7f) / 0.3f;
		Owner->SetActorScale3D(FMath::Lerp(OriginalScale, FVector::ZeroVector, FadeAlpha));
	}

	if (Alpha >= 1.0f)
	{
		bIsPlaying = false;
		SetComponentTickEnabled(false);
		Owner->SetActorHiddenInGame(true);
		Owner->SetActorScale3D(OriginalScale);

		if (CoinCollectSound)
		{
			UGameplayStatics::PlaySoundAtLocation(this, CoinCollectSound.Get(), Owner->GetActorLocation(), 1.0f, 1.0f, 0.0f, SoundAttenuation.Get());
		}

		OnCoinCollected.Broadcast();

		if (bDestroyOwnerOnFinish)
		{
			Owner->Destroy();
		}
	}
}
