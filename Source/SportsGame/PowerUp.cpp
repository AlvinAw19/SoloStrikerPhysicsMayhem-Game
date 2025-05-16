// Fill out your copyright notice in the Description page of Project Settings.


#include "PowerUp.h"

#include "SportsGameCharacter.h"

// Sets default values
APowerUp::APowerUp()
{
	// Create the visual representation of the power-up
	PowerUpMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Power Up Mesh"));
	RootComponent = PowerUpMesh;

	// Create collision sphere that will detect player overlaps
	CollisionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("CollisionSphere"));
	CollisionSphere->SetupAttachment(RootComponent);
	CollisionSphere->SetSphereRadius(100.f);
	CollisionSphere->SetCollisionProfileName("OverlapAllDynamic");
	
	// Power-up doesn't need to tick every frame 
	PrimaryActorTick.bCanEverTick = false;

}

// Called when the game starts
void APowerUp::BeginPlay()
{
	Super::BeginPlay();
	CollisionSphere->OnComponentBeginOverlap.AddDynamic(this, &APowerUp::OnOverlapBegin);
}

// Called every frame
void APowerUp::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

// Triggered when player actor overlaps with the power-up sphere
void APowerUp::OnOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (ASportsGameCharacter* Player = Cast<ASportsGameCharacter>(OtherActor))
	{
		// Apply the effect
		Player->AcquirePowerKick();
		// Remove the power-up from the level after pickup
		Destroy();
	}
}

