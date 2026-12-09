// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WhackTypes.h"
#include "MoleSpawner.generated.h"

class AMoleBase;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnWhackRoundStartedSignature);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(FOnWhackRoundEndedSignature, int32, FinalScore, int32, TotalHits, int32, TotalMisses, int32, BestCombo);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnWhackScoreUpdatedSignature, int32, NewScore, int32, CurrentCombo, int32, PointsDelta);

/**
 * Drives the Whack-A-Mole gameplay loop.
 * Drop one AMoleSpawner into the level: it auto-discovers all AMoleBase actors,
 * auto-attaches a 3D VR wrist scoreboard onto the player's left controller,
 * pops moles up on a progressive difficulty schedule, and tracks score/combo/misses.
 */
UCLASS()
class VR_WHACK_A_MOLE_API AMoleSpawner : public AActor
{
	GENERATED_BODY()

public:
	AMoleSpawner();

	virtual void Tick(float DeltaTime) override;

	/** Starts a fresh round, resetting score/stats and beginning mole pop-ups */
	UFUNCTION(BlueprintCallable, Category = "Whack Game")
	void StartRound();

	/** Stops the active round and retracts all active moles */
	UFUNCTION(BlueprintCallable, Category = "Whack Game")
	void StopRound();

	/** Immediately pops up one random hidden mole (returns true if a mole was available) */
	UFUNCTION(BlueprintCallable, Category = "Whack Game")
	bool PopRandomMole();

	/** Refreshes the list of managed moles from the world and binds their hit/miss events */
	UFUNCTION(BlueprintCallable, Category = "Whack Game")
	void RefreshManagedMoles();

	// --- Blueprint Events (for HUD / Audio / Menu widgets) ---

	UPROPERTY(BlueprintAssignable, Category = "Whack Game|Events")
	FOnWhackRoundStartedSignature OnRoundStarted;

	UPROPERTY(BlueprintAssignable, Category = "Whack Game|Events")
	FOnWhackRoundEndedSignature OnRoundEnded;

	UPROPERTY(BlueprintAssignable, Category = "Whack Game|Events")
	FOnWhackScoreUpdatedSignature OnScoreUpdated;

	// --- Level & Round Configuration ---

	/** Optional explicit list of moles. Leave empty to automatically find every AMoleBase in the level. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Whack Game|Setup")
	TArray<TObjectPtr<AMoleBase>> ManagedMoles;

	/** Automatically begin a round on BeginPlay (great for testing and arcade flow) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Whack Game|Setup")
	bool bAutoStartOnBeginPlay = true;

	/** Delay (seconds) after BeginPlay before the first mole pops up when auto-starting */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Whack Game|Setup", meta = (ClampMin = "0.0"))
	float InitialStartDelay = 1.5f;

	/** Automatically attaches a 3D VR Wrist Scoreboard to BP_XRPawn's MotionControllerLeftGrip if not already added */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Whack Game|Setup")
	bool bAutoAttachWristScoreboard = true;

	/** Enables desktop keyboard shortcuts during Play (P = pop mole, H = whack active moles) for testing without a VR headset */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Whack Game|Debug")
	bool bEnableDesktopTestKeys = true;

	/** Round length in seconds. Set to 0 or negative for endless mode. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Whack Game|Difficulty")
	float RoundDuration = 60.0f;

	/** Time (seconds) between mole spawns at the start of a round */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Whack Game|Difficulty", meta = (ClampMin = "0.1"))
	float InitialSpawnInterval = 1.4f;

	/** Fastest time (seconds) between mole spawns near the end of a round */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Whack Game|Difficulty", meta = (ClampMin = "0.1"))
	float MinSpawnInterval = 0.55f;

	/** How long a mole stays up at the start of a round (seconds) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Whack Game|Difficulty", meta = (ClampMin = "0.2"))
	float InitialStayDuration = 2.0f;

	/** Shortest time a mole stays up near the end of a round (seconds) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Whack Game|Difficulty", meta = (ClampMin = "0.2"))
	float MinStayDuration = 0.9f;

	/** Maximum number of moles allowed to be out of their holes at the same time */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Whack Game|Difficulty", meta = (ClampMin = "1"))
	int32 MaxSimultaneousMoles = 2;

	// --- Decoys ---
/** Chance (0..1) that a popping mole is a decoy. 0 disables decoys. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Whack Game|Decoys", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float DecoyChance = 0.2f;

	/** Round progress (0..1) before decoys can appear, so the first seconds are easy */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Whack Game|Decoys", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float DecoyStartProgress = 0.15f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Whack Game|Decoys", meta = (ClampMin = "0"))
	int32 MaxSimultaneousDecoys = 1;

	/** Points removed from the spawner's own score (and combo reset) when a decoy is whacked */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Whack Game|Decoys", meta = (ClampMin = "0"))
	int32 DecoyPenaltyPoints = 25;

	// --- Scoring Parameters ---

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Whack Game|Scoring", meta = (ClampMin = "1"))
	int32 GlancingPoints = 10;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Whack Game|Scoring", meta = (ClampMin = "1"))
	int32 SolidPoints = 25;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Whack Game|Scoring", meta = (ClampMin = "1"))
	int32 CriticalPoints = 50;

	// --- Live Read-Only Game State ---

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Whack Game|State")
	bool bIsRoundActive = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Whack Game|State")
	int32 Score = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Whack Game|State")
	int32 CurrentCombo = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Whack Game|State")
	int32 BestCombo = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Whack Game|State")
	int32 TotalHits = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Whack Game|State")
	int32 TotalMisses = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Whack Game|State")
	int32 TotalDecoyHits = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Whack Game|State")
	float TimeRemaining = 0.0f;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	FTimerHandle StartDelayTimerHandle;
	FTimerHandle SpawnTimerHandle;

	TWeakObjectPtr<AMoleBase> LastPoppedMole;

	void EnsureWristScoreboardAttached();
	void PollDesktopTestKeys();
	void BindMoleEvents();
	void ScheduleNextSpawn();
	void OnSpawnTimerElapsed();
	float GetRoundProgress() const;

	UFUNCTION()
	void HandleMoleWhacked(AMoleBase* Mole, const FHitData& HitData);

	UFUNCTION()
	void HandleMoleMissed(AMoleBase* Mole);
};
