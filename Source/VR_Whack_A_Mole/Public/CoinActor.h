// CoinActor.h
// The coin a mole drops when it's whacked. Uses the Fab "Coin" mesh
// and the CoinAnimationComponent (pop, spin, float up, shrink, sounds). When the animation
// finishes the coin adds ScoreValue to the ScoreSubsystem (which updates the wrist
// scoreboard) and destroys itself. Spawned automatically by AMoleBase.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CoinActor.generated.h"

class UStaticMeshComponent;
class UCoinAnimationComponent;

UCLASS()
class VR_WHACK_A_MOLE_API ACoinActor : public AActor
{
	GENERATED_BODY()

public:
	ACoinActor();

	/** Points added to the score when this coin is collected */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Coin", meta = (ExposeOnSpawn = "true"))
	int32 ScoreValue = 1;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> CoinMesh;

	/** Assign CoinSpawnSound / CoinCollectSound here (or in a Blueprint child) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UCoinAnimationComponent> CoinAnimation;

private:
	UFUNCTION()
	void HandleCoinCollected();
};
