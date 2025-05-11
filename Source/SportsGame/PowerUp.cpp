// Fill out your copyright notice in the Description page of Project Settings.


#include "PowerUp.h"

#include "SportsGameCharacter.h"

// Sets default values
APowerUp::APowerUp()
{
	PowerUpMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Power Up Mesh"));
	RootComponent = PowerUpMesh;

	CollisionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("CollisionSphere"));
	CollisionSphere->SetupAttachment(RootComponent);
	CollisionSphere->SetSphereRadius(100.f);
	CollisionSphere->SetCollisionProfileName("OverlapAllDynamic");
	
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;

}

// Called when the game starts or when spawned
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

void APowerUp::OnOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (ASportsGameCharacter* Player = Cast<ASportsGameCharacter>(OtherActor))
	{
		Player->AcquirePowerKick();
		Destroy();
	}
}

