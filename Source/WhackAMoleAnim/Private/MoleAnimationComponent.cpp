// MoleAnimationComponent.cpp

#include "MoleAnimationComponent.h"
#include "Kismet/GameplayStatics.h"

UMoleAnimationComponent::UMoleAnimationComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.bStartWithTickEnabled = false;
}

void UMoleAnimationComponent::BeginPlay()
{
    Super::BeginPlay();

    AActor* Owner = GetOwner();
    if (!Owner) return;

    HiddenLocation = Owner->GetActorLocation();
    UpLocation = HiddenLocation + FVector(0.0f, 0.0f, PopUpHeight);
    OriginalScale = Owner->GetActorScale3D();
}

// --- Blueprint-callable functions ---

void UMoleAnimationComponent::PopUp()
{
    if (CurrentState != EMoleState::Hidden) return;

    CurrentState = EMoleState::Rising;
    AnimTimer = 0.0f;
    SetComponentTickEnabled(true);

    if (PopUpSound && GetOwner())
    {
        UGameplayStatics::PlaySoundAtLocation(this, PopUpSound, GetOwner()->GetActorLocation());
    }
}

void UMoleAnimationComponent::Retreat()
{
    if (CurrentState == EMoleState::Hidden || CurrentState == EMoleState::Retreating || CurrentState == EMoleState::Hit)
        return;

    CurrentState = EMoleState::Retreating;
    AnimTimer = 0.0f;

    if (RetreatSound && GetOwner())
    {
        UGameplayStatics::PlaySoundAtLocation(this, RetreatSound, GetOwner()->GetActorLocation());
    }
}

void UMoleAnimationComponent::OnHammerHit()
{
    if (CurrentState != EMoleState::Idle && CurrentState != EMoleState::Rising) return;

    AActor* Owner = GetOwner();
    if (!Owner) return;

    CurrentState = EMoleState::Hit;
    AnimTimer = 0.0f;
    HitStartLocation = Owner->GetActorLocation();

    if (HitSound)
    {
        UGameplayStatics::PlaySoundAtLocation(this, HitSound, Owner->GetActorLocation());
    }

    OnMoleHit.Broadcast();
}

void UMoleAnimationComponent::ResetToHidden()
{
    AActor* Owner = GetOwner();
    if (!Owner) return;

    CurrentState = EMoleState::Hidden;
    AnimTimer = 0.0f;
    IdleTimer = 0.0f;
    IdleWiggleTime = 0.0f;

    Owner->SetActorLocation(HiddenLocation);
    Owner->SetActorScale3D(OriginalScale);
    SetComponentTickEnabled(false);
}

// --- Tick ---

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

// --- Animation state updates ---

void UMoleAnimationComponent::UpdateRising(float DeltaTime)
{
    AActor* Owner = GetOwner();
    if (!Owner) return;

    AnimTimer += DeltaTime;
    float Alpha = FMath::Clamp(AnimTimer / PopUpDuration, 0.0f, 1.0f);
    float Eased = EaseOutBack(Alpha);

    FVector NewLocation = FMath::Lerp(HiddenLocation, UpLocation, Eased);
    Owner->SetActorLocation(NewLocation);

    if (Alpha >= 1.0f)
    {
        CurrentState = EMoleState::Idle;
        IdleTimer = 0.0f;
        IdleWiggleTime = 0.0f;
        OnMoleFullyUp.Broadcast();
    }
}

void UMoleAnimationComponent::UpdateIdle(float DeltaTime)
{
    AActor* Owner = GetOwner();
    if (!Owner) return;

    IdleTimer += DeltaTime;
    IdleWiggleTime += DeltaTime;

    // Subtle side-to-side wiggle so the mole feels alive
    float WiggleOffset = FMath::Sin(IdleWiggleTime * IdleWiggleSpeed * 2.0f * UE_PI) * IdleWiggleAmplitude;
    FVector WiggleLocation = UpLocation + FVector(WiggleOffset, 0.0f, 0.0f);
    Owner->SetActorLocation(WiggleLocation);

    // Auto-retreat after idle duration
    if (IdleTimer >= IdleDuration)
    {
        Retreat();
    }
}

void UMoleAnimationComponent::UpdateHit(float DeltaTime)
{
    AActor* Owner = GetOwner();
    if (!Owner) return;

    AnimTimer += DeltaTime;
    float Alpha = FMath::Clamp(AnimTimer / HitAnimDuration, 0.0f, 1.0f);

    // Phase 1 (0-40%): Squash — scale stretches wide and flattens
    // Phase 2 (40-100%): Sink into hole while recovering scale
    if (Alpha < 0.4f)
    {
        float SquashAlpha = Alpha / 0.4f;
        float Eased = EaseOutBack(SquashAlpha);
        FVector NewScale = FMath::Lerp(OriginalScale, OriginalScale * HitSquashScale, Eased);
        Owner->SetActorScale3D(NewScale);
    }
    else
    {
        float SinkAlpha = (Alpha - 0.4f) / 0.6f;
        float Eased = EaseInQuad(SinkAlpha);

        // Sink from hit position to hidden (using stored start, not current, for smooth motion)
        FVector NewLocation = FMath::Lerp(HitStartLocation, HiddenLocation, Eased);
        Owner->SetActorLocation(NewLocation);

        // Recover scale back to original
        FVector NewScale = FMath::Lerp(OriginalScale * HitSquashScale, OriginalScale, Eased);
        Owner->SetActorScale3D(NewScale);
    }

    if (Alpha >= 1.0f)
    {
        Owner->SetActorLocation(HiddenLocation);
        Owner->SetActorScale3D(OriginalScale);
        CurrentState = EMoleState::Hidden;
        SetComponentTickEnabled(false);
        OnMoleHidden.Broadcast();
    }
}

void UMoleAnimationComponent::UpdateRetreating(float DeltaTime)
{
    AActor* Owner = GetOwner();
    if (!Owner) return;

    AnimTimer += DeltaTime;
    float Alpha = FMath::Clamp(AnimTimer / RetreatDuration, 0.0f, 1.0f);
    float Eased = EaseInQuad(Alpha);

    FVector NewLocation = FMath::Lerp(UpLocation, HiddenLocation, Eased);
    Owner->SetActorLocation(NewLocation);

    if (Alpha >= 1.0f)
    {
        Owner->SetActorLocation(HiddenLocation);
        CurrentState = EMoleState::Hidden;
        SetComponentTickEnabled(false);
        OnMoleHidden.Broadcast();
    }
}

// --- Easing curves ---

float UMoleAnimationComponent::EaseOutBack(float T) const
{
    // Overshoots slightly then settles — gives a satisfying "pop" feel in VR
    const float C1 = 1.70158f;
    const float C3 = C1 + 1.0f;
    return 1.0f + C3 * FMath::Pow(T - 1.0f, 3.0f) + C1 * FMath::Pow(T - 1.0f, 2.0f);
}

float UMoleAnimationComponent::EaseInQuad(float T) const
{
    return T * T;
}
