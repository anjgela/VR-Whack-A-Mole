// MoleSpawner.cpp

#include "MoleSpawner.h"
#include "MoleBase.h"
#include "ScoreSubsystem.h"
#include "Components/BillboardComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

AMoleSpawner::AMoleSpawner()
{
	PrimaryActorTick.bCanEverTick = false;

	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

#if WITH_EDITORONLY_DATA
	// Makes the spawner visible/selectable in the editor viewport (not shown in game)
	if (UBillboardComponent* Sprite = CreateEditorOnlyDefaultSubobject<UBillboardComponent>(TEXT("Sprite")))
	{
		Sprite->SetupAttachment(GetRootComponent());
	}
#endif

	// Use the team's BP_Mole (MoleBase child with sounds) so Blueprint code that looks for
	// BP_Mole actors (e.g. the Level Blueprint P/H test keys) finds the spawned moles.
	static ConstructorHelpers::FClassFinder<AMoleBase> BPMoleClass(TEXT("/Game/XRFramework/Blueprints/BP_Mole"));
	MoleClass = BPMoleClass.Succeeded() ? BPMoleClass.Class : TSubclassOf<AMoleBase>(AMoleBase::StaticClass());
}

void AMoleSpawner::BeginPlay()
{
	Super::BeginPlay();

	GatherAndCreateMoles();

	if (bStartOnBeginPlay)
	{
		StartSpawning();
	}
}

void AMoleSpawner::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(SpawnTimer);
	}
	Super::EndPlay(EndPlayReason);
}

void AMoleSpawner::GatherAndCreateMoles()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	// Moles someone placed by hand
	for (TActorIterator<AMoleBase> It(World); It; ++It)
	{
		Moles.AddUnique(*It);
	}

	if (!bCreateMolesAtHoles || !MoleClass)
	{
		return;
	}

	const FString HoleName = HoleMeshName.ToString();

	for (TActorIterator<AStaticMeshActor> It(World); It; ++It)
	{
		UStaticMeshComponent* HoleComponent = It->GetStaticMeshComponent();
		const UStaticMesh* HoleMesh = HoleComponent ? HoleComponent->GetStaticMesh() : nullptr;
		if (!HoleMesh || !HoleMesh->GetName().Equals(HoleName, ESearchCase::IgnoreCase))
		{
			continue;
		}

		// Centre of the hole, at its top surface
		const FBoxSphereBounds& Bounds = HoleComponent->Bounds;
		const FVector Spot(Bounds.Origin.X, Bounds.Origin.Y, Bounds.Origin.Z + Bounds.BoxExtent.Z);

		bool bAlreadyHasMole = false;
		for (const AMoleBase* Existing : Moles)
		{
			if (Existing && FVector::Dist2D(Existing->GetActorLocation(), Spot) < 30.0)
			{
				bAlreadyHasMole = true;
				break;
			}
		}
		if (bAlreadyHasMole)
		{
			continue;
		}

		FActorSpawnParameters Params;
		Params.Owner = this;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

		const FTransform MoleTransform(FRotator(0.0, It->GetActorRotation().Yaw, 0.0), Spot, FVector(MoleScale));
		if (AMoleBase* Mole = World->SpawnActor<AMoleBase>(MoleClass, MoleTransform, Params))
		{
			Moles.Add(Mole);
		}
	}

	UE_LOG(LogTemp, Log, TEXT("MoleSpawner: %d mole(s) ready"), Moles.Num());
}

void AMoleSpawner::StartSpawning()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (bResetScoreOnStart)
	{
		if (UScoreSubsystem* ScoreSubsystem = World->GetSubsystem<UScoreSubsystem>())
		{
			ScoreSubsystem->ResetScore();
		}
	}

	SpawnStartTime = World->GetTimeSeconds() + StartDelay;
	ScheduleNext(FMath::Max(0.01f, StartDelay));
}

void AMoleSpawner::StopSpawning()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(SpawnTimer);
	}

	for (AMoleBase* Mole : Moles)
	{
		if (Mole)
		{
			Mole->Retract();
		}
	}
}

TArray<AMoleBase*> AMoleSpawner::GetMoles() const
{
	TArray<AMoleBase*> Result;
	for (AMoleBase* Mole : Moles)
	{
		if (Mole)
		{
			Result.Add(Mole);
		}
	}
	return Result;
}

void AMoleSpawner::ScheduleNext(float Delay)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(SpawnTimer, this, &AMoleSpawner::SpawnTick, Delay, false);
	}
}

void AMoleSpawner::SpawnTick()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const float Ramp = FMath::Clamp(static_cast<float>((World->GetTimeSeconds() - SpawnStartTime) / RampDuration), 0.0f, 1.0f);

	int32 ActiveCount = 0;
	TArray<int32> HiddenIndices;
	for (int32 Index = 0; Index < Moles.Num(); ++Index)
	{
		const AMoleBase* Mole = Moles[Index];
		if (!Mole)
		{
			continue;
		}
		if (Mole->GetMoleState() == EMolePhysicsState::Hidden)
		{
			HiddenIndices.Add(Index);
		}
		else
		{
			++ActiveCount;
		}
	}

	if (ActiveCount < MaxActiveMoles && HiddenIndices.Num() > 0)
	{
		// Avoid popping the same hole twice in a row when there's a choice
		if (HiddenIndices.Num() > 1)
		{
			HiddenIndices.Remove(LastPoppedIndex);
		}

		const int32 Chosen = HiddenIndices[FMath::RandRange(0, HiddenIndices.Num() - 1)];
		LastPoppedIndex = Chosen;
		Moles[Chosen]->PopUp(FMath::Lerp(StartStayDuration, MinStayDuration, Ramp));
	}

	const float Interval = FMath::Lerp(StartInterval, MinInterval, Ramp) * FMath::FRandRange(0.8f, 1.2f);
	ScheduleNext(Interval);
}

// --- Debug console commands (testing without a headset) ---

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
			if (It->GetMoleState() == EMolePhysicsState::Hidden)
			{
				It->PopUp(5.0f);
			}
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GWhackWhackAllCmd(
	TEXT("Whack.WhackAll"),
	TEXT("Simulates a hammer hit on every mole that is currently up (drops coins, adds score)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateStatic([](const TArray<FString>& Args, UWorld* World)
	{
		if (!World)
		{
			return;
		}
		for (TActorIterator<AMoleBase> It(World); It; ++It)
		{
			It->DebugWhack();
		}
	}));
