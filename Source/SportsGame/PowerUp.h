// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/SphereComponent.h"
#include "GameFramework/Actor.h"
#include "PowerUp.generated.h"

UCLASS()
class SPORTSGAME_API APowerUp : public AActor
{
	GENERATED_BODY()
	
public:	
	// Constructor
	APowerUp();

protected:
	// Called when the game starts
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;
	// Mesh representing the power-up visually
	UPROPERTY(EditAnywhere)
	UStaticMeshComponent* PowerUpMesh;
	// Collision sphere for detecting overlaps with player
	UPROPERTY(EditAnywhere)
	USphereComponent* CollisionSphere;

	// Called when something overlaps with CollisionSphere
	UFUNCTION()
	void OnOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, 
						int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);
};
