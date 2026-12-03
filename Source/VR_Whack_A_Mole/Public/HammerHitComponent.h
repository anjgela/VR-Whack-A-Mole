// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "InputCoreTypes.h"
#include "WhackTypes.h"
#include "HammerHitComponent.generated.h"

class APlayerController;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnHammerHitSignature, const FHitData&, HitData);

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class VR_WHACK_A_MOLE_API UHammerHitComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UHammerHitComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Assign the SceneComponent/Mesh representing the striking face of the hammer head */
	UFUNCTION(BlueprintCallable, Category = "Whack Physics")
	void SetHammerHeadComponent(USceneComponent* InHammerHead);

	/** Reset tracking history (call when the hammer is grabbed, teleported, or respawned) */
	UFUNCTION(BlueprintCallable, Category = "Whack Physics")
	void ResetTracking();

	UFUNCTION(BlueprintPure, Category = "Whack Physics")
	FVector GetSmoothedVelocity() const { return SmoothedVelocity; }

	UFUNCTION(BlueprintPure, Category = "Whack Physics")
	float GetSmoothedSpeed() const { return SmoothedVelocity.Size(); }

	/** Returns true when the owning hammer is currently attached to a VR motion controller */
	UFUNCTION(BlueprintPure, Category = "Whack Physics")
	bool IsCurrentlyHeld() const;

	/** Returns true if the owning hammer is currently attached to the Left VR motion controller */
	UFUNCTION(BlueprintPure, Category = "Whack Physics")
	bool IsHeldByLeftHand() const;

	/** Fired whenever a valid strike exceeds MinHitSpeed and passes cooldown/anti-cheese checks */
	UPROPERTY(BlueprintAssignable, Category = "Whack Physics")
	FOnHammerHitSignature OnHammerHit;

	// --- Setup & Tunable Parameters ---

	/** Component name auto-detected on BeginPlay if SetHammerHeadComponent has not been called yet */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Whack Physics")
	FName HammerHeadComponentName = FName(TEXT("HammerHeadPoint"));

	/** If true, hits only register while the hammer is attached to a VR hand/motion controller */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Whack Physics|Tuning")
	bool bRequireHeldToHit = false;

	/** Minimum hammer head speed (cm/s) required to register a hit instead of a gentle touch */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Whack Physics|Tuning")
	float MinHitSpeed = 120.0f;

	/** Speed (cm/s) at which HitStrength reaches 1.0 (Critical threshold) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Whack Physics|Tuning")
	float MaxReferenceSpeed = 450.0f;

	/** Radius (cm) of the swept sphere used from PrevHeadPos to CurrentHeadPos to prevent tunneling */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Whack Physics|Tuning")
	float SweepRadius = 7.5f;

	/** Number of frames averaged to smooth out VR controller tracking jitter (3-5 recommended) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Whack Physics|Tuning", meta = (ClampMin = "1", ClampMax = "10"))
	int32 VelocitySmoothingFrames = 4;

	/** Minimum time (seconds) before the same actor can be hit again (anti-cheese) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Whack Physics|Tuning")
	float PerActorHitCooldown = 0.25f;

	/** Single-frame jump distance (cm) treated as a grab-snap/teleport so tracking resets instead of firing a fake hit */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Whack Physics|Tuning")
	float TeleportResetDistance = 150.0f;

	// --- Automatic VR Controller Haptic Feedback ---

	/** Automatically buzzes the holding VR controller on valid strikes (skipped if UHammerVRFeedbackComponent is also attached) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Whack Physics|Haptics")
	bool bEnableBuiltInHaptics = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Whack Physics|Haptics", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float HapticAmplitude = 0.75f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Whack Physics|Haptics", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float HapticFrequency = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Whack Physics|Haptics", meta = (ClampMin = "0.01"))
	float HapticDuration = 0.15f;

	/** Draws the sweep capsule, velocity vector, and hit normals in-world for debugging & report captures */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Whack Physics|Debug")
	bool bDrawDebugSweep = false;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UPROPERTY()
	TObjectPtr<USceneComponent> HammerHeadComponent = nullptr;

	bool bHasPreviousPosition = false;
	bool bWasHeldLastFrame = false;
	FVector PreviousHeadLocation = FVector::ZeroVector;
	FVector SmoothedVelocity = FVector::ZeroVector;

	TArray<FVector> VelocityHistory;
	int32 HistoryWriteIndex = 0;

	/** Tracks last hit timestamp per target actor to prevent multi-frame double hits */
	TMap<TWeakObjectPtr<AActor>, double> RecentHitTimestamps;

	// Built-in haptic timer state
	bool bBuiltInHapticActive = false;
	float BuiltInHapticTimer = 0.0f;
	TWeakObjectPtr<APlayerController> StoredHapticPC;
	EControllerHand StoredHapticHand = EControllerHand::Right;

	void TriggerBuiltInHaptics(float HitStrength);
	void UpdateBuiltInHaptics(float DeltaTime);
	void StopBuiltInHaptics();

	void UpdateVelocity(const FVector& CurrentLocation, float DeltaTime);
	void PerformHitSweep(const FVector& StartLocation, const FVector& EndLocation);
	EHitQuality ClassifyHit(float HitStrength, float AngleAlignment) const;
	void PruneExpiredCooldowns(double CurrentTime);
};
