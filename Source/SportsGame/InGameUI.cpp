// Fill out your copyright notice in the Description page of Project Settings.

#include "InGameUI.h"
#include "SportsGameCharacter.h"
#include "Goal.h"
#include "EngineUtils.h"

void UInGameUI::NativeConstruct()
{
	Super::NativeConstruct();
	GameState = Cast<ASportsGameState>(GetWorld()->GetGameState());
}

void UInGameUI::UpdateValues()
{
	if (Player)
	{
		EXPBar->SetPercent((float)Player->CurrentEXP / Player->EXPToLevel);
		StaminaBar->SetPercent(Player->CurrentStamina / Player->MaxStamina);
		CurrentStaminaText->SetText(FText::FromString(FString::FromInt(Player->CurrentStamina)));
		MaxStaminaText->SetText(FText::FromString(FString::FromInt(Player->MaxStamina)));
		KickCooldownBar->SetPercent(Player->CurrentKickTimer/Player->KickCooldown);
	}

	if(GameState)
	{
		PlayerScoreText->SetText(FText::AsNumber(GameState->PlayerScore));
		EnemyScoreText->SetText(FText::AsNumber(GameState->EnemyScore));
	}
}

// Finds the nearest goal and updates distance display + color
void UInGameUI::UpdateDistanceValues()
{
	if (!Player || !DistanceText)
		return;

	AGoal* NearestGoal = nullptr;
	float MinDistance = FLT_MAX;

	// Iterate through all goal actors in the world
	for (TActorIterator<AGoal> It(GetWorld()); It; ++It)
	{
		AGoal* Goal = *It;
		if (Goal)
		{
			float Dist = FVector::Dist(Player->GetActorLocation(), Goal->GetActorLocation());
			// check if it is the closest goal found so far
			if (Dist < MinDistance)
			{
				MinDistance = Dist;
				NearestGoal = Goal;
			}
		}
	}

	if (NearestGoal)
	{
		// Show distance in units
		float Distance = MinDistance;
		DistanceText->SetText(FText::FromString(FString::Printf(TEXT("%.0f"), Distance)));

		// Green if less than or equal to 2500, red otherwise
		FSlateColor TextColor = (Distance <= 2500.f)
			? FSlateColor(FLinearColor::Green)
			: FSlateColor(FLinearColor::Red);

		DistanceText->SetColorAndOpacity(TextColor);
	}
}


// Updates the accuracy bar fill (for precision strike - which is an oscillating meter)
void UInGameUI::UpdateAccuracyBar(float Value)
{
	if (AccuracyBar)
	{
		AccuracyBar->SetPercent(Value);
	}
}

// Toggles visibility of accuracy bar
void UInGameUI::SetAccuracyMeterVisible(bool bVisible)
{
	if (AccuracyBar) 
	{
		AccuracyBar->SetVisibility(bVisible ? ESlateVisibility::Visible : ESlateVisibility::Hidden);
	}
}

// Updates the radial slider countdown (for power kick duration)
void UInGameUI::UpdatePowerKickCountdownSlider(float RemainingTime, float TotalTime)
{
	if (CountdownTimer && TotalTime > 0)
	{
		float NormalizedValue = FMath::Clamp(RemainingTime / TotalTime, 0.0f, 1.0f);
		CountdownTimer->SetValue(NormalizedValue);
	}
}
