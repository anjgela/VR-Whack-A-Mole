// CoinActor.cpp

#include "CoinActor.h"
#include "CoinAnimationComponent.h"
#include "ScoreSubsystem.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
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

	CoinAnimation = CreateDefaultSubobject<UCoinAnimationComponent>(TEXT("CoinAnimation"));
}

void ACoinActor::BeginPlay()
{
	Super::BeginPlay();

	// Award points right on whack so the VR wrist scoreboard responds immediately
	if (ScoreValue != 0)
	{
		if (UWorld* World = GetWorld())
		{
			if (UScoreSubsystem* ScoreSubsystem = World->GetSubsystem<UScoreSubsystem>())
			{
				ScoreSubsystem->AddScore(ScoreValue);
			}
		}
	}

	if (CoinAnimation)
	{
		CoinAnimation->OnCoinCollected.AddUniqueDynamic(this, &ACoinActor::HandleCoinCollected);
		CoinAnimation->PlayCoinAnimation(GetActorLocation());
		SetLifeSpan(CoinAnimation->AnimDuration + 2.0f);
	}
	else
	{
		Destroy();
	}
}

void ACoinActor::HandleCoinCollected()
{
	Destroy();
}
