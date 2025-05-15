// Fill out your copyright notice in the Description page of Project Settings.

#include "JumpPad.h"
#include "Components/BoxComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "PhysicsEngine/PhysicsConstraintComponent.h"
#include "TimerManager.h"
#include "Engine/World.h"

// Constructor
AJumpPad::AJumpPad()
{
	PrimaryActorTick.bCanEverTick = false;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	PadBase = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PadBase"));
	PadBase->SetupAttachment(Root);
	PadBase->SetSimulatePhysics(false);

	PadSurface = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PadSurface"));
	PadSurface->SetupAttachment(Root);
	PadSurface->SetSimulatePhysics(true);
	PadSurface->SetEnableGravity(true); // Enable for proper spring compression
	PadSurface->SetLinearDamping(5.0f);
	PadSurface->SetMassOverrideInKg(NAME_None, 30.f, true);
	PadSurface->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	PadSurface->SetCollisionResponseToAllChannels(ECR_Block);

	SpringConstraint = CreateDefaultSubobject<UPhysicsConstraintComponent>(TEXT("SpringConstraint"));
	SpringConstraint->SetupAttachment(Root);

	TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerBox"));
	TriggerBox->SetupAttachment(Root);
	TriggerBox->SetBoxExtent(FVector(70.f, 70.f, 110.f));
	TriggerBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	TriggerBox->SetCollisionResponseToAllChannels(ECR_Ignore);
	TriggerBox->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
}

void AJumpPad::BeginPlay()
{
	Super::BeginPlay();

	SpringConstraint->SetConstrainedComponents(PadBase, NAME_None, PadSurface, NAME_None);

	// Lock movement in X/Y and allow Z
	SpringConstraint->SetLinearXLimit(ELinearConstraintMotion::LCM_Locked, 0);
	SpringConstraint->SetLinearYLimit(ELinearConstraintMotion::LCM_Locked, 0);
	SpringConstraint->SetLinearZLimit(ELinearConstraintMotion::LCM_Limited, TargetLiftHeight - RestHeight);

	// Allow spring motion on Z
	SpringConstraint->SetLinearPositionDrive(false, false, true);
	SpringConstraint->SetLinearVelocityDrive(false, false, true);
	SpringConstraint->SetLinearDriveParams(250000.f, 5000.f, 0.0f); // Strength, Damping, ForceLimit

	// Prevent wobbling
	SpringConstraint->SetAngularSwing1Limit(EAngularConstraintMotion::ACM_Locked, 0.f);
	SpringConstraint->SetAngularSwing2Limit(EAngularConstraintMotion::ACM_Locked, 0.f);
	SpringConstraint->SetAngularTwistLimit(EAngularConstraintMotion::ACM_Locked, 0.f);

	// Save initial transform
	InitialTransform = PadSurface->GetComponentTransform();

	// Position surface
	PadSurface->SetRelativeLocation(FVector(0, 0, RestHeight));

	// Bind overlap
	TriggerBox->OnComponentBeginOverlap.AddDynamic(this, &AJumpPad::OnOverlapBegin);
}

void AJumpPad::OnOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
                              UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
                              bool bFromSweep, const FHitResult& SweepResult)
{
	ACharacter* Character = Cast<ACharacter>(OtherActor);
	if (Character && Character->GetCharacterMovement())
	{
		// Launch upward
		Character->LaunchCharacter(FVector(0, 0, LaunchStrength), true, true);
		
		// Visually compress spring
		PadSurface->AddImpulse(FVector(0, 0, -3000.f));
		
		// Optional: schedule visual reset
		GetWorld()->GetTimerManager().SetTimer(ResetTimerHandle, this, &AJumpPad::ResetPad, ResetTime);
	}
}

void AJumpPad::ResetPad()
{
	// Reset position & velocity
	PadSurface->SetWorldLocation(FVector(
		PadSurface->GetComponentLocation().X,
		PadSurface->GetComponentLocation().Y,
		RestHeight));
	PadSurface->SetPhysicsLinearVelocity(FVector::ZeroVector);
	PadSurface->SetAllPhysicsPosition(FVector(
		PadSurface->GetComponentLocation().X,
		PadSurface->GetComponentLocation().Y,
		RestHeight));
}