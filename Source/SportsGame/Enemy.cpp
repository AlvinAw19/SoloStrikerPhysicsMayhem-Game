// Fill out your copyright notice in the Description page of Project Settings.

#include "Enemy.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "BrainComponent.h"
#include "EnemyBTController.h"
#include "EnemySpawner.h"
#include "Kismet/KismetMathLibrary.h"
#include "Components/CapsuleComponent.h"

// Sets default values
AEnemy::AEnemy()
{
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	// Left foot light
	LeftFootLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("LeftFootLight"));
	LeftFootLight->SetupAttachment(GetMesh(), TEXT("ball_l")); 
	LeftFootLight->SetRelativeLocation(FVector(0, 0, -5));
	LeftFootLight->SetLightColor(EnemyGlowColor);
	LeftFootLight->SetIntensity(3500.f); // Slightly brighter than player
	LeftFootLight->SetAttenuationRadius(150.f);
	LeftFootLight->SetSourceRadius(15.f);
	LeftFootLight->SetCastShadows(false);

	// Right foot light
	RightFootLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("RightFootLight"));
	RightFootLight->SetupAttachment(GetMesh(), TEXT("ball_r"));
	RightFootLight->SetRelativeLocation(FVector(0, 0, -5));
	RightFootLight->SetLightColor(EnemyGlowColor);
	RightFootLight->SetIntensity(3500.f);
	RightFootLight->SetAttenuationRadius(150.f);
	RightFootLight->SetSourceRadius(15.f);
	RightFootLight->SetCastShadows(false);
 	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;
}

// Called when the game starts or when spawned
void AEnemy::BeginPlay()
{
	Super::BeginPlay();
	Player = Cast<ASportsGameCharacter>(GetWorld()->GetFirstPlayerController()->GetPawn());
	Ball = Cast<ABall>(UGameplayStatics::GetActorOfClass(GetWorld(), ABall::StaticClass()));
    GetCharacterMovement()->bOrientRotationToMovement = true;
	// ActivateEnemyLight(true);
	AActor* Spawner = UGameplayStatics::GetActorOfClass(GetWorld(), AEnemySpawner::StaticClass());
	if (Spawner)
	{
		SpawnerBounds = Cast<AEnemySpawner>(Spawner)->SpawnBounds;
	}
}

// Called every frame
void AEnemy::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	float Pulse = 0.6f + FMath::Sin(GetWorld()->GetTimeSeconds() * 2.5f) * 0.4f;
    
	if(LeftFootLight) LeftFootLight->SetIntensity(3500.f * Pulse);
	if(RightFootLight) RightFootLight->SetIntensity(3500.f * Pulse);
}

// Called to bind functionality to input
void AEnemy::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

}


void AEnemy::Ragdoll()
{
    if (Cast<AEnemyBTController>(GetController()))
    {
    	Cast<AEnemyBTController>(GetController())->BrainComponent->PauseLogic("Ragdolling!");
    }
	GetMesh()->SetCollisionProfileName("Ragdoll");
	GetMesh()->SetSimulatePhysics(true);
	GetCapsuleComponent()->SetCollisionProfileName("NoCollision");
	GetWorld()->GetTimerManager().SetTimer(RagdollTimerHandle, this, &AEnemy::StopRagdoll, RagdollTime);
}

void AEnemy::StopRagdoll()
{
	if (SpawnerBounds)
	{
		if (!UKismetMathLibrary::IsPointInBox(GetMesh()->GetComponentLocation(), SpawnerBounds->GetComponentLocation(), SpawnerBounds->GetScaledBoxExtent()))
		{
			if(IcePackClass)
			{
				FVector SpawnLocation = GetActorLocation() + FVector(0,0,50);
				GetWorld()->SpawnActor(IcePackClass, &SpawnLocation);
			}
			Destroy();
			return;
		}
	}
	GetMesh()->SetSimulatePhysics(false);
	GetMesh()->SetCollisionProfileName("CharacterMesh");
	GetCapsuleComponent()->SetWorldLocation(GetMesh()->GetSocketLocation("pelvis"));
	GetMesh()->AttachToComponent(GetCapsuleComponent(), FAttachmentTransformRules::SnapToTargetIncludingScale);
	GetMesh()->SetRelativeLocationAndRotation(FVector(0,0,-88), FRotator(0,-90,0));
	GetCapsuleComponent()->SetCollisionProfileName("Pawn");
	//Increase this is enemy sticking in the ground on un-ragdoll
	AddActorLocalOffset(FVector(0,0,50));
	if (Cast<AEnemyBTController>(GetController()))
	{
		Cast<AEnemyBTController>(GetController())->BrainComponent->ResumeLogic("Moving Again!");
	}
	GetCharacterMovement()->GravityScale = 1;
}

// Pushes the enemy with force and disables gravity briefly for a floating shockwave effect
void AEnemy::ApplyShockwavePush(float ForceStrength, float DisableGravityTime, float InRagdollTime)
{
    if (USkeletalMeshComponent* SkeletalMesh = GetMesh()) // Renamed to SkeletalMesh
    {
		// Enable ragdoll and turn off gravity temporarily
        SkeletalMesh->SetSimulatePhysics(true);
        SkeletalMesh->SetCollisionProfileName("Ragdoll");
        SkeletalMesh->SetEnableGravity(false); // First disable gravity
        
		// Calculate push direction (mostly backwards, slightly upwards)
        FVector PushDirection = -GetActorForwardVector();
        PushDirection.Z += 0.3f; // Slight upward push
        PushDirection.Normalize();
        
		// Apply the impulse force
        SkeletalMesh->AddImpulse(PushDirection * ForceStrength, NAME_None, true);
        
		// Re-enable gravity after delay
        GetWorld()->GetTimerManager().SetTimer(
            GravityTimerHandle,
            [this]() {
                if (GetMesh()) {
                    GetMesh()->SetEnableGravity(true);
                }
            },
            DisableGravityTime,
            false
        );
        
		// Exit ragdoll and return to normal after delay
        GetWorld()->GetTimerManager().SetTimer(
            ShockwaveRagdollTimerHandle,
            [this, InRagdollTime]() {
                if (USkeletalMeshComponent* SkeletalMesh = GetMesh()) 
                {
                    SkeletalMesh->SetSimulatePhysics(false);
                    SkeletalMesh->SetCollisionProfileName("CharacterMesh");
                    SkeletalMesh->AttachToComponent(
                        GetCapsuleComponent(), 
                        FAttachmentTransformRules::SnapToTargetIncludingScale
                    );
                    SkeletalMesh->SetRelativeLocationAndRotation(
                        FVector(0, 0, -88), 
                        FRotator(0, -90, 0)
                    );
                	// Offset to avoid clipping into the ground
                    AddActorLocalOffset(FVector(0, 0, 30));
                }
            },
            InRagdollTime, 
            false
        );
    }
}

void AEnemy::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
	if (Player)
    {
     Player->AddEXP(EXPAmount);
    }

}

// void AEnemy::ActivateEnemyLight(bool bActive)
// {
// 	if (PowerLight)
// 	{
// 		PowerLight->SetIntensity(bActive ? 3000.f : 0.f);
// 		PowerLight->SetLightColor(EnemyPowerColor);
        
// 		// Make light pulse for visual distinction
// 		if (bActive)
// 		{
// 			PowerLight->SetLightFunctionFadeDistance(1000.f);
// 		}
// 	}
// }