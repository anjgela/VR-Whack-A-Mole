// MoleAnimationComponent.cpp

#include "MoleAnimationComponent.h"
#include "Components/SceneComponent.h"
#include "GameFramework/Actor.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundAttenuation.h"

UMoleAnimationComponent::UMoleAnimationComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

void UMoleAnimationComponent::BeginPlay()
{
	Super::BeginPlay();

	EnsureInitialTransformCaptured();

	if (CurrentState == EMoleState::Hidden)
	{
		ResetToHidden();
	}
}

void UMoleAnimationComponent::EnsureInitialTransformCaptured()
{
	if (bHasCapturedInitialTransform)
	{
		return;
	}

	AActor* Owner = GetOwner();
	if (!Owner)
	{
		return;
	}

	if (const USceneComponent* Root = Owner->GetRootComponent())
	{
		if (Root->Mobility != EComponentMobility::Movable)
		{
			UE_LOG(LogTemp, Error, TEXT("MoleAnimationComponent on '%s': RootComponent Mobility is not Movable! Set Mobility to Movable or animation will not move the actor."), *Owner->GetName());
		}
	}

	const FVector InitialLocation = Owner->GetActorLocation();
	if (bPlacedAtUpPosition)
	{
		UpLocation = InitialLocation;
		HiddenLocation = InitialLocation - FVector(0.0f, 0.0f, PopUpHeight);
	}
	else
	{
		HiddenLocation = InitialLocation;
		UpLocation = InitialLocation + FVector(0.0f, 0.0f, PopUpHeight);
	}

	OriginalScale = Owner->GetActorScale3D();
	if (OriginalScale.IsNearlyZero())
	{
		OriginalScale = FVector::OneVector;
	}

	bHasCapturedInitialTransform = true;
}

void UMoleAnimationComponent::PopUp()
{
	EnsureInitialTransformCaptured();

	if (CurrentState != EMoleState::Hidden)
	{
		return;
	}

	AActor* Owner = GetOwner();
	if (!Owner)
	{
		return;
	}

	if (bHideActorWhenHidden)
	{
		Owner->SetActorHiddenInGame(false);
	}

	Owner->SetActorLocation(HiddenLocation);
	Owner->SetActorScale3D(OriginalScale);
	CurrentState = EMoleState::Rising;
	AnimTimer = 0.0f;
	SetComponentTickEnabled(true);

	if (PopUpSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, PopUpSound.Get(), Owner->GetActorLocation(), 1.0f, 1.0f, 0.0f, SoundAttenuation.Get());
	}
}

void UMoleAnimationComponent::Retreat()
{
	if (CurrentState == EMoleState::Hidden || CurrentState == EMoleState::Retreating || CurrentState == EMoleState::Hit)
	{
		return;
	}

	AActor* Owner = GetOwner();
	if (!Owner)
	{
		return;
	}

	RetreatStartLocation = Owner->GetActorLocation();
	CurrentState = EMoleState::Retreating;
	AnimTimer = 0.0f;
	SetComponentTickEnabled(true);

	if (RetreatSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, RetreatSound.Get(), Owner->GetActorLocation(), 1.0f, 1.0f, 0.0f, SoundAttenuation.Get());
	}
}

void UMoleAnimationComponent::OnHammerHit()
{
	if (CurrentState != EMoleState::Idle && CurrentState != EMoleState::Rising)
	{
		return;
	}

	AActor* Owner = GetOwner();
	if (!Owner)
	{
		return;
	}

	CurrentState = EMoleState::Hit;
	AnimTimer = 0.0f;
	HitStartLocation = Owner->GetActorLocation();
	SetComponentTickEnabled(true);

	if (HitSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, HitSound.Get(), Owner->GetActorLocation(), 1.0f, 1.0f, 0.0f, SoundAttenuation.Get());
	}

	OnMoleHit.Broadcast();
}

void UMoleAnimationComponent::ResetToHidden()
{
	EnsureInitialTransformCaptured();

	AActor* Owner = GetOwner();
	if (!Owner)
	{
		return;
	}

	CurrentState = EMoleState::Hidden;
	AnimTimer = 0.0f;
	IdleTimer = 0.0f;
	IdleWiggleTime = 0.0f;

	Owner->SetActorLocation(HiddenLocation);
	Owner->SetActorScale3D(OriginalScale);
	if (bHideActorWhenHidden)
	{
		Owner->SetActorHiddenInGame(true);
	}
	SetComponentTickEnabled(false);
}

void UMoleAnimationComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	switch (CurrentState)
	{
	case EMoleState::Rising:
		UpdateRising(DeltaTime);
		break;
	case EMoleState::Idle:
		UpdateIdle(DeltaTime);
		break;
	case EMoleState::Hit:
		UpdateHit(DeltaTime);
		break;
	case EMoleState::Retreating:
		UpdateRetreating(DeltaTime);
		break;
	case EMoleState::Hidden:
		SetComponentTickEnabled(false);
		break;
	}
}

void UMoleAnimationComponent::UpdateRising(float DeltaTime)
{
	AActor* Owner = GetOwner();
	if (!Owner)
	{
		return;
	}

	AnimTimer += DeltaTime;
	const float Alpha = FMath::Clamp(AnimTimer / FMath::Max(0.01f, PopUpDuration), 0.0f, 1.0f);
	const float Eased = FMath::InterpSinInOut(0.0f, 1.0f, Alpha);

	const FVector NewLocation = FMath::Lerp(HiddenLocation, UpLocation, Eased);
	Owner->SetActorLocation(NewLocation);

	if (Alpha >= 1.0f)
	{
		Owner->SetActorLocation(UpLocation);
		CurrentState = EMoleState::Idle;
		IdleTimer = 0.0f;
		IdleWiggleTime = 0.0f;
		OnMoleFullyUp.Broadcast();
	}
}

void UMoleAnimationComponent::UpdateIdle(float DeltaTime)
{
	AActor* Owner = GetOwner();
	if (!Owner)
	{
		return;
	}

	IdleTimer += DeltaTime;
	IdleWiggleTime += DeltaTime;

	// Subtle side-to-side wiggle so the mole feels alive
	const float WiggleBlend = FMath::Clamp(IdleWiggleTime / 0.15f, 0.0f, 1.0f);
	const float WiggleOffset = FMath::Sin(IdleWiggleTime * IdleWiggleSpeed * 2.0f * UE_PI) * IdleWiggleAmplitude * WiggleBlend;
	const FVector WiggleLocation = UpLocation + FVector(WiggleOffset, 0.0f, 0.0f);
	Owner->SetActorLocation(WiggleLocation);

	if (IdleTimer >= IdleDuration)
	{
		Retreat();
	}
}

void UMoleAnimationComponent::UpdateHit(float DeltaTime)
{
	AActor* Owner = GetOwner();
	if (!Owner)
	{
		return;
	}

	AnimTimer += DeltaTime;
	const float Alpha = FMath::Clamp(AnimTimer / FMath::Max(0.01f, HitAnimDuration), 0.0f, 1.0f);

	// Phase 1 (0-40%): Squash — scale stretches wide and flattens
	// Phase 2 (40-100%): Sink into hole while recovering scale
	if (Alpha < 0.4f)
	{
		const float SquashAlpha = Alpha / 0.4f;
		const float Eased = EaseOutBack(SquashAlpha);
		const FVector NewScale = FMath::Lerp(OriginalScale, OriginalScale * HitSquashScale, Eased);
		Owner->SetActorScale3D(NewScale);
	}
	else
	{
		const float SinkAlpha = (Alpha - 0.4f) / 0.6f;
		const float Eased = EaseInQuad(SinkAlpha);

		const FVector NewLocation = FMath::Lerp(HitStartLocation, HiddenLocation, Eased);
		Owner->SetActorLocation(NewLocation);

		const FVector NewScale = FMath::Lerp(OriginalScale * HitSquashScale, OriginalScale, Eased);
		Owner->SetActorScale3D(NewScale);
	}

	if (Alpha >= 1.0f)
	{
		ResetToHidden();
		OnMoleHidden.Broadcast();
	}
}

void UMoleAnimationComponent::UpdateRetreating(float DeltaTime)
{
	AActor* Owner = GetOwner();
	if (!Owner)
	{
		return;
	}

	AnimTimer += DeltaTime;
	const float Alpha = FMath::Clamp(AnimTimer / FMath::Max(0.01f, RetreatDuration), 0.0f, 1.0f);
	const float Eased = FMath::InterpSinInOut(0.0f, 1.0f, Alpha);

	const FVector NewLocation = FMath::Lerp(RetreatStartLocation, HiddenLocation, Eased);
	Owner->SetActorLocation(NewLocation);

	if (Alpha >= 1.0f)
	{
		ResetToHidden();
		OnMoleHidden.Broadcast();
	}
}

float UMoleAnimationComponent::EaseOutBack(float T) const
{
	const float C1 = 1.70158f;
	const float C3 = C1 + 1.0f;
	return 1.0f + C3 * FMath::Pow(T - 1.0f, 3.0f) + C1 * FMath::Pow(T - 1.0f, 2.0f);
}

float UMoleAnimationComponent::EaseInQuad(float T) const
{
	return T * T;
}
