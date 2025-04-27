// Fill out your copyright notice in the Description page of Project Settings.

#include "SportsGameCharacter.h"
#include "InGameUI.h"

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

void UInGameUI::NativeConstruct()
{
	Super::NativeConstruct();
	GameState = Cast<ASportsGameState>(GetWorld()->GetGameState());
}
