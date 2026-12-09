// Fill out your copyright notice in the Description page of Project Settings.

#include "HammerHitComponent.h"
#include "Components/SceneComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/PlayerController.h"
#include "HammerVRFeedbackComponent.h"
#include "Kismet/GameplayStatics.h"

UHammerHitComponent::UHammerHitComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PostPhysics;
}

void UHammerHitComponent::BeginPlay()
{
	Super::BeginPlay();

	// Auto-detect HammerHeadPoint by name if SetHammerHeadComponent wasn't called yet
	if (!HammerHeadComponent && GetOwner())
	{
		if (!HammerHeadComponentName.IsNone())
		{
			TInlineComponentArray<USceneComponent*> SceneComponents;
			GetOwner()->GetComponents(SceneComponents);
			for (USceneComponent* Comp : SceneComponents)
			{
				if (Comp && Comp->GetFName() == HammerHeadComponentName)
				{
					HammerHeadComponent = Comp;
					break;
				}
			}
		}

		if (!HammerHeadComponent)
		{
			HammerHeadComponent = GetOwner()->GetRootComponent();
		}
	}

	bWasHeldLastFrame = IsCurrentlyHeld();
	ResetTracking();
}

void UHammerHitComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	StopBuiltInHaptics();
	Super::EndPlay(EndPlayReason);
}

void UHammerHitComponent::SetHammerHeadComponent(USceneComponent* InHammerHead)
{
	if (!InHammerHead)
	{
		UE_LOG(LogTemp, Warning, TEXT("UHammerHitComponent::SetHammerHeadComponent called with null on '%s'; keeping existing tracked component."), *GetNameSafe(GetOwner()));
		return;
	}

	HammerHeadComponent = InHammerHead;
	bWasHeldLastFrame = IsCurrentlyHeld();
	ResetTracking();
}

void UHammerHitComponent::ResetTracking()
{
	bHasPreviousPosition = false;
	SmoothedVelocity = FVector::ZeroVector;
	VelocityHistory.Reset();
	HistoryWriteIndex = 0;
}

bool UHammerHitComponent::IsCurrentlyHeld() const
{
	const AActor* Owner = GetOwner();
	if (!Owner || !Owner->GetRootComponent())
	{
		return false;
	}

	return Owner->GetRootComponent()->GetAttachParent() != nullptr;
}

bool UHammerHitComponent::IsHeldByLeftHand() const
{
	const AActor* Owner = GetOwner();
	if (!Owner || !Owner->GetRootComponent())
	{
		return false;
	}

	for (const USceneComponent* Parent = Owner->GetRootComponent()->GetAttachParent(); Parent != nullptr; Parent = Parent->GetAttachParent())
	{
		const FString ParentName = Parent->GetName();
		if (ParentName.Contains(TEXT("Left"), ESearchCase::IgnoreCase))
		{
			return true;
		}
		if (ParentName.Contains(TEXT("Right"), ESearchCase::IgnoreCase))
		{
			return false;
		}
	}

	return false;
}

void UHammerHitComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	UpdateBuiltInHaptics(DeltaTime);

	if (!HammerHeadComponent || DeltaTime <= KINDA_SMALL_NUMBER)
	{
		return;
	}

	const bool bCurrentlyHeld = IsCurrentlyHeld();
	if (bCurrentlyHeld != bWasHeldLastFrame)
	{
		bWasHeldLastFrame = bCurrentlyHeld;
		ResetTracking();
	}

	if (bRequireHeldToHit && !bCurrentlyHeld)
	{
		ResetTracking();
		return;
	}

	const FVector CurrentLocation = HammerHeadComponent->GetComponentLocation();

	if (!bHasPreviousPosition)
	{
		PreviousHeadLocation = CurrentLocation;
		bHasPreviousPosition = true;
		return;
	}

	// Guard against grab-snap or teleport spikes causing false high-speed strikes
	if (TeleportResetDistance > 0.0f && FVector::DistSquared(PreviousHeadLocation, CurrentLocation) > FMath::Square(TeleportResetDistance))
	{
		ResetTracking();
		PreviousHeadLocation = CurrentLocation;
		bHasPreviousPosition = true;
		return;
	}

	UpdateVelocity(CurrentLocation, DeltaTime);

	const float CurrentSpeed = SmoothedVelocity.Size();
	if (CurrentSpeed >= MinHitSpeed)
	{
		PerformHitSweep(PreviousHeadLocation, CurrentLocation);
	}
	else if (bDrawDebugSweep && GetWorld())
	{
		DrawDebugSphere(GetWorld(), CurrentLocation, SweepRadius, 12, FColor::Silver, false, 0.0f);
	}

	PreviousHeadLocation = CurrentLocation;
}

