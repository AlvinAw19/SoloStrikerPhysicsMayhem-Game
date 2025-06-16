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
	// Basic save slot info
	UPROPERTY()
	FString SaveSlotName;
	UPROPERTY()
	uint32 UserIndex;

	// Player state
	UPROPERTY()
	FVector PlayerPosition;			// Last saved player position
	UPROPERTY()
    FRotator PlayerRotation;		// Last saved player rotation
    UPROPERTY()
	float PlayerCurrentStamina;		// Current stamina value
    UPROPERTY()
	float PlayerMaxStamina;			// Max stamina capacity
    UPROPERTY()
	float PlayerCurrentEXP;			// Current experience points
	UPROPERTY()
	float PlayerEXPToLevel;			// EXP needed for next level
    UPROPERTY()
	float PlayerKickPower;			// Current kick strength
	UPROPERTY()
	float PlayerCurrentKickCooldown;	// Kick ability cooldown timer

	// Game progress
	UPROPERTY()
	int32 SavedPlayerScore;			// Current player score
	UPROPERTY()
	int32 SavedEnemyScore;			// Current enemy score

	// Trapdoor states
	UPROPERTY()
	TArray<FTransform> TrapdoorLeftDoorTransforms;	// Saved left door positions
	UPROPERTY()
	TArray<FTransform> TrapdoorRightDoorTransforms;	// Saved right door positions
	UPROPERTY()
	TArray<bool> TrapdoorPhysicsStates;				// Whether physics was enabled

	// Enemy states
	UPROPERTY()
	TArray<FVector> EnemyLocations;		// All enemy positions
	UPROPERTY()
	TArray<FRotator> EnemyRotations;	// All enemy rotations
	UPROPERTY()
	TArray<bool> EnemyRagdollStates;	// Whether enemies were ragdolled
	UPROPERTY()
	TArray<FVector> EnemyMeshLocations;	// Physics mesh locations
	UPROPERTY()
	TArray<FVector> EnemyMeshVelocities;	// Physics mesh velocities

	// Ball state
	UPROPERTY()
	FVector BallLocation;	// Current ball position
	UPROPERTY()
	FVector BallVelocity;	// Current ball velocity
	UPROPERTY()
	bool bBallIsPowerKicked;	// Whether ball has power kick effect
	UPROPERTY()
	float BallPowerKickTimeRemaining;	// Remaining power kick duration

	// Environment state
	UPROPERTY()
	TArray<FTransform> GroundActorTransforms; // Positions of ground objects

	UPROPERTY()
	TArray<float> GroundFrostValues; // Frost material values

	// Power kick ability state
	UPROPERTY()
	bool bHasPowerKickSaved = false;			// Whether power kick was active

	UPROPERTY()
	float PowerKickRemainingTimeSaved = 0.0f;	// Remaining power kick time

	UPROPERTY()
	FLinearColor PowerGlowColorSaved;			// Power kick visual color

	UPROPERTY()
	bool bIsPowerKickTimerActiveSaved = false;	// Whether timer was running

	UPROPERTY()
	float PowerKickTotalTimeSaved = 25.0f; // Default to your 25-second duration
};
