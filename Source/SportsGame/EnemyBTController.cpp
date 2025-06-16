// Fill out your copyright notice in the Description page of Project Settings.


#include "EnemyBTController.h"
#include "Ball.h"
#include "Enemy.h"
#include "Goal.h"
#include "SportsGameCharacter.h"
#include "SportsGameState.h"
#include "EngineUtils.h"

AEnemyBTController::AEnemyBTController()
{
	PrimaryActorTick.bCanEverTick = true;
	SightConfiguration = CreateDefaultSubobject<UAISenseConfig_Sight>(TEXT("Sight Configuration"));
	SetPerceptionComponent(*CreateDefaultSubobject<UAIPerceptionComponent>(TEXT("Perception Component")));

	SightConfiguration->SightRadius = SightRadius;
	SightConfiguration->LoseSightRadius = LoseSightRadius;
	SightConfiguration->PeripheralVisionAngleDegrees = FieldOfView;
	SightConfiguration->SetMaxAge(SightAge);

	SightConfiguration->DetectionByAffiliation.bDetectEnemies = true;
	SightConfiguration->DetectionByAffiliation.bDetectFriendlies = true;
	SightConfiguration->DetectionByAffiliation.bDetectNeutrals = true;

	GetPerceptionComponent()->SetDominantSense(*SightConfiguration->GetSenseImplementation());
	GetPerceptionComponent()->ConfigureSense(*SightConfiguration);
}

void AEnemyBTController::BeginPlay()
{
	Super::BeginPlay();
	NavigationSystem = Cast<UNavigationSystemV1>(GetWorld()->GetNavigationSystem());
	UseBlackboard(AIBlackboard, BlackboardComponent);
	RunBehaviorTree(BehaviourTree);
	GetPerceptionComponent()->OnPerceptionUpdated.AddDynamic(this, &AEnemyBTController::OnSensesUpdated);
}

void AEnemyBTController::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if(TargetPlayer)
	{
		BlackboardComponent->SetValueAsVector("PlayerPosition", TargetPlayer->GetActorLocation());
	}
	if (TargetBall)
	{
		BlackboardComponent->SetValueAsVector("BallPosition", TargetBall->GetActorLocation());

		const FVector ToBall = TargetBall->GetActorLocation() - GetPawn()->GetActorLocation();
		const float DistToBall = ToBall.Size();

		if (DistToBall <= 300.f)
		{
			// Check if ball is in front
			FVector ToBallFlat = ToBall;
			ToBallFlat.Z = 0;
			ToBallFlat.Normalize();

			FVector Forward = GetPawn()->GetActorForwardVector();
			Forward.Z = 0;
			Forward.Normalize();

			float Dot = FVector::DotProduct(ToBallFlat, Forward);
			if (Dot > 0.5f) // Ball is generally in front
			{
				BlackboardComponent->SetValueAsBool("ShootBall", true);
			}
		}
	}
}

FRotator AEnemyBTController::GetControlRotation() const
{
	if(GetPawn())
	{
		return FRotator(0, GetPawn()->GetActorRotation().Yaw,0);
	}
	return Super::GetControlRotation();
}

void AEnemyBTController::GenerateNewRandomLocation()
{
	if(NavigationSystem && GetPawn())
	{
		FNavLocation ReturnLocation;
		NavigationSystem->GetRandomReachablePointInRadius(GetPawn()->GetActorLocation(), PatrolDistance, ReturnLocation);
		BlackboardComponent->SetValueAsVector("PatrolPoint", ReturnLocation.Location);
	}
}

void AEnemyBTController::OnSensesUpdated(const TArray<AActor*>& UpdatedActors)
{
	TargetBall = nullptr;
	BlackboardComponent->SetValueAsBool("ChaseBall", false);
	
	TargetPlayer = nullptr;
	BlackboardComponent->SetValueAsBool("ChasePlayer", false);
	for(AActor* Actor : UpdatedActors)
	{
		if(APawn* SensedPawn = Cast<APawn>(Actor))
		{
			if(SensedPawn->IsPlayerControlled())
			{
				TargetPlayer = SensedPawn;
				BlackboardComponent->SetValueAsBool("ChasePlayer", true);
				BlackboardComponent->SetValueAsVector("PlayerPosition", TargetPlayer->GetActorLocation());
			}
		}
		if (ABall* SensedBall = Cast<ABall>(Actor))
		{
			TargetBall = SensedBall;
			BlackboardComponent->SetValueAsBool("ChaseBall", true);
			BlackboardComponent->SetValueAsVector("BallPosition", TargetBall->GetActorLocation());
		}
	}
}

void AEnemyBTController::UpdateStunCheck()
{
	ASportsGameState* GameState = Cast<ASportsGameState>(GetWorld()->GetGameState());
	if (GameState)
	{
		if (GameState->EnemyScore < GameState->PlayerScore)
		{
			if (TargetPlayer && GetPawn())
			{
				if (FVector::Dist(TargetPlayer->GetActorLocation(), GetPawn()->GetActorLocation()) < 100)
				{
					BlackboardComponent->SetValueAsBool("StunPossible", true);
				}
			}
		}
		else
		{
			BlackboardComponent->SetValueAsBool("StunPossible", false);
		}
	}
}

void AEnemyBTController::StunPlayer()
{
	if (TargetPlayer)
	{
		if (Cast<ASportsGameCharacter>(TargetPlayer))
		{
			Cast<ASportsGameCharacter>(TargetPlayer)->StartStun();
		}
	}
}

// Ball shooting logic
void AEnemyBTController::CheckAndShootBall()
{
	if (!TargetBall || !GetPawn()) return;
    
	// Find nearest goal
	AGoal* NearestGoal = nullptr;
	float MinDistanceToGoal = FLT_MAX;
    
	for (TActorIterator<AGoal> It(GetWorld()); It; ++It)
	{
		AGoal* Goal = *It;
		float Dist = FVector::Dist(TargetBall->GetActorLocation(), Goal->GetActorLocation());
		if (Dist < MinDistanceToGoal)
		{
			MinDistanceToGoal = Dist;
			NearestGoal = Goal;
		}
	}

	// If within shooting distance and we have a goal
	if (NearestGoal && MinDistanceToGoal <= ShootDistanceThreshold)
	{
		// Check if ball is in front of enemy
		FVector ToBall = TargetBall->GetActorLocation() - GetPawn()->GetActorLocation();
		ToBall.Z = 0; 
		ToBall.Normalize();
        
		FVector Forward = GetPawn()->GetActorForwardVector();
		Forward.Z = 0;
		Forward.Normalize();
        
		float DotProduct = FVector::DotProduct(ToBall, Forward);
        
		// Only shoot if ball is in front 
		if (DotProduct > 0.5f && BlackboardComponent->GetValueAsBool("ShootBall"))
		{
			// Calculate direction to goal
			FVector ToGoal = (NearestGoal->GetActorLocation() - TargetBall->GetActorLocation()).GetSafeNormal();
            
			// Add upward arc
			FVector CurlDirection = ToGoal + FVector(0.f, 0.f, 0.25f);
			CurlDirection = CurlDirection.GetSafeNormal();
            
			// Apply impulse to ball
			TargetBall->BallMesh->AddImpulse(CurlDirection * 300, NAME_None, true);
			TargetBall->LastTouch = GetPawn(); 
			TargetBall = nullptr;
			BlackboardComponent->SetValueAsBool("ShootBall", false);
			BlackboardComponent->SetValueAsBool("ChaseBall", true);
		}
	}
}