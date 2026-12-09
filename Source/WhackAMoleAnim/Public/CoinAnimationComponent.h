// CoinAnimationComponent.h
// Handles coin spawn (pop out of mole), spin, float-up, and shrink-out.
// Attach this to a dedicated Coin Blueprint actor (BP_Coin) — NOT onto a Mole actor.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Sound/SoundBase.h"
#include "CoinAnimationComponent.generated.h"

class USoundAttenuation;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnCoinCollected);

UCLASS(ClassGroup=(WhackAMole), meta=(BlueprintSpawnableComponent))
class WHACKAMOLEANIM_API UCoinAnimationComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCoinAnimationComponent();

	// How high the coin floats up (cm)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Coin Animation")
	float FloatUpHeight = 80.0f;

	// Optional horizontal fountain drift (cm) applied smoothly as the coin floats up
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Coin Animation")
	FVector LateralDriftOffset = FVector::ZeroVector;

	// Total animation duration (seconds)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Coin Animation", meta = (ClampMin = "0.05"))
	float AnimDuration = 1.2f;

	// Spin speed (degrees per second)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Coin Animation")
	float SpinSpeed = 720.0f;

	// If true, automatically starts PlayCoinAnimation at the actor's spawn location on BeginPlay (ideal for spawned BP_Coin)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Coin Animation")
	bool bAutoPlayOnBeginPlay = false;

	// If true, destroys the owning Coin actor when the animation completes instead of only hiding it
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Coin Animation")
	bool bDestroyOwnerOnFinish = false;

	// --- Sound Effects ---

	// Sound when coin spawns/pops out
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Coin SFX")
	TObjectPtr<USoundBase> CoinSpawnSound = nullptr;

	// Sound when coin finishes (collected)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Coin SFX")
	TObjectPtr<USoundBase> CoinCollectSound = nullptr;

	// Optional spatial audio attenuation asset
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Coin SFX")
	TObjectPtr<USoundAttenuation> SoundAttenuation = nullptr;

	// Start the coin animation at the given world location (call from Blueprint)
	UFUNCTION(BlueprintCallable, Category = "Coin Animation")
	void PlayCoinAnimation(FVector SpawnLocation);

	// Fired when the coin animation finishes (use to destroy actor or return to pool)
	UPROPERTY(BlueprintAssignable, Category = "Coin Animation")
	FOnCoinCollected OnCoinCollected;

protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	FVector StartLocation = FVector::ZeroVector;
	FVector EndLocation = FVector::ZeroVector;
	FVector OriginalScale = FVector::OneVector;
	bool bCapturedOriginalScale = false;
	float AnimTimer = 0.0f;
	bool bIsPlaying = false;
};
