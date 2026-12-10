// Fill out your copyright notice in the Description page of Project Settings.

#include "MoleBase.h"
#include "CoinActor.h"
#include "ScoreSubsystem.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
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

	static ConstructorHelpers::FObjectFinder<UStaticMesh> DefaultDecoyMeshFinder(TEXT("/Game/Fab/Moles_and_Hammers/Mole_20.Mole_20"));
	if (DefaultDecoyMeshFinder.Succeeded())
	{
		DecoyMesh = DefaultDecoyMeshFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> DefaultAtlasMat(TEXT("/Game/Fab/Moles_and_Hammers/moleAtlas_Mat.moleAtlas_Mat"));
	if (DefaultAtlasMat.Succeeded())
	{
		DefaultMoleMaterial = DefaultAtlasMat.Object;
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
		DefaultMoleStaticMesh = MoleMesh->GetStaticMesh();
		if (UMaterialInterface* Slot0Mat = MoleMesh->GetMaterial(0))
		{
			DefaultMoleMaterial = Slot0Mat;
		}
		InitialRelativeMeshOffset = MoleMesh->GetRelativeLocation();
		InitialRelativeMeshRotation = MoleMesh->GetRelativeRotation();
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

void AMoleBase::PopUp(float OverrideStayDuration, bool bAsDecoy)
{
	EnsureInitialOffsetsCaptured();

	if (CurrentState != EMolePhysicsState::Hidden)
	{
		return;
	}

	ApplyTargetType(bAsDecoy);

	ActiveStayDuration = (OverrideStayDuration > 0.0f) ? OverrideStayDuration : DefaultStayDuration;
	CurrentHeightAlpha = 0.0f;
	CurrentExtraOffset = FVector::ZeroVector;
	TransitionStartExtraOffset = FVector::ZeroVector;
	CurrentExtraRotation = FRotator::ZeroRotator;
	TransitionStartExtraRotation = FRotator::ZeroRotator;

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

	// Natural pitch variation on normal moles; subtly lower sneaky pitch when a decoy pops up
	const float PopPitch = bIsDecoyActive
		? FMath::FRandRange(0.77f, 0.84f)
		: FMath::FRandRange(0.93f, 1.09f);
	PlayMoleSound(PopUpSound.Get(), 1.0f, PopPitch);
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
	TransitionStartExtraRotation = CurrentExtraRotation;
	if (HitCollider)
	{
		HitCollider->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	SetActorTickEnabled(true);
	SetState(EMolePhysicsState::Retracting);

	if (RetractSound)
	{
		PlayMoleSound(RetractSound.Get(), 1.0f, FMath::FRandRange(0.95f, 1.05f));
	}
	else if (bPlaySoftEscapeCue && PopUpSound)
	{
		// Subtle lower-pitched downward slip cue when an unwhacked mole escapes back underground
		PlayMoleSound(PopUpSound.Get(), 0.45f, FMath::FRandRange(0.70f, 0.76f));
	}
}

void AMoleBase::ResetToHidden()
{
	EnsureInitialOffsetsCaptured();

	if (bIsDecoyActive)
	{
		ApplyTargetType(false);
	}

	CurrentHeightAlpha = 0.0f;
	RetractStartHeightAlpha = 0.0f;
	LastHitStrength = 0.0f;
	CurrentExtraOffset = FVector::ZeroVector;
	TransitionStartExtraOffset = FVector::ZeroVector;
	CurrentExtraRotation = FRotator::ZeroRotator;
	TransitionStartExtraRotation = FRotator::ZeroRotator;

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

	FHitData Hit = HitData;
	Hit.bIsDecoy = bIsDecoyActive;

	LastHitStrength = FMath::Clamp(Hit.HitStrength, 0.1f, 1.5f);
	HitWobbleSign = FMath::RandBool() ? 1.0f : -1.0f;
	ReactionStartHeightAlpha = CurrentHeightAlpha;
	TransitionStartExtraOffset = CurrentExtraOffset;
	TransitionStartExtraRotation = CurrentExtraRotation;

	// Disable collider immediately so follow-through frames cannot double-score
	if (HitCollider)
	{
		HitCollider->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}

	SetActorTickEnabled(true);
	SetState(EMolePhysicsState::Stunned);

	if (bIsDecoyActive)
	{
		if (DecoyWhackedSound)
		{
			PlayMoleSound(DecoyWhackedSound.Get(), 1.15f, FMath::FRandRange(0.95f, 1.05f));
		}
		else
		{
			// Distinct low penalty thud + downward buzzer tone so VR players immediately hear a decoy penalty
			PlayMoleSound(WhackedSound.Get(), 1.20f, 0.58f);
			PlayMoleSound(PopUpSound.Get(), 0.55f, 0.52f);
		}
		ApplyDecoyPenalty(); // Deducts points (red flash on wrist scoreboard) and resets combo streak; no coin drop
	}
	else
	{
		// Advance active combo streak before spawning reward coin(s) so rising musical coin chimes know the streak
		if (UWorld* World = GetWorld())
		{
			if (UScoreSubsystem* ScoreSubsystem = World->GetSubsystem<UScoreSubsystem>())
			{
				ScoreSubsystem->IncrementCombo();
			}
		}

		// Velocity-sensitive bonk audio: light taps sound higher/lighter, critical fast swings hit louder and deeper
		float BonkVolume = FMath::Lerp(0.85f, 1.20f, FMath::Clamp(Hit.HitStrength, 0.0f, 1.0f));
		float BonkPitch = FMath::Lerp(1.08f, 0.94f, FMath::Clamp(Hit.HitStrength, 0.0f, 1.0f)) + FMath::FRandRange(-0.03f, 0.03f);
		if (Hit.Quality == EHitQuality::Critical)
		{
			BonkVolume = 1.25f;
			BonkPitch = FMath::FRandRange(0.87f, 0.92f);
		}
		PlayMoleSound(WhackedSound.Get(), BonkVolume, BonkPitch);

		SpawnRewardCoin(Hit);
	}

	OnMoleWhacked.Broadcast(this, Hit);
	BP_OnWhackedFeedback(Hit);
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
	const FVector BaseSpawnPos = HeadTop + CoinSpawnOffset;
	const FRotator BaseSpawnRot(0.0f, GetActorRotation().Yaw, 0.0f);

	const int32 TotalReward = CoinValue + ((HitData.Quality == EHitQuality::Critical) ? CriticalHitBonus : 0);
	const bool bBurstTwoCoins = (HitData.Quality == EHitQuality::Critical && TotalReward >= 2);
	const int32 NumCoins = bBurstTwoCoins ? 2 : 1;
	const FVector RightDir = GetActorRightVector();

	for (int32 CoinIdx = 0; CoinIdx < NumCoins; ++CoinIdx)
	{
		const float SideSign = (CoinIdx == 0) ? -1.0f : 1.0f;
		const FVector SpawnPos = bBurstTwoCoins ? (BaseSpawnPos + RightDir * (SideSign * 6.0f)) : BaseSpawnPos;
		const FTransform SpawnTransform(BaseSpawnRot, SpawnPos);

		AActor* SpawnedCoin = World->SpawnActorDeferred<AActor>(
			CoinActorClass,
			SpawnTransform,
			this,
			nullptr,
			ESpawnActorCollisionHandlingMethod::AlwaysSpawn
		);
		if (!SpawnedCoin)
		{
			continue;
		}

		if (ACoinActor* CoinActor = Cast<ACoinActor>(SpawnedCoin))
		{
			if (bBurstTwoCoins)
			{
				const int32 FirstHalf = TotalReward / 2;
				CoinActor->ScoreValue = (CoinIdx == 0) ? FirstHalf : (TotalReward - FirstHalf);
				CoinActor->FountainDriftOffset = RightDir * (SideSign * 22.0f);
				CoinActor->CustomFloatHeight = (CoinIdx == 0) ? 82.0f : 96.0f;
				CoinActor->ChimeDelay = (CoinIdx == 0) ? 0.02f : 0.11f;
				CoinActor->ExtraPitchOffset = (CoinIdx == 0) ? 0.0f : 0.14f;
			}
			else
			{
				CoinActor->ScoreValue = TotalReward;
			}
		}

		SpawnedCoin->FinishSpawning(SpawnTransform);
	}
}

void AMoleBase::DebugWhack(bool bForceCritical)
{
	if (!IsUp())
	{
		return;
	}

	FHitData Data;
	Data.HitStrength = bForceCritical ? 1.25f : 1.0f;
	Data.ImpactSpeed = bForceCritical ? 650.0f : 400.0f;
	Data.AngleAlignment = 1.0f;
	Data.Quality = bForceCritical ? EHitQuality::Critical : EHitQuality::Solid;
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
		// Subtle idle wiggle, curious head-peek yaw & breathing bob with smooth fade-in and fade-out
		if (IdleWiggleAmplitude > 0.0f || IdleBobAmplitude > 0.0f || IdleLookYawAmplitude > 0.0f)
		{
			const float FadeIn = FMath::Clamp(StateElapsedTime / 0.18f, 0.0f, 1.0f);
			const float FadeOut = FMath::Clamp((ActiveStayDuration - StateElapsedTime) / 0.18f, 0.0f, 1.0f);
			const float WiggleBlend = FMath::Min(FadeIn, FadeOut);
			const float SwayX = FMath::Sin(StateElapsedTime * IdleWiggleSpeed * 2.0f * UE_PI) * IdleWiggleAmplitude * WiggleBlend;
			const float BobZ = FMath::Sin(StateElapsedTime * IdleWiggleSpeed * UE_PI) * IdleBobAmplitude * WiggleBlend;
			const float PeekYaw = FMath::Sin(StateElapsedTime * IdleWiggleSpeed * 0.65f * UE_PI) * IdleLookYawAmplitude * WiggleBlend;
			ApplyHeightAndSquash(1.0f, 0.0f, FVector(SwayX, 0.0f, BobZ), FRotator(0.0f, PeekYaw, 0.0f));
		}

		if (StateElapsedTime >= ActiveStayDuration)
		{
			const bool bWasDecoy = bIsDecoyActive;
			Retract();
			if (!bWasDecoy)
			{
				OnMoleMissed.Broadcast(this);
			}
		}
		break;
	}

	case EMolePhysicsState::Stunned:
	{
		const float Alpha = FMath::Clamp(StateElapsedTime / FMath::Max(0.01f, HitReactionDuration), 0.0f, 1.0f);
		const float SmoothAlpha = FMath::InterpSinInOut(0.0f, 1.0f, Alpha);
		const float ClampedStrength = FMath::Clamp(LastHitStrength, 0.35f, 1.25f);

		// Squash peaks smoothly (sine wave) while mole glides partway down into the hole
		const float SquashCurve = FMath::Sin(Alpha * UE_PI) * FMath::Clamp(LastHitStrength, 0.3f, 1.0f);
		CurrentHeightAlpha = FMath::Lerp(ReactionStartHeightAlpha, 0.35f, SmoothAlpha);
		const FVector DampedOffset = FMath::Lerp(TransitionStartExtraOffset, FVector::ZeroVector, SmoothAlpha);

		// Dazed knockback head-tilt + decaying wobble that settles cleanly back to 0 at Alpha = 1
		const float TiltEnvelope = FMath::Sin(Alpha * UE_PI);
		const float WobbleWave = FMath::Sin(Alpha * 3.0f * UE_PI) * (1.0f - Alpha);
		const FRotator DazedWobble(
			-MaxDazedTiltDegrees * 0.75f * ClampedStrength * TiltEnvelope,
			TransitionStartExtraRotation.Yaw * (1.0f - SmoothAlpha) + (7.0f * HitWobbleSign * WobbleWave),
			MaxDazedTiltDegrees * HitWobbleSign * ClampedStrength * WobbleWave
		);

		ApplyHeightAndSquash(CurrentHeightAlpha, SquashCurve, DampedOffset, DazedWobble);

		if (Alpha >= 1.0f)
		{
			RetractStartHeightAlpha = CurrentHeightAlpha;
			TransitionStartExtraOffset = CurrentExtraOffset;
			TransitionStartExtraRotation = CurrentExtraRotation;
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
		const FRotator DampedRotation = FMath::Lerp(TransitionStartExtraRotation, FRotator::ZeroRotator, SmoothAlpha);

		ApplyHeightAndSquash(CurrentHeightAlpha, 0.0f, DampedOffset, DampedRotation);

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

void AMoleBase::ApplyHeightAndSquash(
	float HeightAlpha,
	float SquashAlpha,
	const FVector& ExtraOffset,
	const FRotator& ExtraRotation
)
{
	CurrentExtraOffset = ExtraOffset;
	CurrentExtraRotation = ExtraRotation;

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
		MoleMesh->SetRelativeRotation((FQuat(InitialRelativeMeshRotation) * FQuat(ExtraRotation)).Rotator());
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

void AMoleBase::PlayMoleSound(USoundBase* Sound, float VolumeMultiplier, float PitchMultiplier) const
{
	if (Sound)
	{
		USoundAttenuation* ActiveAttenuation = RuntimeSoundAttenuation ? RuntimeSoundAttenuation.Get() : SoundAttenuation.Get();
		UGameplayStatics::PlaySoundAtLocation(
			this,
			Sound,
			GetActorLocation(),
			FMath::Max(0.01f, VolumeMultiplier),
			FMath::Clamp(PitchMultiplier, 0.4f, 2.5f),
			0.0f,
			ActiveAttenuation
		);
	}
}

void AMoleBase::ApplyTargetType(bool bDecoy)
{
	bIsDecoyActive = bDecoy;

	if (HitCollider)
	{
		HitCollider->SetCollisionObjectType(bDecoy ? ECC_Decoy : ECC_Mole);
	}

	if (MoleMesh)
	{
		if (bDecoy)
		{
			if (DecoyMesh)
			{
				MoleMesh->SetStaticMesh(DecoyMesh);
			}
			// Use custom DecoyMaterial if provided; otherwise apply moleAtlas_Mat so Fab meshes (e.g. Mole_20)
			// that shipped with WorldGridMaterial still render in full color with zero manual Editor setup.
			if (DecoyMaterial)
			{
				MoleMesh->SetMaterial(0, DecoyMaterial);
			}
			else if (DefaultMoleMaterial)
			{
				MoleMesh->SetMaterial(0, DefaultMoleMaterial);
			}
		}
		else
		{
			if (DefaultMoleStaticMesh)
			{
				MoleMesh->SetStaticMesh(DefaultMoleStaticMesh);
			}
			if (DefaultMoleMaterial)
			{
				MoleMesh->SetMaterial(0, DefaultMoleMaterial);
			}
		}
	}
}

void AMoleBase::ApplyDecoyPenalty()
{
	if (UWorld* World = GetWorld())
	{
		if (UScoreSubsystem* ScoreSubsystem = World->GetSubsystem<UScoreSubsystem>())
		{
			ScoreSubsystem->ResetCombo();
			ScoreSubsystem->AddScore(-DecoyScorePenalty); // Clamps at 0 and flashes scoreboard red when > 0
		}
	}
}
