// MoleSpawner.cpp

#include "MoleSpawner.h"
#include "MoleBase.h"
#include "ScoreSubsystem.h"
#include "ScoreboardComponent.h"
#include "Blueprint/UserWidget.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/BillboardComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextBlock.h"
#include "Components/WidgetComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"
#include "UObject/UnrealType.h"

AMoleSpawner::AMoleSpawner()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

#if WITH_EDITORONLY_DATA
	if (UBillboardComponent* Sprite = CreateEditorOnlyDefaultSubobject<UBillboardComponent>(TEXT("Sprite")))
	{
		Sprite->SetupAttachment(GetRootComponent());
	}
#endif

	static ConstructorHelpers::FClassFinder<AMoleBase> BPMoleClass(TEXT("/Game/XRFramework/Blueprints/BP_Mole"));
	MoleClass = BPMoleClass.Succeeded() ? BPMoleClass.Class : TSubclassOf<AMoleBase>(AMoleBase::StaticClass());

	static ConstructorHelpers::FClassFinder<AActor> MenuActorClass(TEXT("/Game/BP_MainMenu"));
	if (MenuActorClass.Succeeded())
	{
		ResultsMenuClass = MenuActorClass.Class;
	}

	static ConstructorHelpers::FClassFinder<UUserWidget> ResultsWidget(TEXT("/Game/WBP_Results"));
	if (ResultsWidget.Succeeded())
	{
		ResultsWidgetClass = ResultsWidget.Class;
	}

	static ConstructorHelpers::FClassFinder<AActor> RoundMgrFinder(TEXT("/Game/BP_RoundManager"));
	if (RoundMgrFinder.Succeeded())
	{
		RoundManagerClass = RoundMgrFinder.Class;
	}
}

void AMoleSpawner::BeginPlay()
{
	Super::BeginPlay();

	EnsureWristScoreboardAttached();
	GatherAndCreateMoles();

	if (bStartOnBeginPlay)
	{
		StartSpawning();
	}

	EnsureRoundManagerSpawned();
	SetActorTickEnabled(bEnableDesktopTestKeys);
}

void AMoleSpawner::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(SpawnTimer);
	}
	Super::EndPlay(EndPlayReason);
}

void AMoleSpawner::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!bWristScoreboardAttached && bAutoAttachWristScoreboard)
	{
		EnsureWristScoreboardAttached();
	}

	if (bEnableDesktopTestKeys)
	{
		PollDesktopTestKeys();
	}
}

void AMoleSpawner::EnsureWristScoreboardAttached()
{
	if (!bAutoAttachWristScoreboard || bWristScoreboardAttached)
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
		bWristScoreboardAttached = true;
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
		Scoreboard->AttachToComponent(AttachTarget, FAttachmentTransformRules::KeepRelativeTransform);
		bWristScoreboardAttached = true;
	}
}

void AMoleSpawner::EnsureRoundManagerSpawned()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	// Ensure BP_WhackGameInstance.RoundDuration defaults to 60s when launching L_XRTemplate directly in PIE
	// (skipping MainMenu), and sync RampDuration to the selected 30/60/90s round length.
	if (UGameInstance* GI = World->GetGameInstance())
	{
		if (FDoubleProperty* DurationProp = FindFProperty<FDoubleProperty>(GI->GetClass(), TEXT("RoundDuration")))
		{
			double* DurationPtr = DurationProp->ContainerPtrToValuePtr<double>(GI);
			if (DurationPtr)
			{
				if (*DurationPtr <= 0.0)
				{
					*DurationPtr = 60.0;
				}
				RampDuration = FMath::Max(10.0f, static_cast<float>(*DurationPtr));
			}
		}
	}

	if (!bAutoSpawnRoundManager || !RoundManagerClass)
	{
		return;
	}

	if (UGameplayStatics::GetActorOfClass(this, RoundManagerClass) != nullptr)
	{
		return;
	}

	FActorSpawnParameters Params;
	Params.Owner = this;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	World->SpawnActor<AActor>(RoundManagerClass, FTransform::Identity, Params);
}