void UHammerHitComponent::UpdateVelocity(const FVector& CurrentLocation, float DeltaTime)
{
	const FVector InstantVelocity = (CurrentLocation - PreviousHeadLocation) / DeltaTime;
	const int32 MaxSamples = FMath::Max(1, VelocitySmoothingFrames);

	if (VelocityHistory.Num() < MaxSamples)
	{
		VelocityHistory.Add(InstantVelocity);
	}
	else
	{
		VelocityHistory[HistoryWriteIndex % MaxSamples] = InstantVelocity;
	}
	HistoryWriteIndex++;

	FVector Sum = FVector::ZeroVector;
	for (const FVector& Sample : VelocityHistory)
	{
		Sum += Sample;
	}
	SmoothedVelocity = Sum / static_cast<float>(VelocityHistory.Num());
}

void UHammerHitComponent::PerformHitSweep(const FVector& StartLocation, const FVector& EndLocation)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	FCollisionObjectQueryParams ObjectQueryParams;
	ObjectQueryParams.AddObjectTypesToQuery(ECC_Mole);
	ObjectQueryParams.AddObjectTypesToQuery(ECC_Decoy);

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(HammerHitSweep), false, GetOwner());

	TArray<FHitResult> HitResults;
	const bool bHit = World->SweepMultiByObjectType(
		HitResults,
		StartLocation,
		EndLocation,
		FQuat::Identity,
		ObjectQueryParams,
		FCollisionShape::MakeSphere(SweepRadius),
		QueryParams
	);

	if (bDrawDebugSweep)
	{
		const FColor TraceColor = bHit ? FColor::Green : FColor::Yellow;
		DrawDebugLine(World, StartLocation, EndLocation, TraceColor, false, 0.25f, 0, 1.5f);
		DrawDebugSphere(World, EndLocation, SweepRadius, 12, TraceColor, false, 0.25f);
	}

	if (!bHit)
	{
		return;
	}

	const double Now = World->GetTimeSeconds();
	PruneExpiredCooldowns(Now);

	const FVector StrikeDir = SmoothedVelocity.GetSafeNormal();
	const float RawSpeed = SmoothedVelocity.Size();

	for (const FHitResult& Hit : HitResults)
	{
		AActor* HitActor = Hit.GetActor();
		if (!HitActor)
		{
			continue;
		}

		// Anti-cheese: skip if this actor was just hit within the cooldown window
		if (const double* LastHitTime = RecentHitTimestamps.Find(HitActor))
		{
			if ((Now - *LastHitTime) < PerActorHitCooldown)
			{
				continue;
			}
		}

		// Check alignment against the mole's Up vector (1.0 = straight down onto head, 0.0 = sideways graze)
		const FVector TargetUp = HitActor->GetActorUpVector();
		const float AngleAlignment = FMath::Clamp(FVector::DotProduct(-StrikeDir, TargetUp), 0.0f, 1.0f);

		// Effective speed along the strike-to-target axis
		const float SpeedRatio = FMath::Clamp((RawSpeed - MinHitSpeed) / FMath::Max(1.0f, MaxReferenceSpeed - MinHitSpeed), 0.0f, 1.5f);
		const float HitStrength = SpeedRatio * FMath::Lerp(0.4f, 1.0f, AngleAlignment);

		RecentHitTimestamps.Add(HitActor, Now);

		FHitData Data;
		Data.HitStrength = HitStrength;
		Data.ImpactSpeed = RawSpeed;
		Data.AngleAlignment = AngleAlignment;
		Data.Quality = ClassifyHit(HitStrength, AngleAlignment);
		Data.ImpactLocation = Hit.ImpactPoint.IsNearlyZero() ? EndLocation : FVector(Hit.ImpactPoint);
		Data.ImpactNormal = Hit.ImpactNormal;
		Data.StrikeDirection = StrikeDir;
		Data.HitActor = HitActor;

		if (bDrawDebugSweep)
		{
			DrawDebugDirectionalArrow(World, Data.ImpactLocation, Data.ImpactLocation + (StrikeDir * 25.0f), 8.0f, FColor::Red, false, 1.0f, 0, 2.0f);
		}

		// Notify target directly if it implements IWhackableInterface
		if (HitActor->GetClass()->ImplementsInterface(UWhackableInterface::StaticClass()))
		{
			IWhackableInterface::Execute_OnWhacked(HitActor, Data);
		}

		// Trigger built-in VR controller vibration if no dedicated UHammerVRFeedbackComponent is already attached
		TriggerBuiltInHaptics(HitStrength);

		// Broadcast to Gameplay / Audio / VFX Blueprints
		OnHammerHit.Broadcast(Data);
	}
}

