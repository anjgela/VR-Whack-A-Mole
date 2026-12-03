// CoinActor.h
// Upright spinning golden coin spawned automatically by AMoleBase when whacked.
// Awards ScoreValue to UScoreSubsystem immediately on whack (so the VR wrist scoreboard
// flashes right on impact) while floating, spinning, shrinking, and destroying itself.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CoinActor.generated.h"

class USceneComponent;
class UStaticMeshComponent;
class UCoinAnimationComponent;

UCLASS()
class VR_WHACK_A_MOLE_API ACoinActor : public AActor
{
	GENERATED_BODY()

public:
	ACoinActor();

	/** Points added to UScoreSubsystem when this coin spawns */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Coin", meta = (ExposeOnSpawn = "true"))
	int32 ScoreValue = 1;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> CoinRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> CoinMesh;

	/** Assign optional CoinSpawnSound / CoinCollectSound here (or in a Blueprint child) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UCoinAnimationComponent> CoinAnimation;

private:
	UFUNCTION()
	void HandleCoinCollected();
};
