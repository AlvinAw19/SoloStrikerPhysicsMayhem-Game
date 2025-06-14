// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "Ball.h"
#include "CoreMinimal.h"
#include "IcePack.h"
#include "SportsGameCharacter.h"
#include "Components/BoxComponent.h"
#include "GameFramework/Character.h"
#include "Enemy.generated.h"

UCLASS()
class SPORTSGAME_API AEnemy : public ACharacter
{
	GENERATED_BODY()

public:
	// Sets default values for this character's properties
	AEnemy();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	// Called to bind functionality to input
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	UPROPERTY()
	ABall* Ball;

	UPROPERTY(EditAnywhere)
	float RagdollTime = 5;
	
	UPROPERTY()
	UBoxComponent* SpawnerBounds;

	void Ragdoll();
	// Restores enemy from ragdoll
	UFUNCTION()
	void StopRagdoll();
	
	// Applies shockwave push effect (impulse + float + auto-recover)
	void ApplyShockwavePush(float ForceStrength, float DisableGravityTime, float InRagdollTime);
		
	FTimerHandle RagdollTimerHandle;
	FTimerHandle GravityTimerHandle;
	FTimerHandle ShockwaveRagdollTimerHandle;
	
	UPROPERTY(EditAnywhere)
	int EXPAmount = 20;
    UPROPERTY()
	ASportsGameCharacter* Player;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(EditAnywhere)
	TSubclassOf<AIcePack> IcePackClass;

	// UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Power Light")
	// UPointLightComponent* PowerLight;

	// UPROPERTY(EditAnywhere, Category = "Power Light")
	// FLinearColor EnemyPowerColor = FLinearColor(0.5f, 0.0f, 0.8f); // Dark purple

	// void SetPowerLight(bool bActive);
	// void ActivateEnemyLight(bool bActive);
	// Add to your class variables
	// Add to class variables
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy Glow")
	UPointLightComponent* LeftFootLight;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy Glow")
	UPointLightComponent* RightFootLight;

	UPROPERTY(EditAnywhere, Category = "Enemy Glow")
	FLinearColor EnemyGlowColor = FLinearColor(0.6f, 0.0f, 0.9f); // Purple
};
