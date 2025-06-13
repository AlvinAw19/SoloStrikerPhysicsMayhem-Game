
#pragma once

#include "NavigationSystem.h"
#include "Perception/AISenseConfig_Sight.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Perception/AIPerceptionComponent.h"
#include "CoreMinimal.h"
#include "AIController.h"
#include "Ball.h"
#include "EnemyBTController.generated.h"


/**
 * 
 */
UCLASS()
class SPORTSGAME_API AEnemyBTController : public AAIController
{
	GENERATED_BODY()
public:
	AEnemyBTController();
	
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual FRotator GetControlRotation() const override;
	void GenerateNewRandomLocation();
	
	UFUNCTION()
	void OnSensesUpdated(const TArray<AActor*>& UpdatedActors);

	UPROPERTY(EditAnywhere)
	float SightRadius = 500;
	UPROPERTY(EditAnywhere)
	float SightAge = 3.5;
	UPROPERTY(EditAnywhere)
	float LoseSightRadius = SightRadius + 50;
	UPROPERTY(EditAnywhere)
	float FieldOfView = 45;
    UPROPERTY(EditAnywhere)
	float PatrolDistance = 2000;
    UPROPERTY(EditAnywhere)
	UAISenseConfig_Sight* SightConfiguration;
    UPROPERTY(EditAnywhere)
	UBlackboardData* AIBlackboard;
	UPROPERTY(EditAnywhere)
	UBehaviorTree* BehaviourTree;
    UPROPERTY()
	UBlackboardComponent* BlackboardComponent;
    UPROPERTY()
	UNavigationSystemV1* NavigationSystem;
    UPROPERTY()
	APawn* TargetPlayer;

	void UpdateStunCheck();
	void StunPlayer();
	UPROPERTY()
	ABall* TargetBall;

	UPROPERTY(EditAnywhere)
	float ShootDistanceThreshold = 3000.0f;

	UFUNCTION()
	void CheckAndShootBall();
};
