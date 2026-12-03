// CoinActor.cpp

#include "CoinActor.h"
#include "CoinAnimationComponent.h"
#include "ScoreSubsystem.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "UObject/ConstructorHelpers.h"

ACoinActor::ACoinActor()
{
	//
	PrimaryActorTick.bCanEverTick = false;

	//create the coin mesh and set it as the root component
	CoinMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CoinMesh"));
	SetRootComponent(CoinMesh);
	CoinMesh->SetMobility(EComponentMobility::Movable);
	CoinMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	CoinMesh->SetGenerateOverlapEvents(false);

	// Default look so a CoinActor works as soon as it's placed/spawned (a Blueprint child can override it)
	static ConstructorHelpers::FObjectFinder<UStaticMesh> DefaultCoinMesh(TEXT("/Game/Fab/Moles_and_Hammers/Coin.Coin"));
	if (DefaultCoinMesh.Succeeded())
	{
		CoinMesh->SetStaticMesh(DefaultCoinMesh.Object);
	}
	
	//use the CoinAnimationComponent to handle the coin's pop, spin, float up, shrink, and sounds
	CoinAnimation = CreateDefaultSubobject<UCoinAnimationComponent>(TEXT("CoinAnimation"));
}

void ACoinActor::BeginPlay()
{
	Super::BeginPlay();

	CoinAnimation->OnCoinCollected.AddDynamic(this, &ACoinActor::HandleCoinCollected);
	CoinAnimation->PlayCoinAnimation(GetActorLocation());

	// Safety net: never leave a coin lying around if the animation is interrupted
	SetLifeSpan(CoinAnimation->AnimDuration + 2.0f);
}

void ACoinActor::HandleCoinCollected()
{
	if (UWorld* World = GetWorld())
	{
		if (UScoreSubsystem* ScoreSubsystem = World->GetSubsystem<UScoreSubsystem>())
		{
			ScoreSubsystem->AddScore(ScoreValue);
		}
	}

	Destroy();
}
