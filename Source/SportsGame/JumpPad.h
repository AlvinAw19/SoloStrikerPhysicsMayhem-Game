// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "Interactable.h"
#include "PhysicsEngine/PhysicsConstraintComponent.h"
#include "CoreMinimal.h"
#include "Components/BoxComponent.h"
#include "GameFramework/Actor.h"
#include "JumpPad.generated.h"

UCLASS()
class SPORTSGAME_API AJumpPad : public AActor, public IInteractable
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AJumpPad();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:
	UPROPERTY(VisibleAnywhere)
	USceneComponent* Root; // Root scene component
	
	UPROPERTY(VisibleAnywhere)
	UStaticMeshComponent* PadBase; // Base mesh (static, does not move)

	UPROPERTY(VisibleAnywhere)
	UStaticMeshComponent* PadSurface; // The springy moving part

	UPROPERTY(VisibleAnywhere)
	UPhysicsConstraintComponent* SpringConstraint; // Simulates spring movement

	UPROPERTY(VisibleAnywhere)
	UBoxComponent* TriggerBox; // Detects when actors step on pad

	UPROPERTY(EditAnywhere)
	float RestHeight = 110.f; // Resting Z location of the surface

	UPROPERTY(EditAnywhere)
	float TargetLiftHeight = 160.f; // Max Z lift distance (used in spring constraint limit)

	UPROPERTY(EditAnywhere)
	float LaunchStrength = 2500.f; // Strength to launch characters upward

	UPROPERTY(EditAnywhere)
	float ResetTime = 1.0f; // Time after which the pad surface resets visually

	FTimerHandle ResetTimerHandle; // Handle for scheduled timer

	// Trigger zone callback
	UFUNCTION()
	void OnOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
						UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
						bool bFromSweep, const FHitResult& SweepResult);

	// Resets the pad surface to resting position
	void ResetPad();
};