void AMoleSpawner::GatherAndCreateMoles()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	// Gather any AMoleBase / BP_Mole actors already placed in the level
	for (TActorIterator<AMoleBase> It(World); It; ++It)
	{
		if (IsValid(*It))
		{
			Moles.AddUnique(*It);
		}
	}

	if (bCreateMolesAtHoles && MoleClass)
	{
		const FString HoleName = HoleMeshName.ToString();

		for (TActorIterator<AStaticMeshActor> It(World); It; ++It)
		{
			UStaticMeshComponent* HoleComponent = It->GetStaticMeshComponent();
			const UStaticMesh* HoleMesh = HoleComponent ? HoleComponent->GetStaticMesh() : nullptr;
			if (!HoleMesh || !HoleMesh->GetName().Equals(HoleName, ESearchCase::IgnoreCase))
			{
				continue;
			}

			const FBoxSphereBounds& Bounds = HoleComponent->Bounds;
			const FVector Spot(Bounds.Origin.X, Bounds.Origin.Y, Bounds.Origin.Z + Bounds.BoxExtent.Z);

			// Skip holes that already have a hand-placed mole inside them (prevents duplicate overlapping moles)
			bool bHoleAlreadyHasMole = false;
			for (const AMoleBase* ExistingMole : Moles)
			{
				if (ExistingMole && FVector::DistSquared2D(ExistingMole->GetActorLocation(), Spot) <= FMath::Square(150.0f))
				{
					bHoleAlreadyHasMole = true;
					break;
				}
			}
			if (bHoleAlreadyHasMole)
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
	}

	for (AMoleBase* Mole : Moles)
	{
		if (Mole)
		{
			Mole->OnMoleMissed.AddUniqueDynamic(this, &AMoleSpawner::HandleMoleMissed);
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

	EnsureWristScoreboardAttached();

	if (ResultsPanel)
	{
		ResultsPanel->Destroy();
		ResultsPanel = nullptr;
	}

	if (bResetScoreOnStart)
	{
		if (UScoreSubsystem* ScoreSubsystem = World->GetSubsystem<UScoreSubsystem>())
		{
			ScoreSubsystem->ResetScore();
		}
	}

	bIsSpawningActive = true;
	SpawnStartTime = World->GetTimeSeconds() + StartDelay;
	ScheduleNext(FMath::Max(0.01f, StartDelay));
}

void AMoleSpawner::StopSpawning()
{
	bIsSpawningActive = false;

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

	if (bShowResultsWhenStopped)
	{
		int32 FinalScore = 0;
		if (UWorld* World = GetWorld())
		{
			if (UScoreSubsystem* ScoreSubsystem = World->GetSubsystem<UScoreSubsystem>())
			{
				FinalScore = ScoreSubsystem->GetScore();
			}
		}
		ShowResultsPanel(FinalScore >= WinScore);
	}
}

void AMoleSpawner::ShowResultsPanel(bool bWon)
{
	UWorld* World = GetWorld();
	if (!World || !ResultsMenuClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("MoleSpawner: no ResultsMenuClass set, can't show results"));
		return;
	}

	if (ResultsPanel)
	{
		ResultsPanel->Destroy();
		ResultsPanel = nullptr;
	}

	FVector CameraLocation = GetActorLocation();
	FRotator CameraRotation = FRotator::ZeroRotator;
	if (APlayerCameraManager* CameraManager = UGameplayStatics::GetPlayerCameraManager(this, 0))
	{
		CameraLocation = CameraManager->GetCameraLocation();
		CameraRotation = CameraManager->GetCameraRotation();
	}
	const FVector Forward = FRotator(0.0, CameraRotation.Yaw, 0.0).Vector();
	const FVector PanelLocation = CameraLocation + Forward * ResultsDistance;
	const double FacingYaw = (CameraLocation - PanelLocation).Rotation().Yaw + (bFlipResultsPanel ? 180.0 : 0.0);
	const FTransform PanelTransform(FRotator(0.0, FacingYaw, 0.0), PanelLocation);

	FActorSpawnParameters Params;
	Params.Owner = this;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ResultsPanel = World->SpawnActor<AActor>(ResultsMenuClass, PanelTransform, Params);
	if (!ResultsPanel)
	{
		return;
	}

	UWidgetComponent* WidgetComponent = ResultsPanel->FindComponentByClass<UWidgetComponent>();
	if (!WidgetComponent)
	{
		UE_LOG(LogTemp, Warning, TEXT("MoleSpawner: results menu actor has no Widget component"));
		return;
	}

	// Block the 3DWidget trace channel (ECC_GameTraceChannel1) so BP_XRPawn's VR laser pointers can click buttons
	WidgetComponent->SetTwoSided(true);
	WidgetComponent->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	WidgetComponent->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Block);

	if (ResultsWidgetClass)
	{
		WidgetComponent->SetWidgetClass(ResultsWidgetClass);
		WidgetComponent->InitWidget();
	}

	int32 FinalScore = 0;
	if (UScoreSubsystem* ScoreSubsystem = World->GetSubsystem<UScoreSubsystem>())
	{
		FinalScore = ScoreSubsystem->GetScore();
	}

	if (UUserWidget* Widget = WidgetComponent->GetUserWidgetObject())
	{
		if (UTextBlock* Title = Cast<UTextBlock>(Widget->GetWidgetFromName(TEXT("TitleText"))))
		{
			Title->SetText(FText::FromString(bWon ? TEXT("YOU WIN!") : TEXT("TIME'S UP!")));
		}
		if (UTextBlock* Coins = Cast<UTextBlock>(Widget->GetWidgetFromName(TEXT("CoinsText"))))
		{
			Coins->SetText(FText::FromString(FString::Printf(TEXT("Coins: %d"), FinalScore)));
		}
	}

	UE_LOG(LogTemp, Log, TEXT("MoleSpawner: round over (%s, score %d)"), bWon ? TEXT("win") : TEXT("time up"), FinalScore);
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

bool AMoleSpawner::PopRandomMole(bool bForceDecoy)
{
	int32 ActiveCount = 0;
	int32 ActiveDecoyCount = 0;
	TArray<int32> HiddenIndices;

	for (int32 Index = 0; Index < Moles.Num(); ++Index)
	{
		const AMoleBase* Mole = Moles[Index];
		if (!IsValid(Mole))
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
			if (Mole->IsDecoy())
			{
				++ActiveDecoyCount;
			}
		}
	}

	if (HiddenIndices.Num() == 0)
	{
		return false;
	}

	if (!bForceDecoy && ActiveCount >= MaxActiveMoles)
	{
		return false;
	}

	if (HiddenIndices.Num() > 1)
	{
		HiddenIndices.Remove(LastPoppedIndex);
	}

	const int32 Chosen = HiddenIndices[FMath::RandRange(0, HiddenIndices.Num() - 1)];
	LastPoppedIndex = Chosen;

	float Ramp = 0.0f;
	if (const UWorld* World = GetWorld())
	{
		Ramp = FMath::Clamp(static_cast<float>((World->GetTimeSeconds() - SpawnStartTime) / FMath::Max(1.0f, RampDuration)), 0.0f, 1.0f);
	}

	const bool bAsDecoy = bForceDecoy || (
		DecoyChance > 0.0f
		&& Ramp >= DecoyStartProgress
		&& ActiveDecoyCount < MaxSimultaneousDecoys
		&& FMath::FRand() < DecoyChance
	);

	const float StayTime = bForceDecoy ? 3.0f : FMath::Lerp(StartStayDuration, MinStayDuration, Ramp);
	Moles[Chosen]->PopUp(StayTime, bAsDecoy);
	return true;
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
		PopRandomMole(false);
	}

	if (PC->WasInputKeyJustPressed(EKeys::D))
	{
		PopRandomMole(true);
	}

	if (PC->WasInputKeyJustPressed(EKeys::H))
	{
		for (AMoleBase* Mole : Moles)
		{
			if (IsValid(Mole) && Mole->IsUp())
			{
				Mole->DebugWhack(false);
			}
		}
	}

	if (PC->WasInputKeyJustPressed(EKeys::C))
	{
		for (AMoleBase* Mole : Moles)
		{
			if (IsValid(Mole) && Mole->IsUp())
			{
				Mole->DebugWhack(true);
			}
		}
	}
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
	if (!World || !bIsSpawningActive)
	{
		return;
	}

	EnsureWristScoreboardAttached();

	const float Ramp = FMath::Clamp(static_cast<float>((World->GetTimeSeconds() - SpawnStartTime) / FMath::Max(1.0f, RampDuration)), 0.0f, 1.0f);

	PopRandomMole(false);

	const float Interval = FMath::Lerp(StartInterval, MinInterval, Ramp) * FMath::FRandRange(0.8f, 1.2f);
	ScheduleNext(Interval);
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
}

// --- Debug console commands (testing without a VR headset) ---

static FAutoConsoleCommandWithWorldAndArgs GWhackPopAllCmd(
	TEXT("Whack.PopAll"),
	TEXT("Pops every hidden mole up as a normal mole for 5 seconds."),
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
				It->PopUp(5.0f, false);
			}
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GWhackPopDecoyCmd(
	TEXT("Whack.PopDecoy"),
	TEXT("Pops one hidden mole up as a penalty Decoy mole (Mole_20) for 5 seconds."),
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
				It->PopUp(5.0f, true);
				break;
			}
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GWhackWhackAllCmd(
	TEXT("Whack.WhackAll"),
	TEXT("Simulates a hammer hit on every mole that is currently up (drops coins or applies decoy penalty)."),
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
