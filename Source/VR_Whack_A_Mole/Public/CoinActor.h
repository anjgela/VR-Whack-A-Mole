// CoinActor.h
// Upright spinning golden coin spawned automatically by AMoleBase when whacked.
// Awards ScoreValue to UScoreSubsystem immediately on whack (so the VR wrist scoreboard
// flashes right on impact) while floating, spinning, shrinking, and destroying itself.

#pragma once

#include "CoreMinimal.h"
#include "Engine/TimerHandle.h"
#include "GameFramework/Actor.h"
#include "CoinActor.generated.h"

class USceneComponent;
class UStaticMeshComponent;
class UCoinAnimationComponent;
class USoundBase;
class USoundAttenuation;

UCLASS()
class VR_WHACK_A_MOLE_API ACoinActor : public AActor
{
	GENERATED_BODY()

public:
	ACoinActor();

	/** Points added to UScoreSubsystem when this coin spawns */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Coin", meta = (ExposeOnSpawn = "true"))
	int32 ScoreValue = 1;

	/** Optional horizontal fountain drift (cm) applied while floating upward (used on Critical multi-coin bursts) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Coin", meta = (ExposeOnSpawn = "true"))
	FVector FountainDriftOffset = FVector::ZeroVector;

	/** Optional custom float height override (<= 0 keeps CoinAnimation default) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Coin", meta = (ExposeOnSpawn = "true"))
	float CustomFloatHeight = 0.0f;

	/** Delay (seconds) before playing the sparkle coin chime (staggers double-coin bursts into a "ding-DING!") */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Coin|SFX", meta = (ExposeOnSpawn = "true"))
	float ChimeDelay = 0.0f;

	/** Extra pitch added on top of the rising combo chime pitch */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Coin|SFX", meta = (ExposeOnSpawn = "true"))
	float ExtraPitchOffset = 0.0f;

	/** Plays a high-pitched musical combo chime in 3D stereo panning */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Coin|SFX")
	bool bPlayComboChime = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Coin|SFX")
	TObjectPtr<USoundBase> ChimeSound = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Coin|SFX")
	TObjectPtr<USoundAttenuation> SoundAttenuation = nullptr;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> CoinRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> CoinMesh;

	/** Assign optional CoinSpawnSound / CoinCollectSound here (or in a Blueprint child) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UCoinAnimationComponent> CoinAnimation;

	UPROPERTY(Transient)
	TObjectPtr<USoundAttenuation> RuntimeSoundAttenuation = nullptr;

private:
	FTimerHandle ChimeTimerHandle;
	float ResolvedChimePitch = 1.6f;

	void PlaySparkleChime();

	UFUNCTION()
	void HandleCoinCollected();
};
