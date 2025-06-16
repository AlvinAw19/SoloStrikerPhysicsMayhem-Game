// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "ShootBallTask.generated.h"

/**
 * Behavior Tree Task for making enemy AI shoot the ball
 */
UCLASS()
class SPORTSGAME_API UShootBallTask : public UBTTaskNode
{
	GENERATED_BODY()
public:
	// Main execution function called when task runs in Behavior Tree
	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
};
