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
	USceneComponent* Root;
	
	UPROPERTY(VisibleAnywhere)
	UStaticMeshComponent* PadBase;

	UPROPERTY(VisibleAnywhere)
	UStaticMeshComponent* PadSurface;

	UPROPERTY(VisibleAnywhere)
	UPhysicsConstraintComponent* SpringConstraint;

	UPROPERTY(VisibleAnywhere)
	UBoxComponent* TriggerBox;

	UPROPERTY(EditAnywhere)
	float RestHeight = 110.f;

	UPROPERTY(EditAnywhere)
	float TargetLiftHeight = 160.f;

	UPROPERTY(EditAnywhere)
	float LaunchStrength = 3000.f;

	UPROPERTY(EditAnywhere)
	float ResetTime = 1.0f;

	FTimerHandle ResetTimerHandle;

	FTransform InitialTransform;

	UFUNCTION()
	void OnOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
						UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
						bool bFromSweep, const FHitResult& SweepResult);

	void ResetPad();
};