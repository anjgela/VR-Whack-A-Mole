// ScoreSubsystem.h
// Holds the player's score for the current level. One instance per world, so it
// resets automatically when a new level (e.g. MainMenu -> game) is loaded.
//
// Blueprint usage:  Get ScoreSubsystem -> Add Score (Points)
// Console (PIE, press ` to open):  Whack.AddScore 5   |   Whack.ResetScore

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "ScoreSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnScoreChangedSignature, int32, NewScore, int32, Delta);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTimeLeftChangedSignature, int32, SecondsLeft);

UCLASS()
class VR_WHACK_A_MOLE_API UScoreSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	/** Adds points (use a negative value for penalties, e.g. hitting a decoy). Score never drops below 0. */
	UFUNCTION(BlueprintCallable, Category = "Score")
	void AddScore(int32 Points = 1);

	/** Sets the score back to 0 (call at round start / restart) */
	UFUNCTION(BlueprintCallable, Category = "Score")
	void ResetScore();

	UFUNCTION(BlueprintPure, Category = "Score")
	int32 GetScore() const { return Score; }

	/** Increments and returns the active consecutive-hit combo streak (used for rising musical SFX pitch) */
	UFUNCTION(BlueprintCallable, Category = "Score")
	int32 IncrementCombo() { return ++ComboStreak; }

	/** Resets the consecutive-hit combo streak back to 0 (called on missed mole or round reset) */
	UFUNCTION(BlueprintCallable, Category = "Score")
	void ResetCombo() { ComboStreak = 0; }

	UFUNCTION(BlueprintPure, Category = "Score")
	int32 GetComboStreak() const { return ComboStreak; }

	/** Fired every time the score changes. Delta is the actual change applied. */
	UPROPERTY(BlueprintAssignable, Category = "Score")
	FOnScoreChangedSignature OnScoreChanged;

	/** Tell the wrist scoreboard how much time is left in the round (called from BP_RoundManager).
	 *  Rounded up to whole seconds. The timer row stays hidden until this is first called. */
	UFUNCTION(BlueprintCallable, Category = "Score")
	void UpdateTimerDisplay(float SecondsLeft);

	/** Whole seconds left as last sent by UpdateTimerDisplay, or -1 if no timer is running */
	UFUNCTION(BlueprintPure, Category = "Score")
	int32 GetTimerDisplaySeconds() const { return TimerSeconds; }

	UPROPERTY(BlueprintAssignable, Category = "Score")
	FOnTimeLeftChangedSignature OnTimeLeftChanged;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	int32 Score = 0;
	int32 ComboStreak = 0;
	int32 TimerSeconds = -1;
};
