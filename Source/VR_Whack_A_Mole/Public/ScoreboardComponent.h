// ScoreboardComponent.h
// A 3D widget that shows the score and follows whatever it's attached to.
// Add it to BP_XRPawn as a child of MotionControllerLeftGrip for a wrist scoreboard.
// It listens to UScoreSubsystem by itself, so nothing else needs wiring.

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
