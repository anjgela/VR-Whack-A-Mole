// MoleSpawner.h
// Drop ONE of these into the level and it runs the moles:
//  - creates a MoleBase in every "Hole" mesh in the level (and also uses any MoleBase already placed)
//  - pops random moles up, getting faster over RampDuration seconds
//
// Debug console commands (PIE, press ` ):
//   Whack.PopAll    - pops every hidden mole up for 5 seconds
//   Whack.WhackAll  - "hits" every mole that's up (drops coins, adds score) - no headset needed

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MoleSpawner.generated.h"

class AMoleBase;
class UUserWidget;

UCLASS()
class VR_WHACK_A_MOLE_API AMoleSpawner : public AActor
{
	GENERATED_BODY()

public:
	AMoleSpawner();

	UFUNCTION(BlueprintCallable, Category = "Mole Spawner")
	void StartSpawning();

	UFUNCTION(BlueprintCallable, Category = "Mole Spawner")
	void StopSpawning();

	UFUNCTION(BlueprintPure, Category = "Mole Spawner")
	TArray<AMoleBase*> GetMoles() const;

	/** Shows the end-of-round panel in front of the player. Called automatically by StopSpawning
	 *  when bShowResultsWhenStopped is on (the round manager's EndRound calls StopSpawning). */
	UFUNCTION(BlueprintCallable, Category = "Mole Spawner|Results")
	void ShowResultsPanel(bool bWon);

	// --- End-of-round results panel ---

	/** Show the results panel when StopSpawning is called. "Won" = score reached WinScore. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole Spawner|Results")
	bool bShowResultsWhenStopped = true;

	/** Score that counts as a win (keep in sync with GoalCoins in BP_RoundManager) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole Spawner|Results", meta = (ClampMin = "1"))
	int32 WinScore = 10;

	/** Menu actor to spawn (BP_MainMenu: it has the VR trigger-click logic). Its widget is swapped for ResultsWidgetClass. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole Spawner|Results")
	TSubclassOf<AActor> ResultsMenuClass;

	/** Widget shown on the panel. Needs TextBlocks named TitleText and CoinsText. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole Spawner|Results")
	TSubclassOf<UUserWidget> ResultsWidgetClass;

	/** How far in front of the player's head the panel appears (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole Spawner|Results", meta = (ClampMin = "30.0"))
	float ResultsDistance = 200.0f;

	/** Tick if the panel shows up facing away from the player */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole Spawner|Results")
	bool bFlipResultsPanel = false;

	// --- Setup ---

	/** Mole class to create at each hole. Defaults to BP_Mole (falls back to MoleBase if BP_Mole is missing). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole Spawner|Setup")
	TSubclassOf<AMoleBase> MoleClass;

	/** Create a mole in every static mesh actor whose mesh is named HoleMeshName */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole Spawner|Setup")
	bool bCreateMolesAtHoles = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole Spawner|Setup")
	FName HoleMeshName = TEXT("Hole");

	/** Size of created moles (use if the mole looks too big/small for the holes) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole Spawner|Setup", meta = (ClampMin = "0.01"))
	float MoleScale = 1.0f;

	// --- Gameplay ---

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole Spawner|Gameplay")
	bool bStartOnBeginPlay = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole Spawner|Gameplay")
	bool bResetScoreOnStart = true;

	/** Seconds before the first mole appears */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole Spawner|Gameplay", meta = (ClampMin = "0.0"))
	float StartDelay = 2.0f;

	/** Seconds between pop-ups at the start / once fully ramped up */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole Spawner|Gameplay", meta = (ClampMin = "0.1"))
	float StartInterval = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole Spawner|Gameplay", meta = (ClampMin = "0.1"))
	float MinInterval = 0.5f;

	/** How long moles stay up at the start / once fully ramped up */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole Spawner|Gameplay", meta = (ClampMin = "0.1"))
	float StartStayDuration = 1.6f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole Spawner|Gameplay", meta = (ClampMin = "0.1"))
	float MinStayDuration = 0.8f;

	/** Seconds to go from Start values to Min values */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole Spawner|Gameplay", meta = (ClampMin = "1.0"))
	float RampDuration = 60.0f;

	/** Most moles allowed up at the same time */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole Spawner|Gameplay", meta = (ClampMin = "1"))
	int32 MaxActiveMoles = 2;

	// --- Decoys (Angela) ---
	/** Chance (0..1) that a popping mole is a decoy. 0 disables decoys. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole Spawner|Decoys", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float DecoyChance = 0.2f;

	/** Round progress (0..1) before decoys can appear, so the first seconds are easy */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole Spawner|Decoys", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float DecoyStartProgress = 0.15f;

	/** Most decoys allowed up at the same time */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mole Spawner|Decoys", meta = (ClampMin = "0"))
	int32 MaxSimultaneousDecoys = 1;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UPROPERTY()
	TArray<TObjectPtr<AMoleBase>> Moles;

	UPROPERTY()
	TObjectPtr<AActor> ResultsPanel;

	FTimerHandle SpawnTimer;
	double SpawnStartTime = 0.0;
	int32 LastPoppedIndex = INDEX_NONE;

	void GatherAndCreateMoles();
	void SpawnTick();
	void ScheduleNext(float Delay);
};
