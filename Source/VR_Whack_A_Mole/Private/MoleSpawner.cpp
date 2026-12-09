// Fill out your copyright notice in the Description page of Project Settings.

#include "MoleSpawner.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "MoleBase.h"
#include "ScoreSubsystem.h"
#include "ScoreboardComponent.h"
#include "TimerManager.h"

AMoleSpawner::AMoleSpawner()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
}

void AMoleSpawner::BeginPlay()
{
	Super::BeginPlay();

	RefreshManagedMoles();
	EnsureWristScoreboardAttached();

	if (bAutoStartOnBeginPlay)
	{
		if (InitialStartDelay > 0.0f)
		{
			if (UWorld* World = GetWorld())
			{
				World->GetTimerManager().SetTimer(StartDelayTimerHandle, this, &AMoleSpawner::StartRound, InitialStartDelay, false);
			}
		}
		else
		{
			StartRound();
		}
	}
}

void AMoleSpawner::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(StartDelayTimerHandle);
		World->GetTimerManager().ClearTimer(SpawnTimerHandle);
	}

	Super::EndPlay(EndPlayReason);
}

void AMoleSpawner::EnsureWristScoreboardAttached()
{
	if (!bAutoAttachWristScoreboard)
	{
		return;
	}

	APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!PlayerPawn)
	{
		return;
	}

	if (PlayerPawn->FindComponentByClass<UScoreboardComponent>() != nullptr)
	{
		return;
	}

	USceneComponent* AttachTarget = nullptr;
	TInlineComponentArray<USceneComponent*> SceneComponents;
	PlayerPawn->GetComponents(SceneComponents);
	for (USceneComponent* Comp : SceneComponents)
	{
		if (!Comp)
		{
			continue;
		}
		const FString CompName = Comp->GetName();
		if (CompName.Equals(TEXT("MotionControllerLeftGrip"), ESearchCase::IgnoreCase))
		{
			AttachTarget = Comp;
			break;
		}
		if (!AttachTarget && CompName.Contains(TEXT("Left"), ESearchCase::IgnoreCase))
		{
			AttachTarget = Comp;
		}
	}

	if (!AttachTarget)
	{
		AttachTarget = PlayerPawn->GetRootComponent();
	}
	if (!AttachTarget)
	{
		return;
	}

	UScoreboardComponent* Scoreboard = NewObject<UScoreboardComponent>(PlayerPawn, TEXT("WristScoreboard"));
	if (Scoreboard)
	{
		PlayerPawn->AddInstanceComponent(Scoreboard);
		Scoreboard->SetupAttachment(AttachTarget);
		Scoreboard->RegisterComponent();
	}
}

void AMoleSpawner::RefreshManagedMoles()
{
	// Remove any stale/null or duplicate entries
	TSet<AMoleBase*> UniqueMoles;
	for (int32 Index = ManagedMoles.Num() - 1; Index >= 0; --Index)
	{
		AMoleBase* Mole = ManagedMoles[Index].Get();
		if (!IsValid(Mole) || UniqueMoles.Contains(Mole))
		{
			ManagedMoles.RemoveAt(Index);
		}
		else
		{
			UniqueMoles.Add(Mole);
		}
	}

	// Auto-discover all AMoleBase actors in the world if none were assigned manually
	if (ManagedMoles.Num() == 0 && GetWorld())
	{
		TArray<AActor*> FoundActors;
		UGameplayStatics::GetAllActorsOfClass(GetWorld(), AMoleBase::StaticClass(), FoundActors);
		for (AActor* Actor : FoundActors)
		{
			if (AMoleBase* Mole = Cast<AMoleBase>(Actor))
			{
				ManagedMoles.Add(Mole);
			}
		}
	}

	BindMoleEvents();

	if (ManagedMoles.Num() == 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("AMoleSpawner '%s': No AMoleBase actors found in the level! Make sure BP_Mole inherits from AMoleBase and is placed in the level."), *GetName());
	}
}

void AMoleSpawner::BindMoleEvents()
{
	for (const TObjectPtr<AMoleBase>& MolePtr : ManagedMoles)
	{
		if (AMoleBase* Mole = MolePtr.Get(); IsValid(Mole))
		{
			Mole->OnMoleWhacked.AddUniqueDynamic(this, &AMoleSpawner::HandleMoleWhacked);
			Mole->OnMoleMissed.AddUniqueDynamic(this, &AMoleSpawner::HandleMoleMissed);
		}
	}
}

