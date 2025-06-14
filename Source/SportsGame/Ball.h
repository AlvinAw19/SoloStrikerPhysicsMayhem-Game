// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "Engine/EngineTypes.h"  
#include "CoreMinimal.h"
#include "DynamicSpotlight.h"
#include "GameFramework/Actor.h"
#include "Ball.generated.h"

UCLASS()
class SPORTSGAME_API ABall : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	ABall();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;
	UPROPERTY(EditAnywhere)
	UStaticMeshComponent* BallMesh;
	UPROPERTY()
	AActor* LastTouch;
	UFUNCTION()
	void OnHit(UPrimitiveComponent* HitComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit);

	// Whether the ball is currently performing a power kick
	UPROPERTY(EditAnywhere)
	bool bIsPowerKicked = false;

	// Radius of the power kick effect
	UPROPERTY(EditAnywhere)
	float PowerKickEffectRadius = 5000.0f;

	// Duration the power kick effect lasts
	UPROPERTY(EditAnywhere)
	float PowerKickDuration = 3.0f;  // seconds

	// Triggers the shockwave effect
	UFUNCTION()
	void ActivatePowerKick(float Radius = 5000.0f, float Duration = 3.0f);
	
	// Applies effect to nearby enemies
	UFUNCTION()
	void AffectNearbyEnemies();
	
	// Timer for repeated effect checks
	FTimerHandle PowerKickTimerHandle;
	// Remaining time for power kick effect
	float PowerKickTimeRemaining = 0.0f;
	// Timer to end the power kick duration
	FTimerHandle PowerKickDurationHandle;

	UPROPERTY(EditAnywhere)
	TSubclassOf<ADynamicSpotlight> DynamicSpotlightClass;
	UPROPERTY()
	ADynamicSpotlight* Spotlight;
};
