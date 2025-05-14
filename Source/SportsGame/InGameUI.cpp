// Fill out your copyright notice in the Description page of Project Settings.

#include "SportsGameCharacter.h"
#include "InGameUI.h"

#include "Ball.h"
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
	ABall* Ball = Cast<ABall>(UGameplayStatics::GetActorOfClass(GetWorld(), ABall::StaticClass()));
	if (Ball && DistanceText)
	{
		float Distance = FVector::Dist(Player->GetActorLocation(), Ball->GetActorLocation()) / 10.f;
		DistanceText->SetText(FText::FromString(FString::Printf(TEXT("%.1f"), Distance)));

		FSlateColor TextColor;

		if (Distance < 30.f)
		{
			TextColor = FSlateColor(FLinearColor::Green);
		}
		else if (Distance < 60.f)
		{
			TextColor = FSlateColor(FLinearColor::Yellow);
		}
		else
		{
			TextColor = FSlateColor(FLinearColor::Red);
		}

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
		// Simulate oscillation using time
		float TimeSeconds = GetWorld()->GetTimeSeconds();
		float OscillatingValue = (FMath::Sin(TimeSeconds * 2.f) + 1.f) * 0.5f; // Range: 0 - 1

		AccuracyBar->SetPercent(OscillatingValue);
	}
}