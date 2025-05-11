// Fill out your copyright notice in the Description page of Project Settings.


#include "Ball.h"
#include "Enemy.h"
#include "Kismet/GameplayStatics.h"
#include "DrawDebugHelpers.h"
#include "CollisionQueryParams.h"

// Sets default values
ABall::ABall()
{
	BallMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Ball Mesh"));
    RootComponent = BallMesh;

 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;

}

// Called when the game starts or when spawned
void ABall::BeginPlay()
{
	Super::BeginPlay();
	BallMesh -> SetSimulatePhysics(true);
	BallMesh->OnComponentHit.AddDynamic(this, &ABall::OnHit);

	TArray<AActor*> Enemies;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AEnemy::StaticClass(), Enemies);
	for (int i = 0; i < Enemies.Num(); i++)
	{
		Cast<AEnemy>(Enemies[i])->Ball = this;
	}
}

// Called every frame
void ABall::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

void ABall::OnHit(UPrimitiveComponent* HitComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	FVector NormalImpulse, const FHitResult& Hit)
{
	if (OtherActor && OtherActor != this)
	{
		ACharacter* HitChar = Cast<ACharacter>(OtherActor);
		if (HitChar)
		{
			LastTouch = HitChar;
		}
	}
}

void ABall::ActivatePowerKick(float Radius, float Duration)
{
	bIsPowerKicked = true;
	PowerKickEffectRadius = Radius;
	PowerKickDuration = Duration;
	PowerKickTimeRemaining = Duration;
    
	GetWorld()->GetTimerManager().SetTimer(
		PowerKickTimerHandle, 
		this, 
		&ABall::AffectNearbyEnemies, 
		0.1f,
		true
	);

	GetWorld()->GetTimerManager().SetTimer(
		PowerKickDurationHandle,
		[this]() {
			bIsPowerKicked = false;
			GetWorld()->GetTimerManager().ClearTimer(PowerKickTimerHandle);
		},
		Duration,
		false
	);
}

void ABall::AffectNearbyEnemies()
{
	if (!bIsPowerKicked) return;

	PowerKickTimeRemaining -= 0.1f; // Decrement by timer interval
    
	// Use sphere sweep instead of overlap
	FVector Start = GetActorLocation();
	FVector End = Start; // Same start and end for sphere sweep
	TArray<FHitResult> Hits;
	FCollisionShape Sphere = FCollisionShape::MakeSphere(PowerKickEffectRadius);
    
	GetWorld()->SweepMultiByChannel(
		Hits,
		Start,
		End,
		FQuat::Identity,
		ECC_Pawn, // Changed to match your Kick function
		Sphere
	);

	for (const FHitResult& Hit : Hits)
	{
		if (Hit.GetActor() && Hit.GetActor() != this)
		{
			AEnemy* Enemy = Cast<AEnemy>(Hit.GetActor());
			if (Enemy)
			{
				Enemy->ApplyShockwavePush(3000.f,0.7f,4.0f);
				FVector Direction = Enemy->GetActorLocation() - GetActorLocation();
				Direction.Normalize();
                
				// Scale force by remaining duration (stronger at start)
				float ForceScale = PowerKickTimeRemaining / PowerKickDuration;
				Enemy->GetMesh()->AddImpulse(Direction * 2000.0f * ForceScale); // + FVector::UpVector * 100.0f * ForceScale
			}
		}
	}

	// Visualize effect radius (fades as duration runs out)
	float Alpha = PowerKickTimeRemaining / PowerKickDuration;
	DrawDebugSphere(
		GetWorld(), 
		GetActorLocation(), 
		PowerKickEffectRadius, 
		12, 
		FColor::Orange.WithAlpha(Alpha * 255), 
		false, 
		0.1f
	);
}