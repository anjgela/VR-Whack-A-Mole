// CoinAnimationComponent.cpp

#include "CoinAnimationComponent.h"
#include "Kismet/GameplayStatics.h"

UCoinAnimationComponent::UCoinAnimationComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.bStartWithTickEnabled = false;
}

void UCoinAnimationComponent::PlayCoinAnimation(FVector SpawnLocation)
{
    AActor* Owner = GetOwner();
    if (!Owner) return;

    StartLocation = SpawnLocation;
    EndLocation = SpawnLocation + FVector(0.0f, 0.0f, FloatUpHeight);
    AnimTimer = 0.0f;
    bIsPlaying = true;

    Owner->SetActorLocation(StartLocation);
    Owner->SetActorHiddenInGame(false);
    SetComponentTickEnabled(true);

    if (CoinSpawnSound)
    {
        UGameplayStatics::PlaySoundAtLocation(this, CoinSpawnSound, StartLocation);
    }
}

void UCoinAnimationComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

    if (!bIsPlaying) return;

    AActor* Owner = GetOwner();
    if (!Owner) return;

    AnimTimer += DeltaTime;
    float Alpha = FMath::Clamp(AnimTimer / AnimDuration, 0.0f, 1.0f);

    // Float upward with ease-out
    float EasedAlpha = 1.0f - FMath::Pow(1.0f - Alpha, 3.0f);
    FVector NewLocation = FMath::Lerp(StartLocation, EndLocation, EasedAlpha);
    Owner->SetActorLocation(NewLocation);

    // Spin around Z axis
    FRotator CurrentRotation = Owner->GetActorRotation();
    CurrentRotation.Yaw += SpinSpeed * DeltaTime;
    Owner->SetActorRotation(CurrentRotation);

    // Scale down in the last 30% for a fade-out feel (since we can't fade static mesh opacity easily)
    if (Alpha > 0.7f)
    {
        float FadeAlpha = (Alpha - 0.7f) / 0.3f;
        float Scale = FMath::Lerp(1.0f, 0.0f, FadeAlpha);
        Owner->SetActorScale3D(FVector(Scale));
    }

    if (Alpha >= 1.0f)
    {
        bIsPlaying = false;
        SetComponentTickEnabled(false);
        Owner->SetActorHiddenInGame(true);
        Owner->SetActorScale3D(FVector(1.0f)); // Reset scale

        if (CoinCollectSound)
        {
            UGameplayStatics::PlaySoundAtLocation(this, CoinCollectSound, Owner->GetActorLocation());
        }

        OnCoinCollected.Broadcast();
    }
}
