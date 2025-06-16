// Fill out your copyright notice in the Description page of Project Settings.


#include "ShootBallTask.h"

#include "EnemyBTController.h"

EBTNodeResult::Type UShootBallTask::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	// Get reference to the Behavior Tree component
	UBehaviorTreeComponent* BTComp = &OwnerComp;
	if (!BTComp) return EBTNodeResult::Failed;

	// Try to get the enemy AI controller that owns this Behavior Tree
	AEnemyBTController* BTController = Cast<AEnemyBTController>(BTComp->GetOwner());
	if (!BTController) return EBTNodeResult::Failed;

	// Execute the ball shooting logic on the enemy controller
	BTController->CheckAndShootBall();
	
	// Return success to indicate task completed
	return EBTNodeResult::Succeeded;
}
