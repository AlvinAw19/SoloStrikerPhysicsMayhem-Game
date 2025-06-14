// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "SportsGameSaveGame.generated.h"

/**
 * 
 */
UCLASS()
class SPORTSGAME_API USportsGameSaveGame : public USaveGame
{
	GENERATED_BODY()
public:
	UPROPERTY()
	FString SaveSlotName;
	UPROPERTY()
	uint32 UserIndex;
	UPROPERTY()
	FVector PlayerPosition;
	UPROPERTY()
    FRotator PlayerRotation;
    UPROPERTY()
	float PlayerCurrentStamina;
    UPROPERTY()
	float PlayerMaxStamina;
    UPROPERTY()
	float PlayerCurrentEXP;
	UPROPERTY()
	float PlayerEXPToLevel;
    UPROPERTY()
	float PlayerKickPower;
	UPROPERTY()
	float PlayerCurrentKickCooldown;
	UPROPERTY()
	int32 SavedPlayerScore;
	UPROPERTY()
	int32 SavedEnemyScore;
	UPROPERTY()
	TArray<FTransform> TrapdoorLeftDoorTransforms;
	UPROPERTY()
	TArray<FTransform> TrapdoorRightDoorTransforms;
	UPROPERTY()
	TArray<bool> TrapdoorPhysicsStates; 

	UPROPERTY()
	TArray<FVector> EnemyLocations;
	UPROPERTY()
	TArray<FRotator> EnemyRotations;
	UPROPERTY()
	TArray<bool> EnemyRagdollStates;
	UPROPERTY()
	TArray<FVector> EnemyMeshLocations;
	UPROPERTY()
	TArray<FVector> EnemyMeshVelocities;

	UPROPERTY()
	FVector BallLocation;
	UPROPERTY()
	FVector BallVelocity;
	UPROPERTY()
	bool bBallIsPowerKicked;
	UPROPERTY()
	float BallPowerKickTimeRemaining;
	UPROPERTY()
	TArray<FTransform> GroundActorTransforms; // For ground object positions

	UPROPERTY()
	TArray<float> GroundFrostValues; // Stores the "Frost" parameter value for each ground piece

	UPROPERTY()
	bool bHasPowerKickSaved = false;

	UPROPERTY()
	float PowerKickRemainingTimeSaved = 0.0f;

	UPROPERTY()
	FLinearColor PowerGlowColorSaved;

	UPROPERTY()
	bool bIsPowerKickTimerActiveSaved = false;

	UPROPERTY()
	float PowerKickTotalTimeSaved = 25.0f; // Default to your 25-second duration
};
