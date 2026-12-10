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
class UStaticMesh;
class UMaterialInterface;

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

	/** Pops the mole up from its hidden rest offset; optionally overrides how long it stays exposed and whether it spawns as a decoy */
	UFUNCTION(BlueprintCallable, Category = "Mole Physics")
	void PopUp(float OverrideStayDuration = -1.0f, bool bAsDecoy = false);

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

	/** True while the mole is popping up or active above the hole (i.e. whackable) */
	UFUNCTION(BlueprintPure, Category = "Mole Physics")
	bool IsUp() const { return CurrentState == EMolePhysicsState::PoppingUp || CurrentState == EMolePhysicsState::Active; }

	/** True while this mole is showing as a decoy (hitting it costs points) */
	UFUNCTION(BlueprintPure, Category = "Mole Physics|Decoy")
	bool IsDecoy() const { return bIsDecoyActive; }

	/** Simulates a solid hammer strike on this mole (handy for testing without a VR headset) */
	UFUNCTION(BlueprintCallable, Category = "Mole Physics|Debug")
	void DebugWhack(bool bForceCritical = false);

	/** IWhackableInterface implementation called automatically by UHammerHitComponent */
	virtual void OnWhacked_Implementation(const FHitData& HitData) override;

	/** Blueprint hook for extra VFX/SFX and custom events */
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
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole Physics|Tuning")
	bool bPlacedAtPoppedUpHeight = true;

	/** Hide MoleMesh completely while in the Hidden state so it never pokes through thin floors or holes */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole Physics|Tuning")
	bool bHideMeshWhenHidden = true;

	/** Vertical travel distance (cm) from hidden below hole to fully exposed */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole Physics|Tuning")
	float PopUpHeight = 28.0f;

	/** Time (seconds) to rise smoothly from hidden to full height */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole Physics|Tuning")
	float PopUpDuration = 0.45f;

	/** Default time (seconds) the mole stays exposed before retracting if not hit */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole Physics|Tuning")
	float DefaultStayDuration = 1.6f;

	/** Time (seconds) to retract smoothly back into the hole */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole Physics|Tuning")
	float RetractDuration = 0.45f;

	/** Duration (seconds) of the squash + knock-down reaction after being whacked */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole Physics|Tuning")
	float HitReactionDuration = 0.35f;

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

	/** Subtle left/right curious head-peek yaw angle (degrees) while active above the hole */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole Physics|Tuning", meta = (ClampMin = "0.0", ClampMax = "45.0"))
	float IdleLookYawAmplitude = 10.0f;

	/** Maximum dazed knockback tilt/wobble angle (degrees) when whacked by the hammer */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole Physics|Tuning", meta = (ClampMin = "0.0", ClampMax = "45.0"))
	float MaxDazedTiltDegrees = 16.0f;

	// --- Coin & Score Rewards ---

	/** Coin actor spawned when whacked (defaults automatically to ACoinActor; set to None to disable) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole Physics|Rewards")
	TSubclassOf<AActor> CoinActorClass;

	/** Base coins/points awarded to the wrist scoreboard when whacked */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole Physics|Rewards", meta = (ClampMin = "0"))
	int32 CoinValue = 1;

	/** Extra bonus coins/points awarded for a Critical strike */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole Physics|Rewards", meta = (ClampMin = "0"))
	int32 CriticalHitBonus = 1;

	/** Extra world-space offset above HitCollider where the reward coin spawns */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole Physics|Rewards")
	FVector CoinSpawnOffset = FVector(0.0f, 0.0f, 15.0f);

	// --- SFX (auto-populated with MoleSound & HammerBonkSound by default) ---

	/** Sound when mole pops up */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole SFX")
	TObjectPtr<USoundBase> PopUpSound = nullptr;

	/** Sound when mole gets whacked */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole SFX")
	TObjectPtr<USoundBase> WhackedSound = nullptr;

	/** Sound when mole retracts */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole SFX")
	TObjectPtr<USoundBase> RetractSound = nullptr;

	/** Plays a soft downward-pitched PopUpSound cue when a missed mole slips back underground (if RetractSound is empty) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole SFX")
	bool bPlaySoftEscapeCue = true;

	/** Spatial audio attenuation asset (defaults to MoleSoundAttenuation) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole SFX")
	TObjectPtr<USoundAttenuation> SoundAttenuation = nullptr;

	// --- Decoy ---

	/** Mesh shown while this mole is a decoy (defaults automatically to Mole_20) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole Physics|Decoy")
	TObjectPtr<UStaticMesh> DecoyMesh = nullptr;

	/** Optional material for slot 0 while a decoy (falls back automatically to moleAtlas_Mat so decoys render in full color) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole Physics|Decoy")
	TObjectPtr<UMaterialInterface> DecoyMaterial = nullptr;

	/** Points removed from the wrist scoreboard when a decoy is whacked (coin scale) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole Physics|Decoy", meta = (ClampMin = "0"))
	int32 DecoyScorePenalty = 2;

	/** Optional different sound when a decoy is whacked (falls back to low-pitched penalty thud) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole Physics|Decoy")
	TObjectPtr<USoundBase> DecoyWhackedSound = nullptr;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> HoleAnchorRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USphereComponent> HitCollider;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> MoleMesh;

	/** Runtime copy of SoundAttenuation forced to stereo Panning so VR virtual audio devices never mute Binaural HRTF */
	UPROPERTY(Transient)
	TObjectPtr<USoundAttenuation> RuntimeSoundAttenuation = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> DefaultMoleStaticMesh = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> DefaultMoleMaterial = nullptr;

private:
	EMolePhysicsState CurrentState = EMolePhysicsState::Hidden;
	bool bIsDecoyActive = false;
	float StateElapsedTime = 0.0f;
	float ActiveStayDuration = 1.6f;

	FVector InitialRelativeMeshOffset = FVector::ZeroVector;
	FRotator InitialRelativeMeshRotation = FRotator::ZeroRotator;
	FVector InitialRelativeColliderOffset = FVector::ZeroVector;
	FVector BaseMeshScale = FVector::OneVector;
	FVector CurrentExtraOffset = FVector::ZeroVector;
	FVector TransitionStartExtraOffset = FVector::ZeroVector;
	FRotator CurrentExtraRotation = FRotator::ZeroRotator;
	FRotator TransitionStartExtraRotation = FRotator::ZeroRotator;

	bool bHasCapturedInitialOffsets = false;
	float CurrentHeightAlpha = 0.0f;
	float ReactionStartHeightAlpha = 0.0f;
	float RetractStartHeightAlpha = 1.0f;
	float LastHitStrength = 0.0f;
	float HitWobbleSign = 1.0f;

	void EnsureInitialOffsetsCaptured();
	void SpawnRewardCoin(const FHitData& HitData);
	void SetState(EMolePhysicsState NewState);
	void ApplyHeightAndSquash(
		float HeightAlpha,
		float SquashAlpha,
		const FVector& ExtraOffset = FVector::ZeroVector,
		const FRotator& ExtraRotation = FRotator::ZeroRotator
	);
	void PlayMoleSound(USoundBase* Sound, float VolumeMultiplier = 1.0f, float PitchMultiplier = 1.0f) const;
	void ApplyTargetType(bool bDecoy);
	void ApplyDecoyPenalty();
};
