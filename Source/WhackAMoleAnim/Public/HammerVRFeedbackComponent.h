// HammerVRFeedbackComponent.h
// Provides VR controller haptic feedback when the hammer hits a mole.
// Attach this to the Hammer Blueprint actor.
//
// NOTE: This component does NOT move the hammer actor, because in VR the
// hammer is attached to the motion controller (via grab). Moving the actor
// would fight hand tracking and break immersion. Haptic buzz on the
// controller IS the hit feedback.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "InputCoreTypes.h"
#include "Sound/SoundBase.h"
#include "HammerVRFeedbackComponent.generated.h"

class UHapticFeedbackEffect_Base;

UCLASS(ClassGroup=(WhackAMole), meta=(BlueprintSpawnableComponent))
class WHACKAMOLEANIM_API UHammerVRFeedbackComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UHammerVRFeedbackComponent();

    // Optional: assign a haptic effect asset (e.g., the existing GrabHapticEffect from XRFramework/Haptics)
    // If left empty, a simple buzz using Frequency/Amplitude below is used instead
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hammer Feedback")
    UHapticFeedbackEffect_Base* HitHapticEffect = nullptr;

    // Haptic amplitude (0.0 to 1.0) — how strong the buzz feels
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hammer Feedback", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float HapticAmplitude = 0.7f;

    // Haptic frequency (0.0 to 1.0) — how fast the buzz vibrates
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hammer Feedback", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float HapticFrequency = 0.5f;

    // Haptic duration (seconds)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hammer Feedback")
    float HapticDuration = 0.15f;

    // --- Sound Effect ---

    // Sound when hammer hits a mole
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hammer SFX")
    USoundBase* HammerHitSound = nullptr;

    // Call this when the hammer collides with a mole
    UFUNCTION(BlueprintCallable, Category = "Hammer Feedback")
    void PlayHitFeedback(APlayerController* PlayerController, bool bIsLeftHand);

protected:
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
    // Haptic state tracking (to auto-stop after duration)
    bool bHapticActive = false;
    float HapticTimer = 0.0f;
    TWeakObjectPtr<APlayerController> StoredPC;
    EControllerHand StoredHand;
};