void AMoleSpawner::StartRound()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(StartDelayTimerHandle);
		World->GetTimerManager().ClearTimer(SpawnTimerHandle);

		if (UScoreSubsystem* ScoreSubsystem = World->GetSubsystem<UScoreSubsystem>())
		{
			ScoreSubsystem->ResetScore();
		}
	}

	EnsureWristScoreboardAttached();

	if (ManagedMoles.Num() == 0)
	{
		RefreshManagedMoles();
	}

	for (const TObjectPtr<AMoleBase>& MolePtr : ManagedMoles)
	{
		if (AMoleBase* Mole = MolePtr.Get(); IsValid(Mole))
		{
			Mole->ResetToHidden();
		}
	}

	Score = 0;
	CurrentCombo = 0;
	BestCombo = 0;
	TotalHits = 0;
	TotalMisses = 0;
	LastPoppedMole = nullptr;
	TimeRemaining = (RoundDuration > 0.0f) ? RoundDuration : 0.0f;
	bIsRoundActive = true;

	SetActorTickEnabled(RoundDuration > 0.0f || bEnableDesktopTestKeys);
	OnRoundStarted.Broadcast();
	OnScoreUpdated.Broadcast(Score, CurrentCombo, 0);

	// Pop the first mole right away, then schedule the next wave
	PopRandomMole();
	ScheduleNextSpawn();
}

void AMoleSpawner::StopRound()
{
	if (!bIsRoundActive)
	{
		return;
	}

	bIsRoundActive = false;
	SetActorTickEnabled(bEnableDesktopTestKeys);
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(StartDelayTimerHandle);
		World->GetTimerManager().ClearTimer(SpawnTimerHandle);
	}

	for (const TObjectPtr<AMoleBase>& MolePtr : ManagedMoles)
	{
		if (AMoleBase* Mole = MolePtr.Get(); IsValid(Mole))
		{
			Mole->Retract();
		}
	}

	OnRoundEnded.Broadcast(Score, TotalHits, TotalMisses, BestCombo);
}

void AMoleSpawner::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (bEnableDesktopTestKeys)
	{
		PollDesktopTestKeys();
	}

	if (!bIsRoundActive || RoundDuration <= 0.0f)
	{
		if (!bEnableDesktopTestKeys)
		{
			SetActorTickEnabled(false);
		}
		return;
	}

	TimeRemaining = FMath::Max(0.0f, TimeRemaining - DeltaTime);
	if (TimeRemaining <= 0.0f)
	{
		StopRound();
	}
}

void AMoleSpawner::PollDesktopTestKeys()
{
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!PC)
	{
		return;
	}

	if (PC->WasInputKeyJustPressed(EKeys::P))
	{
		PopRandomMole();
	}

	if (PC->WasInputKeyJustPressed(EKeys::H))
	{
		for (const TObjectPtr<AMoleBase>& MolePtr : ManagedMoles)
		{
			if (AMoleBase* Mole = MolePtr.Get(); IsValid(Mole) && Mole->IsUp())
			{
				Mole->DebugWhack(false);
			}
		}
	}

	if (PC->WasInputKeyJustPressed(EKeys::C))
	{
		for (const TObjectPtr<AMoleBase>& MolePtr : ManagedMoles)
		{
			if (AMoleBase* Mole = MolePtr.Get(); IsValid(Mole) && Mole->IsUp())
			{
				Mole->DebugWhack(true);
			}
		}
	}
}

bool AMoleSpawner::PopRandomMole()
{
	int32 ActiveCount = 0;
	TArray<AMoleBase*> AvailableMoles;
	AvailableMoles.Reserve(ManagedMoles.Num());

	for (const TObjectPtr<AMoleBase>& MolePtr : ManagedMoles)
	{
		AMoleBase* Mole = MolePtr.Get();
		if (!IsValid(Mole))
		{
			continue;
		}

		if (Mole->IsAvailableToPopUp())
		{
			AvailableMoles.Add(Mole);
		}
		else
		{
			ActiveCount++;
		}
	}

	if (ActiveCount >= MaxSimultaneousMoles || AvailableMoles.Num() == 0)
	{
		return false;
	}

	// Avoid popping the exact same hole twice in a row when at least one different hole is available
	if (AvailableMoles.Num() > 1 && LastPoppedMole.IsValid())
	{
		TArray<AMoleBase*> FilteredMoles = AvailableMoles;
		FilteredMoles.Remove(LastPoppedMole.Get());
		if (FilteredMoles.Num() > 0)
		{
			AvailableMoles = MoveTemp(FilteredMoles);
		}
	}

	if (AvailableMoles.Num() == 0)
	{
		return false;
	}

	const int32 RandomIndex = FMath::RandRange(0, AvailableMoles.Num() - 1);
	AMoleBase* ChosenMole = AvailableMoles[RandomIndex];
	if (!IsValid(ChosenMole))
	{
		return false;
	}

	const float Progress = GetRoundProgress();
	const float StayDuration = FMath::Max(0.2f, FMath::Lerp(InitialStayDuration, MinStayDuration, Progress));

	LastPoppedMole = ChosenMole;
	ChosenMole->PopUp(StayDuration);
	return true;
}

