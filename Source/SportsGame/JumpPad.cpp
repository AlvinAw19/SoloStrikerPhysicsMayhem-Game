// Fill out your copyright notice in the Description page of Project Settings.


#include "JumpPad.h"
#include "Enemy.h"
#include "Components/BoxComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

// Sets default values
AJumpPad::AJumpPad()
{
	JumpPadMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("JumpPadMesh"));
	// Spring = CreateDefaultSubobject<UPhysicsConstraintComponent>(TEXT("Spring"));
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	JumpPadMesh -> SetupAttachment(RootComponent);
	// Spring -> SetupAttachment(RootComponent);
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;
	
}

// Called when the game starts or when spawned
void AJumpPad::BeginPlay()
{
	Super::BeginPlay();
	JumpPadInitial = JumpPadMesh -> GetComponentTransform();
	JumpPadMesh -> SetSimulatePhysics(false);
    JumpPadMesh -> SetCollisionObjectType(ECC_GameTraceChannel1);
    JumpPadMesh -> SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Ignore);
    JumpPadMesh -> SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Ignore);
	// Spring->SetLinearZLimit(ELinearConstraintMotion::LCM_Limited, 20.0f);
	// Spring->SetLinearPositionDrive(false, false, true);
	// Spring->SetLinearDriveParams(20000.0f, 150.0f, 0.0f); // strength, damping, force limit
	// Spring->SetLinearPositionTarget(FVector(0.f, 0.f, 300.f));

}

// Called every frame
void AJumpPad::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

void AJumpPad::Interact_Implementation()
{
	IInteractable::Interact_Implementation();

	// Ensure the JumpPad is active
	JumpPadMesh->SetSimulatePhysics(true);
	JumpPadMesh->SetEnableGravity(false);  
	JumpPadMesh->SetPhysicsLinearVelocity(FVector::UpVector * 500.0f);  // <<< CHANGED FROM AddImpulse
	// Define the direction the player is facing
	ACharacter* PlayerCharacter = Cast<ACharacter>(GetWorld()->GetFirstPlayerController()->GetPawn());
	if (PlayerCharacter)
	{
		// Get the player's facing direction (forward vector)
		FVector ForwardDirection = PlayerCharacter->GetActorForwardVector();
        
		// Normalize the direction vector to get a unit vector for the launch
		FVector LaunchDirection = ForwardDirection.GetSafeNormal();

		// Maximum launch speed (set to 1000 to launch far and high)
		float LaunchSpeed = 2000.0f;  // High launch speed for far and high jump

		// Set the angle for the parabolic jump (45 degrees for maximum balance between height and distance)
		float LaunchAngle = 45.0f;  // 45-degree angle provides a balance between height and distance

		// Calculate the vertical velocity component for the parabolic arc
		float LaunchVelocityZ = LaunchSpeed * FMath::Sin(FMath::DegreesToRadians(LaunchAngle));  // Vertical (Z) component

		// Calculate the horizontal velocity component for the parabolic arc
		float LaunchVelocityXY = LaunchSpeed * FMath::Cos(FMath::DegreesToRadians(LaunchAngle)); // Horizontal (XY) component

		// Combine the horizontal and vertical components for the final launch velocity
		FVector LaunchVelocity = LaunchDirection * LaunchVelocityXY + FVector(0, 0, LaunchVelocityZ);

		// Apply the launch velocity to the character
		PlayerCharacter->LaunchCharacter(LaunchVelocity, true, true);
	}

	// Reset the pad visuals after some delay
	GetWorld()->GetTimerManager().SetTimer(JumpPadResetTimer, this, &AJumpPad::ResetJumpPad, ResetTime);
}


void AJumpPad::ResetJumpPad()
{
	JumpPadMesh->AttachToComponent(RootComponent, FAttachmentTransformRules::KeepWorldTransform);
	JumpPadMesh->SetSimulatePhysics(false);
	JumpPadMesh->SetWorldTransform(JumpPadInitial);
}

