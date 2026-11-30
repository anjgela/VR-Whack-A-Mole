// MoleAnimationComponent.h
// Handles mole pop-up, pop-down, idle wiggle, and hit reaction animations.
// Attach this component to any Mole Blueprint actor in the level.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Sound/SoundBase.h"
#include "MoleAnimationComponent.generated.h"

UENUM(BlueprintType)
enum class EMoleState : uint8
{
    Hidden    UMETA(DisplayName = "Hidden"),
    Rising    UMETA(DisplayName = "Rising"),
    Idle      UMETA(DisplayName = "Idle"),
    Hit       UMETA(DisplayName = "Hit"),
    Retreating UMETA(DisplayName = "Retreating")
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnMoleFullyUp);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnMoleHidden);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnMoleHit);

UCLASS(ClassGroup=(WhackAMole), meta=(BlueprintSpawnableComponent))
class WHACKAMOLEANIM_API UMoleAnimationComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UMoleAnimationComponent();

    // --- Configuration (set in Blueprint details panel) ---

    // How far the mole rises above its starting position (in cm)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole Animation")
    float PopUpHeight = 50.0f;

    // Duration of the pop-up rise (seconds)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole Animation")
    float PopUpDuration = 0.35f;

    // Duration the mole stays up before retreating (seconds)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole Animation")
    float IdleDuration = 2.5f;

    // Duration of the retreat back into the hole (seconds)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole Animation")
    float RetreatDuration = 0.5f;

    // Duration of the hit squash + sink animation (seconds)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole Animation")
    float HitAnimDuration = 0.4f;

    // Idle wiggle amplitude (cm, side-to-side)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole Animation")
    float IdleWiggleAmplitude = 2.0f;

    // Idle wiggle speed (oscillations per second)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole Animation")
    float IdleWiggleSpeed = 3.0f;

    // Squash scale on hit (Y and X scale down, Z stays)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole Animation")
    FVector HitSquashScale = FVector(1.3f, 1.3f, 0.4f);

    // --- Sound Effects (assign in Details panel) ---

    // Sound when mole pops up
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole SFX")
    USoundBase* PopUpSound = nullptr;

    // Sound when mole gets hit by hammer
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole SFX")
    USoundBase* HitSound = nullptr;

    // Sound when mole retreats back into hole
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole SFX")
    USoundBase* RetreatSound = nullptr;

    // --- Events (bind in Blueprint) ---

    UPROPERTY(BlueprintAssignable, Category = "Mole Animation")
    FOnMoleFullyUp OnMoleFullyUp;

    UPROPERTY(BlueprintAssignable, Category = "Mole Animation")
    FOnMoleHidden OnMoleHidden;

    UPROPERTY(BlueprintAssignable, Category = "Mole Animation")
    FOnMoleHit OnMoleHit;

    // --- Blueprint-callable functions ---

    // Trigger the mole to pop up from its hole
    UFUNCTION(BlueprintCallable, Category = "Mole Animation")
    void PopUp();

    // Trigger the mole to retreat back into the hole
    UFUNCTION(BlueprintCallable, Category = "Mole Animation")
    void Retreat();

    // Call this when the hammer hits the mole (e.g., from overlap/hit event)
    UFUNCTION(BlueprintCallable, Category = "Mole Animation")
    void OnHammerHit();

    // Reset the mole to hidden state instantly (for round resets)
    UFUNCTION(BlueprintCallable, Category = "Mole Animation")
    void ResetToHidden();

    // Get the current mole state
    UFUNCTION(BlueprintPure, Category = "Mole Animation")
    EMoleState GetMoleState() const { return CurrentState; }

protected:
    virtual void BeginPlay() override;
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
    EMoleState CurrentState = EMoleState::Hidden;

    // Stored positions
    FVector HiddenLocation;
    FVector UpLocation;
    FVector OriginalScale;

    // Animation progress
    float AnimTimer = 0.0f;
    float IdleTimer = 0.0f;
    float IdleWiggleTime = 0.0f;

    // Stored position when hit starts (for smooth sinking)
    FVector HitStartLocation;

    // Smooth ease-out curve (feels snappy and natural for VR)
    float EaseOutBack(float T) const;
    // Smooth ease-in curve
    float EaseInQuad(float T) const;

    void UpdateRising(float DeltaTime);
    void UpdateIdle(float DeltaTime);
    void UpdateHit(float DeltaTime);
    void UpdateRetreating(float DeltaTime);
};
