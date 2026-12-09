// HammerVRFeedbackComponent.h
// Provides VR controller haptic feedback and impact sound when the hammer hits a mole.
// Attach this to the Hammer Blueprint actor (BP_Hammer) and bind HammerHit::OnHammerHit -> PlayHitFeedbackAuto.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "InputCoreTypes.h"
#include "Sound/SoundBase.h"
#include "HammerVRFeedbackComponent.generated.h"

class APlayerController;
class UHapticFeedbackEffect_Base;
class USoundAttenuation;

UCLASS(ClassGroup=(WhackAMole), meta=(BlueprintSpawnableComponent))
class WHACKAMOLEANIM_API UHammerVRFeedbackComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UHammerVRFeedbackComponent();

	// Optional: assign a haptic effect asset (e.g., GrabHapticEffect from XRFramework/Haptics).
	// If left empty, a direct buzz using Frequency/Amplitude/Duration below is used instead.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hammer Feedback")
	TObjectPtr<UHapticFeedbackEffect_Base> HitHapticEffect = nullptr;

	// Haptic amplitude (0.0 to 1.0) — how strong the buzz feels
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hammer Feedback", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float HapticAmplitude = 0.7f;

	// Haptic frequency (0.0 to 1.0) — how fast the buzz vibrates
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hammer Feedback", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float HapticFrequency = 0.5f;

	// Haptic duration (seconds)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hammer Feedback", meta = (ClampMin = "0.01"))
	float HapticDuration = 0.15f;

	// --- Sound Effect ---

	// Sound when hammer hits a mole (e.g., HammerBonkSound or HammerSoundSource)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hammer SFX")
	TObjectPtr<USoundBase> HammerHitSound = nullptr;

	// Optional spatial audio attenuation asset
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hammer SFX")
	TObjectPtr<USoundAttenuation> HitSoundAttenuation = nullptr;

	// Play hit SFX + haptics with explicit PlayerController and hand
	UFUNCTION(BlueprintCallable, Category = "Hammer Feedback")
	void PlayHitFeedback(APlayerController* PlayerController, bool bIsLeftHand);

	// Convenience helper: automatically finds PlayerController 0 and detects Left/Right hand from MotionController attach parent.
	// StrengthScale (e.g., HitData.HitStrength) scales haptic intensity cleanly.
	UFUNCTION(BlueprintCallable, Category = "Hammer Feedback")
	void PlayHitFeedbackAuto(float StrengthScale = 1.0f);

	// Detects whether the owning hammer is currently attached to the Left motion controller
	UFUNCTION(BlueprintPure, Category = "Hammer Feedback")
	bool DetectIsLeftHand() const;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	void TriggerFeedbackInternal(APlayerController* PlayerController, bool bIsLeftHand, float StrengthScale);

	// Haptic state tracking (to auto-stop after duration)
	bool bHapticActive = false;
	float HapticTimer = 0.0f;
	TWeakObjectPtr<APlayerController> StoredPC;
	EControllerHand StoredHand = EControllerHand::Right;
};
