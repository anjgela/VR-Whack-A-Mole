// ScoreboardWidget.h
// Builds a clean default C++ layout (dark panel, gold "COINS" title, big animated score number)
// so it works immediately in VR without requiring a separate UMG Blueprint asset.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ScoreboardWidget.generated.h"

class UTextBlock;

UCLASS()
class VR_WHACK_A_MOLE_API UScoreboardWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Updates the displayed number and plays the pop/flash if Delta != 0 */
	UFUNCTION(BlueprintCallable, Category = "Scoreboard")
	void SetScore(int32 NewScore, int32 Delta);

	/** Shows "TIME m:ss" under the score (turns red in the last 10 seconds) */
	UFUNCTION(BlueprintCallable, Category = "Scoreboard")
	void SetTimeLeft(int32 SecondsLeft);

	/** Extra hook for Blueprint subclasses (e.g. play a UMG animation) */
	UFUNCTION(BlueprintImplementableEvent, Category = "Scoreboard")
	void BP_OnScoreChanged(int32 NewScore, int32 Delta);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Scoreboard")
	FText Title = NSLOCTEXT("Scoreboard", "Title", "COINS");

	/** How big the number gets at the peak of the pop */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Scoreboard")
	float PopScale = 1.35f;

	/** How long the pop/flash lasts (seconds) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Scoreboard")
	float PopDuration = 0.25f;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Scoreboard")
	TObjectPtr<UTextBlock> ScoreText;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Scoreboard")
	TObjectPtr<UTextBlock> TitleText;

	/** Optional "TIME 0:42" row; hidden until a round timer is running */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Scoreboard")
	TObjectPtr<UTextBlock> TimerText;

private:
	void BuildDefaultLayout();

	float PopTimeRemaining = 0.0f;
	FLinearColor PopColor = FLinearColor::White;
};
