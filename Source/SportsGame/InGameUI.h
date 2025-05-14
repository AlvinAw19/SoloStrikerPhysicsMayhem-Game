// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "SportsGameState.h"
#include "Blueprint/UserWidget.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "InGameUI.generated.h"

class ASportsGameCharacter;
/**
 * 
 */
UCLASS()
class SPORTSGAME_API UInGameUI : public UUserWidget
{
	GENERATED_BODY()
public:
	UPROPERTY(meta = (BindWidget))
	UProgressBar* StaminaBar;
	UPROPERTY(meta = (BindWidget))
	UProgressBar* KickCooldownBar;
	UPROPERTY(meta = (BindWidget))
	UTextBlock* CurrentStaminaText;
	UPROPERTY(meta = (BindWidget))
	UTextBlock* MaxStaminaText;

	UPROPERTY()
	ASportsGameCharacter* Player;
	void UpdateValues();
	void UpdateDistanceValues();

	UPROPERTY(meta = (BindWidget))
	UTextBlock* PlayerScoreText;
	UPROPERTY(meta = (BindWidget))
	UTextBlock* EnemyScoreText;
	UPROPERTY()
	ASportsGameState* GameState;

	virtual void NativeConstruct() override;
	
    UPROPERTY(meta = (BindWidget))
	UTextBlock* DistanceText;

	UPROPERTY(meta = (BindWidget))
	UProgressBar* AccuracyBar;
	UFUNCTION(BlueprintCallable)
	void UpdateAccuracyBar(float Value);

	float CursorTime = 0.0f;
	bool bIsAccuracyMeterActive = false;
	float CursorSpeed = 1.0f; // Adjust for speed
	float CursorPingPongDuration = 2.0f; // Time to go left to right
};
