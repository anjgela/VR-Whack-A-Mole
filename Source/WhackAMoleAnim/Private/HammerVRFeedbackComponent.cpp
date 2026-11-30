// HammerVRFeedbackComponent.cpp

#include "HammerVRFeedbackComponent.h"
#include "GameFramework/PlayerController.h"
#include "Haptics/HapticFeedbackEffect_Base.h"
#include "Kismet/GameplayStatics.h"

UHammerVRFeedbackComponent::UHammerVRFeedbackComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.bStartWithTickEnabled = false;
}

void UHammerVRFeedbackComponent::PlayHitFeedback(APlayerController* PlayerController, bool bIsLeftHand)
{
    if (!PlayerController) return;

    if (HammerHitSound && GetOwner())
    {
        UGameplayStatics::PlaySoundAtLocation(this, HammerHitSound, GetOwner()->GetActorLocation());
    }

    EControllerHand Hand = bIsLeftHand ? EControllerHand::Left : EControllerHand::Right;

    if (HitHapticEffect)
    {
        // Use the assigned haptic effect asset (e.g., GrabHapticEffect)
        PlayerController->PlayHapticEffect(HitHapticEffect, Hand, 1.0f, false);
        // PlayHapticEffect handles its own duration, no need to track
    }
    else
    {
        // Direct haptic buzz via SetHapticsByValue (works with OpenXR / PICO controllers)
        PlayerController->SetHapticsByValue(HapticFrequency, HapticAmplitude, Hand);

        // Store state so Tick can auto-stop after HapticDuration
        StoredPC = PlayerController;
        StoredHand = Hand;
        bHapticActive = true;
        HapticTimer = 0.0f;
        SetComponentTickEnabled(true);
    }
}

void UHammerVRFeedbackComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

    if (!bHapticActive)
    {
        SetComponentTickEnabled(false);
        return;
    }

    HapticTimer += DeltaTime;

    if (HapticTimer >= HapticDuration)
    {
        // Stop the haptic buzz
        APlayerController* PC = StoredPC.Get();
        if (PC)
        {
            PC->SetHapticsByValue(0.0f, 0.0f, StoredHand);
        }

        bHapticActive = false;
        StoredPC = nullptr;
        SetComponentTickEnabled(false);
    }
}
