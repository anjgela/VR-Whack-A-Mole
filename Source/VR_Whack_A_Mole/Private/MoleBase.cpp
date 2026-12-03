// Fill out your copyright notice in the Description page of Project Settings.


#include "MoleBase.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"

// Sets default values
AMoleBase::AMoleBase()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	PrimaryActorTick.bStartWithTickEnabled = false; // Zero tick cost while idle/hidden

	HoleAnchorRoot = CreateDefaultSubobject<USceneComponent>(TEXT("HoleAnchorRoot"));
	SetRootComponent(HoleAnchorRoot);

	HitCollider = CreateDefaultSubobject<USphereComponent>(TEXT("HitCollider"));
	HitCollider->SetupAttachment(HoleAnchorRoot);
	HitCollider->SetSphereRadius(14.0f);
	HitCollider->SetCollisionObjectType(ECC_Mole);
	HitCollider->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	HitCollider->SetCollisionResponseToAllChannels(ECR_Ignore);
	HitCollider->SetCollisionResponseToChannel(ECC_Hammer, ECR_Overlap);

	MoleMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MoleMesh"));
	MoleMesh->SetupAttachment(HoleAnchorRoot);
	MoleMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision); // Simple sphere collider handles all queries

}

// Called when the game starts or when spawned
void AMoleBase::BeginPlay()
{
	Super::BeginPlay();

	InitialRelativeMeshOffset = MoleMesh->GetRelativeLocation();
	InitialRelativeColliderOffset = HitCollider->GetRelativeLocation();
	BaseMeshScale = MoleMesh->GetRelativeScale3D();

	ResetToHidden();
	
}

void AMoleBase::PopUp(float OverrideStayDuration)
{
	ActiveStayDuration = (OverrideStayDuration > 0.0f) ? OverrideStayDuration : DefaultStayDuration;
	HitCollider->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	SetActorTickEnabled(true);
	SetState(EMolePhysicsState::PoppingUp);

	if (PopUpSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, PopUpSound, GetActorLocation());
	}
}

void AMoleBase::Retract()
{
	if (CurrentState == EMolePhysicsState::Hidden || CurrentState == EMolePhysicsState::Retracting)
	{
		return;
	}

	HitCollider->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetActorTickEnabled(true);
	SetState(EMolePhysicsState::Retracting);

	if (RetractSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, RetractSound, GetActorLocation());
	}
}

void AMoleBase::ResetToHidden()
{
	CurrentHeightAlpha = 0.0f;
	LastHitStrength = 0.0f;
	HitCollider->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ApplyHeightAndSquash(0.0f, 0.0f);
	SetState(EMolePhysicsState::Hidden);
	SetActorTickEnabled(false); // Stop ticking completely when hidden
}

void AMoleBase::OnWhacked_Implementation(const FHitData& HitData)
{
	// Ignore hits when hidden or already stunned/retracting
	if (CurrentState != EMolePhysicsState::PoppingUp && CurrentState != EMolePhysicsState::Active)
	{
		return;
	}

	LastHitStrength = FMath::Clamp(HitData.HitStrength, 0.1f, 1.5f);
	ReactionStartHeightAlpha = CurrentHeightAlpha;

	// Disable collider immediately so follow-through frames cannot double-score
	HitCollider->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	SetActorTickEnabled(true);
	SetState(EMolePhysicsState::Stunned);

	if (WhackedSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, WhackedSound, GetActorLocation());
	}

	OnMoleWhacked.Broadcast(this, HitData);
	BP_OnWhackedFeedback(HitData);
}

// Called every frame
void AMoleBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	StateElapsedTime += DeltaTime;

	switch (CurrentState)
	{
	case EMolePhysicsState::PoppingUp:
	{
		const float RawAlpha = FMath::Clamp(StateElapsedTime / FMath::Max(0.01f, PopUpDuration), 0.0f, 1.0f);
		// Slight spring overshoot curve (BackOut easing) so pop-up feels snappy and organic
		const float Overshoot = 1.70158f;
		const float Shifted = RawAlpha - 1.0f;
		CurrentHeightAlpha = 1.0f + (Overshoot + 1.0f) * FMath::Pow(Shifted, 3) + Overshoot * FMath::Pow(Shifted, 2);

		ApplyHeightAndSquash(CurrentHeightAlpha, 0.0f);

		if (RawAlpha >= 1.0f)
		{
			CurrentHeightAlpha = 1.0f;
			SetState(EMolePhysicsState::Active);
		}
		break;
	}

	case EMolePhysicsState::Active:
	{
		if (StateElapsedTime >= ActiveStayDuration)
		{
			Retract();
		}
		break;
	}

	case EMolePhysicsState::Stunned:
	{
		const float Alpha = FMath::Clamp(StateElapsedTime / FMath::Max(0.01f, HitReactionDuration), 0.0f, 1.0f);
		// Squash peaks early (sin wave) while mole gets knocked partway down into the hole
		const float SquashCurve = FMath::Sin(Alpha * PI) * FMath::Clamp(LastHitStrength, 0.3f, 1.0f);
		CurrentHeightAlpha = FMath::Lerp(ReactionStartHeightAlpha, 0.25f, FMath::InterpEaseOut(0.0f, 1.0f, Alpha, 2.0f));

		ApplyHeightAndSquash(CurrentHeightAlpha, SquashCurve);

		if (Alpha >= 1.0f)
		{
			SetState(EMolePhysicsState::Retracting);
		}
		break;
	}

	case EMolePhysicsState::Retracting:
	{
		const float Alpha = FMath::Clamp(StateElapsedTime / FMath::Max(0.01f, RetractDuration), 0.0f, 1.0f);
		const float EasedHeight = FMath::Lerp(CurrentHeightAlpha, 0.0f, FMath::InterpEaseIn(0.0f, 1.0f, Alpha, 2.0f));

		ApplyHeightAndSquash(EasedHeight, 0.0f);

		if (Alpha >= 1.0f)
		{
			ResetToHidden();
		}
		break;
	}

	case EMolePhysicsState::Hidden:
	default:
		SetActorTickEnabled(false);
		break;
	}
}

void AMoleBase::SetState(EMolePhysicsState NewState)
{
	if (CurrentState != NewState)
	{
		CurrentState = NewState;
		StateElapsedTime = 0.0f;
		OnMoleStateChanged.Broadcast(NewState);
	}
}

void AMoleBase::ApplyHeightAndSquash(float HeightAlpha, float SquashAlpha)
{
	const float ZOffset = HeightAlpha * PopUpHeight;
	const FVector VerticalDelta(0.0f, 0.0f, ZOffset);

	// Volume-preserving squash & stretch (compresses Z, expands X and Y)
	const float ZScaleFactor = 1.0f - (SquashAlpha * MaxSquashAmount);
	const float XYScaleFactor = 1.0f + (SquashAlpha * MaxSquashAmount * 0.5f);

	MoleMesh->SetRelativeLocation(InitialRelativeMeshOffset + VerticalDelta);
	MoleMesh->SetRelativeScale3D(FVector(
		BaseMeshScale.X * XYScaleFactor,
		BaseMeshScale.Y * XYScaleFactor,
		BaseMeshScale.Z * ZScaleFactor
	));

	HitCollider->SetRelativeLocation(InitialRelativeColliderOffset + VerticalDelta);
}

