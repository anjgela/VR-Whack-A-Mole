// CoinActor.cpp

#include "CoinActor.h"
#include "CoinAnimationComponent.h"
#include "ScoreSubsystem.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

ACoinActor::ACoinActor()
{
	PrimaryActorTick.bCanEverTick = false;

	CoinRoot = CreateDefaultSubobject<USceneComponent>(TEXT("CoinRoot"));
	CoinRoot->SetMobility(EComponentMobility::Movable);
	SetRootComponent(CoinRoot);

	CoinMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CoinMesh"));
	CoinMesh->SetupAttachment(CoinRoot);
	CoinMesh->SetMobility(EComponentMobility::Movable);
	CoinMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	CoinMesh->SetGenerateOverlapEvents(false);
	// Stand the flat Coin mesh upright (90 deg Roll) and size it cleanly (~35 cm arcade coin)
	CoinMesh->SetRelativeRotation(FRotator(0.0f, 0.0f, 90.0f));
	CoinMesh->SetRelativeScale3D(FVector(0.35f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> DefaultCoinMesh(TEXT("/Game/Fab/Moles_and_Hammers/Coin.Coin"));
	if (DefaultCoinMesh.Succeeded())
	{
		CoinMesh->SetStaticMesh(DefaultCoinMesh.Object);
	}

	static ConstructorHelpers::FObjectFinder<USoundBase> DefaultChimeSound(TEXT("/Game/Audio/MoleSound.MoleSound"));
	if (DefaultChimeSound.Succeeded())
	{
		ChimeSound = DefaultChimeSound.Object;
	}

	static ConstructorHelpers::FObjectFinder<USoundAttenuation> DefaultAtten(TEXT("/Game/Audio/MoleSoundAttenuation.MoleSoundAttenuation"));
	if (DefaultAtten.Succeeded())
	{
		SoundAttenuation = DefaultAtten.Object;
	}

	CoinAnimation = CreateDefaultSubobject<UCoinAnimationComponent>(TEXT("CoinAnimation"));
}

void ACoinActor::BeginPlay()
{
	Super::BeginPlay();

	if (SoundAttenuation)
	{
		RuntimeSoundAttenuation = NewObject<USoundAttenuation>(this);
		RuntimeSoundAttenuation->Attenuation = SoundAttenuation->Attenuation;
		RuntimeSoundAttenuation->Attenuation.SpatializationAlgorithm = SPATIALIZATION_Default;
	}

	int32 ActiveCombo = 1;
	UWorld* World = GetWorld();
	if (World)
	{
		if (UScoreSubsystem* ScoreSubsystem = World->GetSubsystem<UScoreSubsystem>())
		{
			ActiveCombo = FMath::Max(1, ScoreSubsystem->GetComboStreak());
			if (ScoreValue != 0)
			{
				ScoreSubsystem->AddScore(ScoreValue);
			}
		}
	}

	// Musical rising pitch per consecutive combo hit (1.58x -> 2.15x) for crisp arcade coin feedback
	ResolvedChimePitch = FMath::Clamp(1.58f + (ActiveCombo - 1) * 0.07f + ExtraPitchOffset, 1.45f, 2.25f);
	if (bPlayComboChime && ChimeSound && World)
	{
		if (ChimeDelay > 0.005f)
		{
			World->GetTimerManager().SetTimer(ChimeTimerHandle, this, &ACoinActor::PlaySparkleChime, ChimeDelay, false);
		}
		else
		{
			PlaySparkleChime();
		}
	}

	if (CoinAnimation)
	{
		CoinAnimation->LateralDriftOffset = FountainDriftOffset;
		if (CustomFloatHeight > 0.0f)
		{
			CoinAnimation->FloatUpHeight = CustomFloatHeight;
		}
		CoinAnimation->OnCoinCollected.AddUniqueDynamic(this, &ACoinActor::HandleCoinCollected);
		CoinAnimation->PlayCoinAnimation(GetActorLocation());
		SetLifeSpan(CoinAnimation->AnimDuration + 2.0f);
	}
	else
	{
		Destroy();
	}
}

void ACoinActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ChimeTimerHandle);
	}

	Super::EndPlay(EndPlayReason);
}

void ACoinActor::PlaySparkleChime()
{
	if (ChimeSound)
	{
		USoundAttenuation* ActiveAtten = RuntimeSoundAttenuation ? RuntimeSoundAttenuation.Get() : SoundAttenuation.Get();
		UGameplayStatics::PlaySoundAtLocation(this, ChimeSound.Get(), GetActorLocation(), 0.62f, ResolvedChimePitch, 0.0f, ActiveAtten);
	}
}

void ACoinActor::HandleCoinCollected()
{
	Destroy();
}
