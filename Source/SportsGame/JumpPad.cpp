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
	PrimaryActorTick.bCanEverTick = false; // No need to tick every frame

	// Root scene component (used as the anchor for all others)
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	// Static base that stays still and anchors the physics constraint
	PadBase = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PadBase"));
	PadBase->SetupAttachment(Root);
	PadBase->SetSimulatePhysics(false);	// It doesn't move

	// Movable surface that simulates spring compression
	PadSurface = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PadSurface"));
	PadSurface->SetupAttachment(Root);
	PadSurface->SetSimulatePhysics(true); // Must simulate for physics constraint
	PadSurface->SetEnableGravity(true); // Helps "sink" when force applied
	PadSurface->SetLinearDamping(5.0f); // Prevent infinite bouncing
	PadSurface->SetMassOverrideInKg(NAME_None, 30.f, true); // Set a consistent mass
	PadSurface->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics); // Can collide
	PadSurface->SetCollisionResponseToAllChannels(ECR_Block); // Block other objects

	// Spring-like constraint between base and surface
	SpringConstraint = CreateDefaultSubobject<UPhysicsConstraintComponent>(TEXT("SpringConstraint"));
	SpringConstraint->SetupAttachment(Root);

	// Overlap trigger to detect when something steps onto the pad
	TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerBox"));
	TriggerBox->SetupAttachment(Root);
	TriggerBox->SetBoxExtent(FVector(70.f, 70.f, 110.f)); // Size of trigger zone
	TriggerBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	TriggerBox->SetCollisionResponseToAllChannels(ECR_Ignore);
	TriggerBox->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap); // Only react to characters
}

void AJumpPad::BeginPlay()
{
	Super::BeginPlay();

	// Connect the constraint to both mesh components
	SpringConstraint->SetConstrainedComponents(PadBase, NAME_None, PadSurface, NAME_None);

	// Lock horizontal motion; allow vertical (Z-axis) only
	SpringConstraint->SetLinearXLimit(ELinearConstraintMotion::LCM_Locked, 0);
	SpringConstraint->SetLinearYLimit(ELinearConstraintMotion::LCM_Locked, 0);
	SpringConstraint->SetLinearZLimit(ELinearConstraintMotion::LCM_Limited, TargetLiftHeight - RestHeight);

	// Enable position and velocity drive in Z only
	SpringConstraint->SetLinearPositionDrive(false, false, true);
	SpringConstraint->SetLinearVelocityDrive(false, false, true);
	// Set spring parameters: stiffness, damping, force limit
	SpringConstraint->SetLinearDriveParams(250000.f, 5000.f, 0.0f); 

	// Disable angular rotation entirely (no tilting)
	SpringConstraint->SetAngularSwing1Limit(EAngularConstraintMotion::ACM_Locked, 0.f);
	SpringConstraint->SetAngularSwing2Limit(EAngularConstraintMotion::ACM_Locked, 0.f);
	SpringConstraint->SetAngularTwistLimit(EAngularConstraintMotion::ACM_Locked, 0.f);

	// Move surface to resting position
	PadSurface->SetRelativeLocation(FVector(0, 0, RestHeight));

	// Hook up the overlap detection to the handler function
	TriggerBox->OnComponentBeginOverlap.AddDynamic(this, &AJumpPad::OnOverlapBegin);
}

// Called when something enters the trigger zone
void AJumpPad::OnOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
                              UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
                              bool bFromSweep, const FHitResult& SweepResult)
{
	// Only apply force to characters (player or AI)
	ACharacter* Character = Cast<ACharacter>(OtherActor);
	if (Character && Character->GetCharacterMovement())
	{
		// Launch the character upward
		Character->LaunchCharacter(FVector(0, 0, LaunchStrength), true, true);
		
		// Add downward impulse to pad to simulate spring compression
		PadSurface->AddImpulse(FVector(0, 0, -3000.f));
		
		// Schedule pad to reset to rest height visually after delay
		GetWorld()->GetTimerManager().SetTimer(ResetTimerHandle, this, &AJumpPad::ResetPad, ResetTime);
	}
}

// Called after a delay to visually reset the pad surface position
void AJumpPad::ResetPad()
{
	// Force surface back to original height
	FVector CurrentLocation = PadSurface->GetComponentLocation();
	FVector RestPosition(CurrentLocation.X, CurrentLocation.Y, RestHeight);

	// Move pad surface to desired position
	PadSurface->SetWorldLocation(RestPosition);

	// Stop any existing velocity
	PadSurface->SetPhysicsLinearVelocity(FVector::ZeroVector);

	// Force override position again just in case (sometimes needed with physics)
	PadSurface->SetAllPhysicsPosition(RestPosition);
}