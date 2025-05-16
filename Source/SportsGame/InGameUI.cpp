// Fill out your copyright notice in the Description page of Project Settings.

#include "SportsGameCharacter.h"
#include "InGameUI.h"

#include "Ball.h"
#include "Goal.h"
#include "EngineUtils.h"

#include "Kismet/GameplayStatics.h"

void UInGameUI::UpdateValues()
{
	if (Player)
	{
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

void UInGameUI::UpdateDistanceValues()
{
	// ABall* Ball = Cast<ABall>(UGameplayStatics::GetActorOfClass(GetWorld(), ABall::StaticClass()));
	// if (Ball && DistanceText)
	// {
	// 	float Distance = FVector::Dist(Player->GetActorLocation(), Ball->GetActorLocation()) / 10.f;
	// 	DistanceText->SetText(FText::FromString(FString::Printf(TEXT("%.1f"), Distance)));
	//
	// 	FSlateColor TextColor;
	//
	// 	if (Distance < 30.f)
	// 	{
	// 		TextColor = FSlateColor(FLinearColor::Green);
	// 	}
	// 	else if (Distance < 60.f)
	// 	{
	// 		TextColor = FSlateColor(FLinearColor::Yellow);
	// 	}
	// 	else
	// 	{
	// 		TextColor = FSlateColor(FLinearColor::Red);
	// 	}
	//
	// 	DistanceText->SetColorAndOpacity(TextColor);
	// }
	if (!Player || !DistanceText)
		return;

	AGoal* NearestGoal = nullptr;
	float MinDistance = FLT_MAX;

	for (TActorIterator<AGoal> It(GetWorld()); It; ++It)
	{
		AGoal* Goal = *It;
		if (Goal)
		{
			float Dist = FVector::Dist(Player->GetActorLocation(), Goal->GetActorLocation());
			if (Dist < MinDistance)
			{
				MinDistance = Dist;
				NearestGoal = Goal;
			}
		}
	}

	if (NearestGoal)
	{
		// Show in whole Unreal units or divide by 10 if you still want "meters"
		float Distance = MinDistance;
		DistanceText->SetText(FText::FromString(FString::Printf(TEXT("%.0f"), Distance)));

		FSlateColor TextColor = (Distance <= 2500.f)
			? FSlateColor(FLinearColor::Green)
			: FSlateColor(FLinearColor::Red);

		DistanceText->SetColorAndOpacity(TextColor);
	}
}



void UInGameUI::NativeConstruct()
{
	Super::NativeConstruct();
	GameState = Cast<ASportsGameState>(GetWorld()->GetGameState());
}


void UInGameUI::UpdateAccuracyBar(float Value)
{
	if (AccuracyBar)
	{
		AccuracyBar->SetPercent(Value);
	}
}

void UInGameUI::SetAccuracyMeterVisible(bool bVisible)
{
	if (AccuracyBar) 
	{
		AccuracyBar->SetVisibility(bVisible ? ESlateVisibility::Visible : ESlateVisibility::Hidden);
	}
}

void UInGameUI::UpdatePowerKickCountdownSlider(float RemainingTime, float TotalTime)
{
	if (CountdownTimer && TotalTime > 0)
	{
		float NormalizedValue = FMath::Clamp(RemainingTime / TotalTime, 0.0f, 1.0f);
		CountdownTimer->SetValue(NormalizedValue);
	}
}
