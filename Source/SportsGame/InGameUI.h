	// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "SportsGameState.h"
#include "Blueprint/UserWidget.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Components/RadialSlider.h"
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
	virtual void NativeConstruct() override;
	UPROPERTY(meta = (BindWidget))
	UProgressBar* StaminaBar;
	UPROPERTY(meta = (BindWidget))
	UProgressBar* KickCooldownBar;
	UPROPERTY(meta = (BindWidget))
	UTextBlock* CurrentStaminaText;
	UPROPERTY(meta = (BindWidget))
	UTextBlock* MaxStaminaText;
	UPROPERTY(meta = (BindWidget))
	UTextBlock* PlayerScoreText;
	UPROPERTY(meta = (BindWidget))
	UTextBlock* EnemyScoreText;
	// Distance to the nearest Goal
	UPROPERTY(meta = (BindWidget))
	UTextBlock* DistanceText;
	// Indicator for shooting accuracy
	UPROPERTY(meta = (BindWidget))
	UProgressBar* AccuracyBar;
	// Radial display for power up countdown
	UPROPERTY(meta = (BindWidget))
	URadialSlider* CountdownTimer;

	UPROPERTY()
	ASportsGameCharacter* Player;
	UPROPERTY()
	ASportsGameState* GameState;

	UFUNCTION()
	void UpdateValues();
	// Specifically updates the distance display to nearest goal
	UFUNCTION()
	void UpdateDistanceValues();
	// Updates the power kick cooldown visual representation
	UFUNCTION()
	void UpdatePowerKickCountdownSlider(float RemainingTime, float TotalTime);
	// Updates the accuracy meter value
	UFUNCTION()
	void UpdateAccuracyBar(float Value);
	// Shows/hides the accuracy meter
	UFUNCTION()
	void SetAccuracyMeterVisible(bool bVisible);
	
	
	UPROPERTY(meta = (BindWidget))
	UProgressBar* EXPBar;
};
