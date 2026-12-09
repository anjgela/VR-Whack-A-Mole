// HammerVRFeedbackComponent.cpp

#include "HammerVRFeedbackComponent.h"
#include "Components/SceneComponent.h"
#include "GameFramework/Actor.h"
#include "GameFramework/PlayerController.h"
#include "Haptics/HapticFeedbackEffect_Base.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundAttenuation.h"

UHammerVRFeedbackComponent::UHammerVRFeedbackComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

void UHammerVRFeedbackComponent::PlayHitFeedback(APlayerController* PlayerController, bool bIsLeftHand)
{
	TriggerFeedbackInternal(PlayerController, bIsLeftHand, 1.0f);
}

void UHammerVRFeedbackComponent::PlayHitFeedbackAuto(float StrengthScale)
{
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	const bool bIsLeftHand = DetectIsLeftHand();
	TriggerFeedbackInternal(PC, bIsLeftHand, StrengthScale);
}

bool UHammerVRFeedbackComponent::DetectIsLeftHand() const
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

void UHammerVRFeedbackComponent::TriggerFeedbackInternal(APlayerController* PlayerController, bool bIsLeftHand, float StrengthScale)
{
	// Always play hit sound even if PlayerController was not supplied
	if (HammerHitSound && GetOwner())
	{
		UGameplayStatics::PlaySoundAtLocation(
			this,
			HammerHitSound.Get(),
			GetOwner()->GetActorLocation(),
			1.0f,
			1.0f,
			0.0f,
			HitSoundAttenuation.Get()
		);
	}

	if (!PlayerController)
	{
		PlayerController = UGameplayStatics::GetPlayerController(this, 0);
	}

	if (!PlayerController)
	{
		return;
	}

	const float ClampedScale = FMath::Clamp(StrengthScale, 0.25f, 1.5f);
	const EControllerHand Hand = bIsLeftHand ? EControllerHand::Left : EControllerHand::Right;

	if (HitHapticEffect)
	{
		// Stop any in-progress manual buzz before switching to a curve asset
		if (bHapticActive)
		{
			if (APlayerController* OldPC = StoredPC.Get())
			{
				OldPC->SetHapticsByValue(0.0f, 0.0f, StoredHand);
			}
			bHapticActive = false;
			StoredPC = nullptr;
		}

		// Use the assigned haptic effect asset (e.g., GrabHapticEffect)
		PlayerController->PlayHapticEffect(HitHapticEffect.Get(), Hand, ClampedScale, false);
	}
	else
	{
		// If switching hands or controllers mid-buzz, stop the previous hand first so it doesn't stay stuck on
		if (bHapticActive && (StoredPC.Get() != PlayerController || StoredHand != Hand))
		{
			if (APlayerController* OldPC = StoredPC.Get())
			{
				OldPC->SetHapticsByValue(0.0f, 0.0f, StoredHand);
			}
		}

		// Direct haptic buzz via SetHapticsByValue (works with OpenXR / Meta Quest / PICO controllers)
		const float EffectiveAmplitude = FMath::Clamp(HapticAmplitude * ClampedScale, 0.0f, 1.0f);
		PlayerController->SetHapticsByValue(HapticFrequency, EffectiveAmplitude, Hand);

		StoredPC = PlayerController;
		StoredHand = Hand;
		bHapticActive = true;
		HapticTimer = 0.0f;
		SetComponentTickEnabled(true);
	}
}

void UHammerVRFeedbackComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (bHapticActive)
	{
		if (APlayerController* PC = StoredPC.Get())
		{
			PC->SetHapticsByValue(0.0f, 0.0f, StoredHand);
		}
		bHapticActive = false;
		StoredPC = nullptr;
	}

	Super::EndPlay(EndPlayReason);
}

void UHammerVRFeedbackComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!bHapticActive)
	{
		SetComponentTickEnabled(false);
		return;
	}

	HapticTimer += DeltaTime;

	if (HapticTimer >= FMath::Max(0.01f, HapticDuration))
	{
		if (APlayerController* PC = StoredPC.Get())
		{
			PC->SetHapticsByValue(0.0f, 0.0f, StoredHand);
		}

		bHapticActive = false;
		StoredPC = nullptr;
		SetComponentTickEnabled(false);
	}
}
