// MoleAnimationComponent.h
// Handles mole pop-up, pop-down, idle wiggle, and hit reaction animations for standalone actors.
// NOTE: For gameplay moles using HammerHitComponent, inherit BP_Mole from AMoleBase (which has built-in animation + IWhackableInterface)
// instead of attaching this component on top of AMoleBase.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Sound/SoundBase.h"
#include "MoleAnimationComponent.generated.h"

class USoundAttenuation;

UENUM(BlueprintType)
enum class EMoleState : uint8
{
	Hidden     UMETA(DisplayName = "Hidden"),
	Rising     UMETA(DisplayName = "Rising"),
	Idle       UMETA(DisplayName = "Idle"),
	Hit        UMETA(DisplayName = "Hit"),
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

	// If true, editor placement is treated as the popped-up position and HiddenLocation is shifted down by PopUpHeight
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole Animation")
	bool bPlacedAtUpPosition = false;

	// If true, hides the actor while in the Hidden state
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole Animation")
	bool bHideActorWhenHidden = false;

	// How far the mole rises above its hidden position (in cm)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole Animation")
	float PopUpHeight = 50.0f;

	// Duration of the pop-up rise (seconds)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole Animation", meta = (ClampMin = "0.01"))
	float PopUpDuration = 0.45f;

	// Duration the mole stays up before retreating (seconds)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole Animation", meta = (ClampMin = "0.05"))
	float IdleDuration = 2.5f;

	// Duration of the retreat back into the hole (seconds)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole Animation", meta = (ClampMin = "0.01"))
	float RetreatDuration = 0.45f;

	// Duration of the hit squash + sink animation (seconds)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole Animation", meta = (ClampMin = "0.01"))
	float HitAnimDuration = 0.4f;

	// Idle wiggle amplitude (cm, side-to-side)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole Animation")
	float IdleWiggleAmplitude = 2.0f;

	// Idle wiggle speed (oscillations per second)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole Animation")
	float IdleWiggleSpeed = 3.0f;

	// Squash scale on hit (X and Y widen, Z flattens)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole Animation")
	FVector HitSquashScale = FVector(1.3f, 1.3f, 0.4f);

	// --- Sound Effects (assign in Details panel) ---

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole SFX")
	TObjectPtr<USoundBase> PopUpSound = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole SFX")
	TObjectPtr<USoundBase> HitSound = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole SFX")
	TObjectPtr<USoundBase> RetreatSound = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole SFX")
	TObjectPtr<USoundAttenuation> SoundAttenuation = nullptr;

	// --- Events (bind in Blueprint) ---

	UPROPERTY(BlueprintAssignable, Category = "Mole Animation")
	FOnMoleFullyUp OnMoleFullyUp;

	UPROPERTY(BlueprintAssignable, Category = "Mole Animation")
	FOnMoleHidden OnMoleHidden;

	UPROPERTY(BlueprintAssignable, Category = "Mole Animation")
	FOnMoleHit OnMoleHit;

	// --- Blueprint-callable functions ---

	UFUNCTION(BlueprintCallable, Category = "Mole Animation")
	void PopUp();

	UFUNCTION(BlueprintCallable, Category = "Mole Animation")
	void Retreat();

	UFUNCTION(BlueprintCallable, Category = "Mole Animation")
	void OnHammerHit();

	UFUNCTION(BlueprintCallable, Category = "Mole Animation")
	void ResetToHidden();

	UFUNCTION(BlueprintPure, Category = "Mole Animation")
	EMoleState GetMoleState() const { return CurrentState; }

protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	EMoleState CurrentState = EMoleState::Hidden;
	bool bHasCapturedInitialTransform = false;

	FVector HiddenLocation = FVector::ZeroVector;
	FVector UpLocation = FVector::ZeroVector;
	FVector OriginalScale = FVector::OneVector;

	float AnimTimer = 0.0f;
	float IdleTimer = 0.0f;
	float IdleWiggleTime = 0.0f;

	FVector HitStartLocation = FVector::ZeroVector;
	FVector RetreatStartLocation = FVector::ZeroVector;

	float EaseOutBack(float T) const;
	float EaseInQuad(float T) const;

	void EnsureInitialTransformCaptured();
	void UpdateRising(float DeltaTime);
	void UpdateIdle(float DeltaTime);
	void UpdateHit(float DeltaTime);
	void UpdateRetreating(float DeltaTime);
};
