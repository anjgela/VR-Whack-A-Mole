// CoinAnimationComponent.h
// Handles coin spawn (pop out of mole), spin, float-up, and fade-out.
// Attach this to a Coin Blueprint actor and call SpawnCoinAt() when a mole is hit.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Sound/SoundBase.h"
#include "CoinAnimationComponent.generated.h"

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

    // Total animation duration (seconds)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Coin Animation")
    float AnimDuration = 1.2f;

    // Spin speed (degrees per second)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Coin Animation")
    float SpinSpeed = 720.0f;

    // --- Sound Effects ---

    // Sound when coin spawns/pops out
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Coin SFX")
    USoundBase* CoinSpawnSound = nullptr;

    // Sound when coin finishes (collected)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Coin SFX")
    USoundBase* CoinCollectSound = nullptr;

    // Start the coin animation at the given world location (call from Blueprint)
    UFUNCTION(BlueprintCallable, Category = "Coin Animation")
    void PlayCoinAnimation(FVector SpawnLocation);

    // Fired when the coin animation finishes (use to destroy actor or return to pool)
    UPROPERTY(BlueprintAssignable, Category = "Coin Animation")
    FOnCoinCollected OnCoinCollected;

protected:
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
    FVector StartLocation;
    FVector EndLocation;
    float AnimTimer = 0.0f;
    bool bIsPlaying = false;
};
