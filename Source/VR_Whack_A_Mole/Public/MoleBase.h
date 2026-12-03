// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WhackTypes.h"
#include "Sound/SoundBase.h"
#include "MoleBase.generated.h"

class USphereComponent;
class UStaticMeshComponent;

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

	/** IWhackableInterface implementation called automatically by UHammerHitComponent */
	virtual void OnWhacked_Implementation(const FHitData& HitData) override;

	/** Blueprint hook for Sagar (VFX/SFX) and Faith (scoring) */
	UFUNCTION(BlueprintImplementableEvent, Category = "Mole Physics")
	void BP_OnWhackedFeedback(const FHitData& HitData);

	UPROPERTY(BlueprintAssignable, Category = "Mole Physics")
	FOnMoleWhackedSignature OnMoleWhacked;

	UPROPERTY(BlueprintAssignable, Category = "Mole Physics")
	FOnMoleStateChangedSignature OnMoleStateChanged;

	// --- Tunable Physics & Motion Parameters ---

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

	// --- SFX (Sagar) ---

	/** Sound when mole pops up */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole SFX")
	USoundBase* PopUpSound = nullptr;

	/** Sound when mole gets whacked */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole SFX")
	USoundBase* WhackedSound = nullptr;

	/** Sound when mole retracts */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole SFX")
	USoundBase* RetractSound = nullptr;

	// --- Coins (Faith) ---

	/** Actor spawned when this mole is whacked (defaults to CoinActor). Set to None to drop nothing. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole|Coins")
	TSubclassOf<AActor> CoinClass;

	/** Points the dropped coin is worth */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole|Coins", meta = (ClampMin = "0"))
	int32 CoinValue = 1;

	/** Extra points for a Critical hit */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole|Coins", meta = (ClampMin = "0"))
	int32 CriticalHitBonus = 1;

	/** At BeginPlay, hide the mesh just below the hole, set PopUpHeight from the mesh's height and
	 *  move/size the hit sphere onto the mole's head. Turn off to position things by hand. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole Physics|Tuning")
	bool bAutoFitToMesh = true;

	/** True while the mole is popping up or fully up (i.e. can be hit) */
	UFUNCTION(BlueprintPure, Category = "Mole Physics")
	bool IsUp() const { return CurrentState == EMolePhysicsState::PoppingUp || CurrentState == EMolePhysicsState::Active; }

	/** Simulates a solid hammer hit, for testing without a headset. Only works while the mole is up. */
	UFUNCTION(BlueprintCallable, Category = "Mole Physics|Debug")
	void DebugWhack();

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

	FVector InitialRelativeMeshOffset = FVector(0.0f,0.0f,-300.0f);
	FVector InitialRelativeColliderOffset = FVector::ZeroVector;
	FVector BaseMeshScale = FVector::OneVector;

	float CurrentHeightAlpha = 0.0f;
	float ReactionStartHeightAlpha = 0.0f;
	float LastHitStrength = 0.0f;

	void AutoFitToMesh();
	void SpawnCoin(const FHitData& HitData);
	void SetState(EMolePhysicsState NewState);
	void ApplyHeightAndSquash(float HeightAlpha, float SquashAlpha);
};