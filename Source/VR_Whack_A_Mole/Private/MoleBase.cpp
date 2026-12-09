// Fill out your copyright notice in the Description page of Project Settings.

#include "MoleBase.h"
#include "CoinActor.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundAttenuation.h"
#include "UObject/ConstructorHelpers.h"

AMoleBase::AMoleBase()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false; // Zero tick cost while idle/hidden

	HoleAnchorRoot = CreateDefaultSubobject<USceneComponent>(TEXT("HoleAnchorRoot"));
	HoleAnchorRoot->SetMobility(EComponentMobility::Movable);
	SetRootComponent(HoleAnchorRoot);

	HitCollider = CreateDefaultSubobject<USphereComponent>(TEXT("HitCollider"));
	HitCollider->SetupAttachment(HoleAnchorRoot);
	HitCollider->SetMobility(EComponentMobility::Movable);
	HitCollider->SetRelativeLocation(FVector(0.0f, 0.0f, 14.0f));
	HitCollider->SetSphereRadius(14.0f);
	HitCollider->SetCollisionObjectType(ECC_Mole);
	HitCollider->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	HitCollider->SetCollisionResponseToAllChannels(ECR_Ignore);
	HitCollider->SetCollisionResponseToChannel(ECC_Hammer, ECR_Overlap);

	MoleMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MoleMesh"));
	MoleMesh->SetupAttachment(HoleAnchorRoot);
	MoleMesh->SetMobility(EComponentMobility::Movable);
	MoleMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision); // Simple sphere collider handles all queries

	// Sensible asset defaults so MoleBase & BP_Mole work out of the box with mesh, 3D audio, and coin drops
	static ConstructorHelpers::FObjectFinder<UStaticMesh> DefaultMoleMesh(TEXT("/Game/Fab/Moles_and_Hammers/Mole_01.Mole_01"));
	if (DefaultMoleMesh.Succeeded())
	{
		MoleMesh->SetStaticMesh(DefaultMoleMesh.Object);
	}

	static ConstructorHelpers::FObjectFinder<USoundBase> DefaultPopSound(TEXT("/Game/Audio/MoleSound.MoleSound"));
	if (DefaultPopSound.Succeeded())
	{
		PopUpSound = DefaultPopSound.Object;
	}

	static ConstructorHelpers::FObjectFinder<USoundBase> DefaultWhackSound(TEXT("/Game/Audio/HammerBonkSound.HammerBonkSound"));
	if (DefaultWhackSound.Succeeded())
	{
		WhackedSound = DefaultWhackSound.Object;
	}

	static ConstructorHelpers::FObjectFinder<USoundAttenuation> DefaultAtten(TEXT("/Game/Audio/MoleSoundAttenuation.MoleSoundAttenuation"));
	if (DefaultAtten.Succeeded())
	{
		SoundAttenuation = DefaultAtten.Object;
	}

	CoinActorClass = ACoinActor::StaticClass();
}

void AMoleBase::BeginPlay()
{
	Super::BeginPlay();

	// Clone SoundAttenuation with SPATIALIZATION_Default (Panning) so Windows VR headset virtual audio
	// devices (e.g. Oculus Virtual Audio Device) never mute Binaural/HRTF streams.
	if (SoundAttenuation)
	{
		RuntimeSoundAttenuation = NewObject<USoundAttenuation>(this);
		RuntimeSoundAttenuation->Attenuation = SoundAttenuation->Attenuation;
		RuntimeSoundAttenuation->Attenuation.SpatializationAlgorithm = SPATIALIZATION_Default;
	}

	EnsureInitialOffsetsCaptured();

	// Only reset if another actor (e.g., AMoleSpawner with 0 start delay) hasn't already popped us up
	if (CurrentState == EMolePhysicsState::Hidden)
	{
		ResetToHidden();
	}
}

void AMoleBase::EnsureInitialOffsetsCaptured()
{
	if (bHasCapturedInitialOffsets)
	{
		return;
	}

	if (MoleMesh)
	{
		InitialRelativeMeshOffset = MoleMesh->GetRelativeLocation();
		BaseMeshScale = MoleMesh->GetRelativeScale3D();
		if (BaseMeshScale.IsNearlyZero())
		{
			BaseMeshScale = FVector::OneVector;
		}
	}

	if (HitCollider)
	{
		InitialRelativeColliderOffset = HitCollider->GetRelativeLocation();
	}

	bHasCapturedInitialOffsets = true;
}

void AMoleBase::PopUp(float OverrideStayDuration)
{
	EnsureInitialOffsetsCaptured();

	if (CurrentState != EMolePhysicsState::Hidden)
	{
		return;
	}

	ActiveStayDuration = (OverrideStayDuration > 0.0f) ? OverrideStayDuration : DefaultStayDuration;
	CurrentHeightAlpha = 0.0f;
	CurrentExtraOffset = FVector::ZeroVector;
	TransitionStartExtraOffset = FVector::ZeroVector;

	if (MoleMesh)
	{
		MoleMesh->SetVisibility(true, true);
	}

	if (HitCollider)
	{
		HitCollider->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	}

	ApplyHeightAndSquash(0.0f, 0.0f);
	SetActorTickEnabled(true);
	SetState(EMolePhysicsState::PoppingUp);

	PlayMoleSound(PopUpSound.Get());
}

