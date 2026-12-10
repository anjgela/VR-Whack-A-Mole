// ScoreSubsystem.cpp

#include "ScoreSubsystem.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

bool UScoreSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	// Only exists while actually playing (PIE or packaged game), not in editor preview worlds
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UScoreSubsystem::AddScore(int32 Points)
{
	if (Points < 0)
	{
		ComboStreak = 0;
	}

	const int32 OldScore = Score;
	Score = FMath::Max(0, Score + Points);

	const int32 Delta = Score - OldScore;
	if (Delta != 0)
	{
		OnScoreChanged.Broadcast(Score, Delta);
	}
}

void UScoreSubsystem::ResetScore()
{
	const int32 Delta = -Score;
	Score = 0;
	ComboStreak = 0;
	OnScoreChanged.Broadcast(Score, Delta);
}

void UScoreSubsystem::UpdateTimerDisplay(float SecondsLeft)
{
	const int32 NewSeconds = FMath::Max(0, FMath::CeilToInt(SecondsLeft));
	if (NewSeconds != TimerSeconds)
	{
		TimerSeconds = NewSeconds;
		OnTimeLeftChanged.Broadcast(TimerSeconds);
	}
}

// --- Debug console commands (handy for testing without a headset) ---

static FAutoConsoleCommandWithWorldAndArgs GWhackAddScoreCmd(
	TEXT("Whack.AddScore"),
	TEXT("Adds points to the score (default 1). Usage: Whack.AddScore [Points]"),
	FConsoleCommandWithWorldAndArgsDelegate::CreateStatic([](const TArray<FString>& Args, UWorld* World)
	{
		if (UScoreSubsystem* ScoreSubsystem = World ? World->GetSubsystem<UScoreSubsystem>() : nullptr)
		{
			const int32 Points = Args.Num() > 0 ? FCString::Atoi(*Args[0]) : 1;
			ScoreSubsystem->AddScore(Points);
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GWhackResetScoreCmd(
	TEXT("Whack.ResetScore"),
	TEXT("Resets the score to 0."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateStatic([](const TArray<FString>& Args, UWorld* World)
	{
		if (UScoreSubsystem* ScoreSubsystem = World ? World->GetSubsystem<UScoreSubsystem>() : nullptr)
		{
			ScoreSubsystem->ResetScore();
		}
	}));
