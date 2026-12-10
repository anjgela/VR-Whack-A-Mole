// ScoreboardComponent.h
// A 3D world-space widget that displays the player's live score in VR.
// Automatically attached to BP_XRPawn's MotionControllerLeftGrip at runtime if not already added in Blueprint.

#pragma once

#include "CoreMinimal.h"
#include "Components/WidgetComponent.h"
#include "ScoreboardComponent.generated.h"

UCLASS(ClassGroup = (WhackAMole), meta = (BlueprintSpawnableComponent))
class VR_WHACK_A_MOLE_API UScoreboardComponent : public UWidgetComponent
{
	GENERATED_BODY()

public:
	UScoreboardComponent();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	void HandleScoreChanged(int32 NewScore, int32 Delta);

	UFUNCTION()
	void HandleTimeLeftChanged(int32 SecondsLeft);
};
