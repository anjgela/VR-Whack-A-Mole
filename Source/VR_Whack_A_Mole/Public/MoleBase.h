// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WhackTypes.h"
#include "Sound/SoundBase.h"
#include "MoleBase.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class USoundAttenuation;

UENUM(BlueprintType)
enum class EMolePhysicsState : uint8
{
	Hidden     UMETA(DisplayName = "Hidden"),
	PoppingUp  UMETA(DisplayName = "Popping Up"),
	Active     UMETA(DisplayName = "Active"),
	Stunned    UMETA(DisplayName = "Stunned / Hit Reaction"),
	Retracting UMETA(DisplayName = "Retracting")
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnMoleWhackedSignature, AMoleBase*, Mole, const FHitData&, HitData);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMoleStateChangedSignature, EMolePhysicsState, NewState);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMoleMissedSignature, AMoleBase*, Mole);

UCLASS()
class VR_WHACK_A_MOLE_API AMoleBase : public AActor, public IWhackableInterface
{
	GENERATED_BODY()

public:
	AMoleBase();

	virtual void Tick(float DeltaTime) override;

	/** Pops the mole up from its hidden rest offset; optionally overrides how long it stays exposed */
	UFUNCTION(BlueprintCallable, Category = "Mole Physics")
	void PopUp(float OverrideStayDuration = -1.0f);

	/** Smoothly retracts the mole back into its hole */
	UFUNCTION(BlueprintCallable, Category = "Mole Physics")
	void Retract();

	/** Immediately resets the mole to Hidden with Tick disabled (ideal for object pooling) */
	UFUNCTION(BlueprintCallable, Category = "Mole Physics")
	void ResetToHidden();

	UFUNCTION(BlueprintPure, Category = "Mole Physics")
	EMolePhysicsState GetMoleState() const { return CurrentState; }

	UFUNCTION(BlueprintPure, Category = "Mole Physics")
	bool IsAvailableToPopUp() const { return CurrentState == EMolePhysicsState::Hidden; }

	/** IWhackableInterface implementation called automatically by UHammerHitComponent */
	virtual void OnWhacked_Implementation(const FHitData& HitData) override;

	/** Blueprint hook for VFX/SFX and scoring */
	UFUNCTION(BlueprintImplementableEvent, Category = "Mole Physics")
	void BP_OnWhackedFeedback(const FHitData& HitData);

	UPROPERTY(BlueprintAssignable, Category = "Mole Physics")
	FOnMoleWhackedSignature OnMoleWhacked;

	UPROPERTY(BlueprintAssignable, Category = "Mole Physics")
	FOnMoleStateChangedSignature OnMoleStateChanged;

	/** Fired when the mole stays up for its full duration and retracts without being whacked */
	UPROPERTY(BlueprintAssignable, Category = "Mole Physics")
	FOnMoleMissedSignature OnMoleMissed;

	// --- Tunable Physics & Motion Parameters ---

	/**
	 * If true (recommended), place BP_Mole in the editor at its fully popped-up height;
	 * on BeginPlay it will automatically tuck down by PopUpHeight into the hole.
	 * If false, the editor placement is treated as the hidden position and PopUp rises +PopUpHeight above it.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole Physics|Tuning")
	bool bPlacedAtPoppedUpHeight = true;

	/** Hide MoleMesh completely while in the Hidden state so it never pokes through thin floors or holes */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole Physics|Tuning")
	bool bHideMeshWhenHidden = true;

	/** Vertical travel distance (cm) from hidden below hole to fully exposed */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole Physics|Tuning")
	float PopUpHeight = 28.0f;

	/** Time (seconds) to rise from hidden to full height */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole Physics|Tuning")
	float PopUpDuration = 0.22f;

	/** Default time (seconds) the mole stays exposed before retracting if not hit */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole Physics|Tuning")
	float DefaultStayDuration = 1.6f;

	/** Time (seconds) to retract back into the hole */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole Physics|Tuning")
	float RetractDuration = 0.25f;

	/** Duration (seconds) of the squash + knock-down reaction after being whacked */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole Physics|Tuning")
	float HitReactionDuration = 0.30f;

	/** Maximum vertical squash compression (0.4 = squashes to 60% height on a Critical hit) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole Physics|Tuning", meta = (ClampMin = "0.0", ClampMax = "0.8"))
	float MaxSquashAmount = 0.40f;

	/** Side-to-side idle wiggle amplitude (cm) while active above the hole */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole Physics|Tuning", meta = (ClampMin = "0.0"))
	float IdleWiggleAmplitude = 1.5f;

	/** Idle wiggle speed (oscillations per second) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole Physics|Tuning", meta = (ClampMin = "0.0"))
	float IdleWiggleSpeed = 3.0f;

	/** Subtle vertical breathing bob amplitude (cm) while active above the hole */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole Physics|Tuning", meta = (ClampMin = "0.0"))
	float IdleBobAmplitude = 1.0f;

	// --- Optional Coin Reward ---

	/** Optional Coin Blueprint actor (e.g. BP_Coin with CoinAnimationComponent) spawned when whacked */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole Physics|Rewards")
	TSubclassOf<AActor> CoinActorClass;

	/** World-space offset from MoleMesh where the reward coin spawns */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole Physics|Rewards")
	FVector CoinSpawnOffset = FVector(0.0f, 0.0f, 20.0f);

	// --- SFX ---

	/** Sound when mole pops up */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole SFX")
	TObjectPtr<USoundBase> PopUpSound = nullptr;

	/** Sound when mole gets whacked */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole SFX")
	TObjectPtr<USoundBase> WhackedSound = nullptr;

	/** Sound when mole retracts */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole SFX")
	TObjectPtr<USoundBase> RetractSound = nullptr;

	/** Optional spatial audio attenuation asset (e.g. MoleSoundAttenuation) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole SFX")
	TObjectPtr<USoundAttenuation> SoundAttenuation = nullptr;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> HoleAnchorRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USphereComponent> HitCollider;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> MoleMesh;

private:
	EMolePhysicsState CurrentState = EMolePhysicsState::Hidden;
	float StateElapsedTime = 0.0f;
	float ActiveStayDuration = 1.6f;

	FVector InitialRelativeMeshOffset = FVector::ZeroVector;
	FVector InitialRelativeColliderOffset = FVector::ZeroVector;
	FVector BaseMeshScale = FVector::OneVector;
	FVector CurrentExtraOffset = FVector::ZeroVector;
	FVector TransitionStartExtraOffset = FVector::ZeroVector;

	bool bHasCapturedInitialOffsets = false;
	float CurrentHeightAlpha = 0.0f;
	float ReactionStartHeightAlpha = 0.0f;
	float RetractStartHeightAlpha = 1.0f;
	float LastHitStrength = 0.0f;

	void EnsureInitialOffsetsCaptured();
	void SetState(EMolePhysicsState NewState);
	void ApplyHeightAndSquash(float HeightAlpha, float SquashAlpha, const FVector& ExtraOffset = FVector::ZeroVector);
	void PlayMoleSound(USoundBase* Sound) const;
};