void AMoleSpawner::ScheduleNextSpawn()
{
	if (!bIsRoundActive)
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		const float Progress = GetRoundProgress();
		const float SpawnInterval = FMath::Max(0.1f, FMath::Lerp(InitialSpawnInterval, MinSpawnInterval, Progress));
		World->GetTimerManager().SetTimer(SpawnTimerHandle, this, &AMoleSpawner::OnSpawnTimerElapsed, SpawnInterval, false);
	}
}

void AMoleSpawner::OnSpawnTimerElapsed()
{
	if (!bIsRoundActive)
	{
		return;
	}

	PopRandomMole();
	ScheduleNextSpawn();
}

float AMoleSpawner::GetRoundProgress() const
{
	if (RoundDuration <= 0.0f)
	{
		// Endless mode ramps smoothly over the first 25 hits
		return FMath::Clamp(static_cast<float>(TotalHits) / 25.0f, 0.0f, 1.0f);
	}

	return FMath::Clamp(1.0f - (TimeRemaining / RoundDuration), 0.0f, 1.0f);
}

void AMoleSpawner::HandleMoleWhacked(AMoleBase* Mole, const FHitData& HitData)
{
	if (!bIsRoundActive)
	{
		return;
	}

	TotalHits++;
	CurrentCombo++;
	BestCombo = FMath::Max(BestCombo, CurrentCombo);

	int32 BasePoints = GlancingPoints;
	switch (HitData.Quality)
	{
	case EHitQuality::Critical:
		BasePoints = CriticalPoints;
		break;
	case EHitQuality::Solid:
		BasePoints = SolidPoints;
		break;
	case EHitQuality::Glancing:
	default:
		BasePoints = GlancingPoints;
		break;
	}

	const float ComboMultiplier = 1.0f + (FMath::Min(CurrentCombo - 1, 5) * 0.25f);
	const int32 PointsAwarded = FMath::RoundToInt(BasePoints * ComboMultiplier);
	Score += PointsAwarded;

	OnScoreUpdated.Broadcast(Score, CurrentCombo, PointsAwarded);
}

void AMoleSpawner::HandleMoleMissed(AMoleBase* Mole)
{
	if (UWorld* World = GetWorld())
	{
		if (UScoreSubsystem* ScoreSubsystem = World->GetSubsystem<UScoreSubsystem>())
		{
			ScoreSubsystem->ResetCombo();
		}
	}

	if (!bIsRoundActive)
	{
		return;
	}

	TotalMisses++;
	CurrentCombo = 0;

	OnScoreUpdated.Broadcast(Score, CurrentCombo, 0);
}

// --- Debug console commands (testing without a VR headset) ---

static FAutoConsoleCommandWithWorldAndArgs GWhackPopAllCmd(
	TEXT("Whack.PopAll"),
	TEXT("Pops every hidden mole up for 5 seconds."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateStatic([](const TArray<FString>& Args, UWorld* World)
	{
		if (!World)
		{
			return;
		}
		for (TActorIterator<AMoleBase> It(World); It; ++It)
		{
			if (It->IsAvailableToPopUp())
			{
				It->PopUp(5.0f);
			}
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GWhackWhackAllCmd(
	TEXT("Whack.WhackAll"),
	TEXT("Simulates a hammer hit on every mole that is currently up (drops coins, plays SFX, adds score)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateStatic([](const TArray<FString>& Args, UWorld* World)
	{
		if (!World)
		{
			return;
		}
		for (TActorIterator<AMoleBase> It(World); It; ++It)
		{
			It->DebugWhack(false);
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GWhackCritAllCmd(
	TEXT("Whack.CritAll"),
	TEXT("Simulates a Critical hammer hit on every mole that is currently up (2-coin fountain + double chime + dazed wobble)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateStatic([](const TArray<FString>& Args, UWorld* World)
	{
		if (!World)
		{
			return;
		}
		for (TActorIterator<AMoleBase> It(World); It; ++It)
		{
			It->DebugWhack(true);
		}
	}));