void AMoleBase::Retract()
{
	EnsureInitialOffsetsCaptured();

	if (CurrentState == EMolePhysicsState::Hidden || CurrentState == EMolePhysicsState::Retracting)
	{
		return;
	}

	RetractStartHeightAlpha = CurrentHeightAlpha;
	TransitionStartExtraOffset = CurrentExtraOffset;
	if (HitCollider)
	{
		HitCollider->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	SetActorTickEnabled(true);
	SetState(EMolePhysicsState::Retracting);

	PlayMoleSound(RetractSound.Get());
}

void AMoleBase::ResetToHidden()
{
	EnsureInitialOffsetsCaptured();

	CurrentHeightAlpha = 0.0f;
	RetractStartHeightAlpha = 0.0f;
	LastHitStrength = 0.0f;
	CurrentExtraOffset = FVector::ZeroVector;
	TransitionStartExtraOffset = FVector::ZeroVector;

	if (HitCollider)
	{
		HitCollider->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	ApplyHeightAndSquash(0.0f, 0.0f);

	if (bHideMeshWhenHidden && MoleMesh)
	{
		MoleMesh->SetVisibility(false, true);
	}

	SetState(EMolePhysicsState::Hidden);
	SetActorTickEnabled(false); // Stop ticking completely when hidden
}

void AMoleBase::OnWhacked_Implementation(const FHitData& HitData)
{
	// Ignore hits when hidden or already stunned/retracting
	if (!IsUp())
	{
		return;
	}

	LastHitStrength = FMath::Clamp(HitData.HitStrength, 0.1f, 1.5f);
	ReactionStartHeightAlpha = CurrentHeightAlpha;
	TransitionStartExtraOffset = CurrentExtraOffset;

	// Disable collider immediately so follow-through frames cannot double-score
	if (HitCollider)
	{
		HitCollider->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}

	SetActorTickEnabled(true);
	SetState(EMolePhysicsState::Stunned);

	PlayMoleSound(WhackedSound.Get());
	SpawnRewardCoin(HitData);

	OnMoleWhacked.Broadcast(this, HitData);
	BP_OnWhackedFeedback(HitData);
}

void AMoleBase::SpawnRewardCoin(const FHitData& HitData)
{
	UWorld* World = GetWorld();
	if (!World || !CoinActorClass)
	{
		return;
	}

	const FVector HeadTop = HitCollider
		? (HitCollider->GetComponentLocation() + FVector(0.0f, 0.0f, HitCollider->GetScaledSphereRadius()))
		: (MoleMesh ? MoleMesh->GetComponentLocation() : GetActorLocation());
	const FTransform SpawnTransform(FRotator(0.0f, GetActorRotation().Yaw, 0.0f), HeadTop + CoinSpawnOffset);

	AActor* SpawnedCoin = World->SpawnActorDeferred<AActor>(
		CoinActorClass,
		SpawnTransform,
		this,
		nullptr,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn
	);
	if (!SpawnedCoin)
	{
		return;
	}

	if (ACoinActor* CoinActor = Cast<ACoinActor>(SpawnedCoin))
	{
		CoinActor->ScoreValue = CoinValue + ((HitData.Quality == EHitQuality::Critical) ? CriticalHitBonus : 0);
	}

	SpawnedCoin->FinishSpawning(SpawnTransform);
}

void AMoleBase::DebugWhack()
{
	if (!IsUp())
	{
		return;
	}

	FHitData Data;
	Data.HitStrength = 1.0f;
	Data.ImpactSpeed = 400.0f;
	Data.AngleAlignment = 1.0f;
	Data.Quality = EHitQuality::Solid;
	Data.ImpactLocation = HitCollider ? HitCollider->GetComponentLocation() : GetActorLocation();
	Data.ImpactNormal = FVector::UpVector;
	Data.StrikeDirection = FVector::DownVector;
	Data.HitActor = this;

	IWhackableInterface::Execute_OnWhacked(this, Data);
}

void AMoleBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	StateElapsedTime += DeltaTime;

	switch (CurrentState)
	{
	case EMolePhysicsState::PoppingUp:
	{
		const float RawAlpha = FMath::Clamp(StateElapsedTime / FMath::Max(0.01f, PopUpDuration), 0.0f, 1.0f);
		// Smooth sinusoidal ease-in-out so the mole accelerates gently from the hole and settles softly at full height
		CurrentHeightAlpha = FMath::InterpSinInOut(0.0f, 1.0f, RawAlpha);

		ApplyHeightAndSquash(CurrentHeightAlpha, 0.0f);

		if (RawAlpha >= 1.0f)
		{
			CurrentHeightAlpha = 1.0f;
			ApplyHeightAndSquash(1.0f, 0.0f);
			SetState(EMolePhysicsState::Active);
		}
		break;
	}

	case EMolePhysicsState::Active:
	{
		// Subtle idle wiggle & breathing bob with smooth fade-in and fade-out
		if (IdleWiggleAmplitude > 0.0f || IdleBobAmplitude > 0.0f)
		{
			const float FadeIn = FMath::Clamp(StateElapsedTime / 0.15f, 0.0f, 1.0f);
			const float FadeOut = FMath::Clamp((ActiveStayDuration - StateElapsedTime) / 0.15f, 0.0f, 1.0f);
			const float WiggleBlend = FMath::Min(FadeIn, FadeOut);
			const float SwayX = FMath::Sin(StateElapsedTime * IdleWiggleSpeed * 2.0f * UE_PI) * IdleWiggleAmplitude * WiggleBlend;
			const float BobZ = FMath::Sin(StateElapsedTime * IdleWiggleSpeed * UE_PI) * IdleBobAmplitude * WiggleBlend;
			ApplyHeightAndSquash(1.0f, 0.0f, FVector(SwayX, 0.0f, BobZ));
		}

		if (StateElapsedTime >= ActiveStayDuration)
		{
			Retract();
			OnMoleMissed.Broadcast(this);
		}
		break;
	}

	case EMolePhysicsState::Stunned:
	{
		const float Alpha = FMath::Clamp(StateElapsedTime / FMath::Max(0.01f, HitReactionDuration), 0.0f, 1.0f);
		// Squash peaks smoothly (sine wave) while mole glides partway down into the hole
		const float SquashCurve = FMath::Sin(Alpha * UE_PI) * FMath::Clamp(LastHitStrength, 0.3f, 1.0f);
		CurrentHeightAlpha = FMath::Lerp(ReactionStartHeightAlpha, 0.35f, FMath::InterpSinInOut(0.0f, 1.0f, Alpha));
		const FVector DampedOffset = FMath::Lerp(TransitionStartExtraOffset, FVector::ZeroVector, FMath::InterpSinInOut(0.0f, 1.0f, Alpha));

		ApplyHeightAndSquash(CurrentHeightAlpha, SquashCurve, DampedOffset);

		if (Alpha >= 1.0f)
		{
			RetractStartHeightAlpha = CurrentHeightAlpha;
			TransitionStartExtraOffset = CurrentExtraOffset;
			SetState(EMolePhysicsState::Retracting);
		}
		break;
	}

	case EMolePhysicsState::Retracting:
	{
		const float Alpha = FMath::Clamp(StateElapsedTime / FMath::Max(0.01f, RetractDuration), 0.0f, 1.0f);
		// Smooth sinusoidal ease-in-out so the mole starts descending gently and slows down smoothly at the bottom
		const float SmoothAlpha = FMath::InterpSinInOut(0.0f, 1.0f, Alpha);
		CurrentHeightAlpha = FMath::Lerp(RetractStartHeightAlpha, 0.0f, SmoothAlpha);
		const FVector DampedOffset = FMath::Lerp(TransitionStartExtraOffset, FVector::ZeroVector, SmoothAlpha);

		ApplyHeightAndSquash(CurrentHeightAlpha, 0.0f, DampedOffset);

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

void AMoleBase::ApplyHeightAndSquash(float HeightAlpha, float SquashAlpha, const FVector& ExtraOffset)
{
	CurrentExtraOffset = ExtraOffset;

	const float ZOffset = bPlacedAtPoppedUpHeight
		? ((HeightAlpha - 1.0f) * PopUpHeight)
		: (HeightAlpha * PopUpHeight);
	const FVector VerticalDelta(ExtraOffset.X, ExtraOffset.Y, ZOffset + ExtraOffset.Z);

	// Volume-preserving squash & stretch (compresses Z, expands X and Y)
	const float ZScaleFactor = 1.0f - (SquashAlpha * MaxSquashAmount);
	const float XYScaleFactor = 1.0f + (SquashAlpha * MaxSquashAmount * 0.5f);

	if (MoleMesh)
	{
		MoleMesh->SetRelativeLocation(InitialRelativeMeshOffset + VerticalDelta);
		MoleMesh->SetRelativeScale3D(FVector(
			BaseMeshScale.X * XYScaleFactor,
			BaseMeshScale.Y * XYScaleFactor,
			BaseMeshScale.Z * ZScaleFactor
		));
	}

	if (HitCollider)
	{
		HitCollider->SetRelativeLocation(InitialRelativeColliderOffset + VerticalDelta);
	}
}

void AMoleBase::PlayMoleSound(USoundBase* Sound) const
{
	if (Sound)
	{
		USoundAttenuation* ActiveAttenuation = RuntimeSoundAttenuation ? RuntimeSoundAttenuation.Get() : SoundAttenuation.Get();
		UGameplayStatics::PlaySoundAtLocation(this, Sound, GetActorLocation(), 1.0f, 1.0f, 0.0f, ActiveAttenuation);
	}
}
