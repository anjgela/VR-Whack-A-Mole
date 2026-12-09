// ScoreboardWidget.cpp

#include "ScoreboardWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Styling/CoreStyle.h"

namespace ScoreboardColors
{
	static const FLinearColor Panel(0.02f, 0.02f, 0.04f, 0.75f);
	static const FLinearColor Gold(1.0f, 0.78f, 0.15f, 1.0f);
	static const FLinearColor Penalty(1.0f, 0.25f, 0.2f, 1.0f);
}

TSharedRef<SWidget> UScoreboardWidget::RebuildWidget()
{
	// Pure C++ use (no designer layout): build the default panel.
	// A Blueprint subclass with its own layout already has a RootWidget, so this is skipped.
	if (!WidgetTree || !WidgetTree->RootWidget)
	{
		BuildDefaultLayout();
	}
	return Super::RebuildWidget();
}

void UScoreboardWidget::BuildDefaultLayout()
{
	if (!WidgetTree)
	{
		WidgetTree = NewObject<UWidgetTree>(this, TEXT("WidgetTree"), RF_Transient);
	}

	UBorder* Background = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Background"));
	Background->SetBrushColor(ScoreboardColors::Panel);
	Background->SetPadding(FMargin(24.0f, 12.0f));
	Background->SetHorizontalAlignment(HAlign_Center);
	Background->SetVerticalAlignment(VAlign_Center);
	WidgetTree->RootWidget = Background;

	UVerticalBox* Layout = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("Layout"));
	Background->SetContent(Layout);

	TitleText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("TitleText"));
	TitleText->SetText(Title);
	TitleText->SetFont(FCoreStyle::GetDefaultFontStyle("Bold", 28));
	TitleText->SetColorAndOpacity(FSlateColor(ScoreboardColors::Gold));
	TitleText->SetJustification(ETextJustify::Center);
	if (UVerticalBoxSlot* TitleSlot = Layout->AddChildToVerticalBox(TitleText))
	{
		TitleSlot->SetHorizontalAlignment(HAlign_Center);
	}

	ScoreText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("ScoreText"));
	ScoreText->SetText(FText::AsNumber(0));
	ScoreText->SetFont(FCoreStyle::GetDefaultFontStyle("Bold", 72));
	ScoreText->SetColorAndOpacity(FSlateColor(FLinearColor::White));
	ScoreText->SetJustification(ETextJustify::Center);
	ScoreText->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
	if (UVerticalBoxSlot* ScoreSlot = Layout->AddChildToVerticalBox(ScoreText))
	{
		ScoreSlot->SetHorizontalAlignment(HAlign_Center);
	}

	TimerText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("TimerText"));
	TimerText->SetText(FText::FromString(TEXT("TIME 0:00")));
	TimerText->SetFont(FCoreStyle::GetDefaultFontStyle("Bold", 36));
	TimerText->SetColorAndOpacity(FSlateColor(FLinearColor::White));
	TimerText->SetJustification(ETextJustify::Center);
	TimerText->SetVisibility(ESlateVisibility::Collapsed); // shown once a round timer starts
	if (UVerticalBoxSlot* TimerSlot = Layout->AddChildToVerticalBox(TimerText))
	{
		TimerSlot->SetHorizontalAlignment(HAlign_Center);
	}
}

void UScoreboardWidget::SetScore(int32 NewScore, int32 Delta)
{
	if (ScoreText)
	{
		ScoreText->SetText(FText::AsNumber(NewScore));
	}

	if (Delta != 0)
	{
		PopTimeRemaining = PopDuration;
		PopColor = (Delta > 0) ? ScoreboardColors::Gold : ScoreboardColors::Penalty;
	}

	BP_OnScoreChanged(NewScore, Delta);
}

void UScoreboardWidget::SetTimeLeft(int32 SecondsLeft)
{
	if (!TimerText)
	{
		return;
	}

	if (SecondsLeft < 0)
	{
		TimerText->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	TimerText->SetVisibility(ESlateVisibility::HitTestInvisible);
	TimerText->SetText(FText::FromString(FString::Printf(TEXT("TIME %d:%02d"), SecondsLeft / 60, SecondsLeft % 60)));
	TimerText->SetColorAndOpacity(FSlateColor(SecondsLeft <= 10 ? ScoreboardColors::Penalty : FLinearColor::White));
}

void UScoreboardWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (PopTimeRemaining <= 0.0f || !ScoreText)
	{
		return;
	}

	PopTimeRemaining = FMath::Max(0.0f, PopTimeRemaining - InDeltaTime);

	// Alpha goes 1 -> 0 over the pop, easing the number back to normal size and colour
	const float Alpha = (PopDuration > 0.0f) ? (PopTimeRemaining / PopDuration) : 0.0f;
	ScoreText->SetRenderScale(FVector2D(FMath::Lerp(1.0f, PopScale, Alpha)));
	ScoreText->SetColorAndOpacity(FSlateColor(FMath::Lerp(FLinearColor::White, PopColor, Alpha)));
}
