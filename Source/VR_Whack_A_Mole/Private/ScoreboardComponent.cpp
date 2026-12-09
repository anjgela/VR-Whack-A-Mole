// ScoreboardComponent.cpp

#include "ScoreboardComponent.h"
#include "ScoreboardWidget.h"
#include "ScoreSubsystem.h"
#include "Engine/CollisionProfile.h"
#include "Engine/World.h"

UScoreboardComponent::UScoreboardComponent()
{
	WidgetClass = UScoreboardWidget::StaticClass();

	SetWidgetSpace(EWidgetSpace::World);   // Screen space does not render in a VR headset
	SetDrawSize(FVector2D(320.0f, 250.0f));
	SetPivot(FVector2D(0.5f, 0.5f));
	SetTwoSided(true);                     // Never vanishes at awkward wrist angles

	// The pawn's WidgetInteraction lasers must not hit the scoreboard
	SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	SetGenerateOverlapEvents(false);

	// Starting placement relative to the controller: ~16 x 10 cm panel floating just above
	// the hand, facing back toward the player. Tweak in BP_XRPawn's viewport.
	SetRelativeLocation(FVector(0.0f, 0.0f, 8.0f));
	SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	SetRelativeScale3D(FVector(0.05f));
}

void UScoreboardComponent::BeginPlay()
{
	Super::BeginPlay(); // Creates the widget instance

	if (UWorld* World = GetWorld())
	{
		if (UScoreSubsystem* ScoreSubsystem = World->GetSubsystem<UScoreSubsystem>())
		{
			ScoreSubsystem->OnScoreChanged.AddUniqueDynamic(this, &UScoreboardComponent::HandleScoreChanged);
			HandleScoreChanged(ScoreSubsystem->GetScore(), 0);
			ScoreSubsystem->OnTimeLeftChanged.AddUniqueDynamic(this, &UScoreboardComponent::HandleTimeLeftChanged);
			HandleTimeLeftChanged(ScoreSubsystem->GetTimerDisplaySeconds());
		}
	}
}

void UScoreboardComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		if (UScoreSubsystem* ScoreSubsystem = World->GetSubsystem<UScoreSubsystem>())
		{
			ScoreSubsystem->OnScoreChanged.RemoveDynamic(this, &UScoreboardComponent::HandleScoreChanged);
			ScoreSubsystem->OnTimeLeftChanged.RemoveDynamic(this, &UScoreboardComponent::HandleTimeLeftChanged);
		}
	}

	Super::EndPlay(EndPlayReason);
}

void UScoreboardComponent::HandleScoreChanged(int32 NewScore, int32 Delta)
{
	if (UScoreboardWidget* Scoreboard = Cast<UScoreboardWidget>(GetUserWidgetObject()))
	{
		Scoreboard->SetScore(NewScore, Delta);
	}
}

void UScoreboardComponent::HandleTimeLeftChanged(int32 SecondsLeft)
{
	if (UScoreboardWidget* Scoreboard = Cast<UScoreboardWidget>(GetUserWidgetObject()))
	{
		Scoreboard->SetTimeLeft(SecondsLeft);
	}
}