void UHammerHitComponent::TriggerBuiltInHaptics(float HitStrength)
{
	if (!bEnableBuiltInHaptics || !IsCurrentlyHeld())
	{
		return;
	}

	const AActor* Owner = GetOwner();
	if (Owner && Owner->FindComponentByClass<UHammerVRFeedbackComponent>() != nullptr)
	{
		// Let the dedicated feedback component handle haptics if present
		return;
	}

	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!PC)
	{
		return;
	}

	const EControllerHand Hand = IsHeldByLeftHand() ? EControllerHand::Left : EControllerHand::Right;
	if (bBuiltInHapticActive && (StoredHapticPC.Get() != PC || StoredHapticHand != Hand))
	{
		StopBuiltInHaptics();
	}

	const float ScaledAmplitude = FMath::Clamp(HapticAmplitude * FMath::Clamp(HitStrength, 0.4f, 1.25f), 0.0f, 1.0f);
	PC->SetHapticsByValue(HapticFrequency, ScaledAmplitude, Hand);

	StoredHapticPC = PC;
	StoredHapticHand = Hand;
	bBuiltInHapticActive = true;
	BuiltInHapticTimer = 0.0f;
}

void UHammerHitComponent::UpdateBuiltInHaptics(float DeltaTime)
{
	if (!bBuiltInHapticActive)
	{
		return;
	}

	BuiltInHapticTimer += DeltaTime;
	if (BuiltInHapticTimer >= FMath::Max(0.01f, HapticDuration))
	{
		StopBuiltInHaptics();
	}
}

void UHammerHitComponent::StopBuiltInHaptics()
{
	if (bBuiltInHapticActive)
	{
		if (APlayerController* PC = StoredHapticPC.Get())
		{
			PC->SetHapticsByValue(0.0f, 0.0f, StoredHapticHand);
		}
		bBuiltInHapticActive = false;
		StoredHapticPC = nullptr;
		BuiltInHapticTimer = 0.0f;
	}
}

EHitQuality UHammerHitComponent::ClassifyHit(float HitStrength, float AngleAlignment) const
{
	if (HitStrength >= 0.85f && AngleAlignment >= 0.7f)
	{
		return EHitQuality::Critical;
	}
	if (HitStrength >= 0.35f)
	{
		return EHitQuality::Solid;
	}
	return EHitQuality::Glancing;
}

void UHammerHitComponent::PruneExpiredCooldowns(double CurrentTime)
{
	for (auto It = RecentHitTimestamps.CreateIterator(); It; ++It)
	{
		if (!It.Key().IsValid() || (CurrentTime - It.Value()) >= PerActorHitCooldown)
		{
			It.RemoveCurrent();
		}
	}
}
