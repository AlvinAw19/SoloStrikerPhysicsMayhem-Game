// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "Engine/EngineTypes.h"  
#include "CoreMinimal.h"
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
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	bool bIsPowerKicked = false;

	UPROPERTY(EditAnywhere, Category = "Power Kick")
	float PowerKickEffectRadius = 300.0f;

	UPROPERTY(EditAnywhere, Category = "Power Kick")
	float PowerKickDuration = 3.0f;  // Duration in seconds

	UFUNCTION(BlueprintCallable)
	void ActivatePowerKick(float Radius = 300.0f, float Duration = 3.0f);

	UFUNCTION()
	void AffectNearbyEnemies();

	FTimerHandle PowerKickTimerHandle;
	float PowerKickTimeRemaining = 0.0f;
	FTimerHandle PowerKickDurationHandle;
};
