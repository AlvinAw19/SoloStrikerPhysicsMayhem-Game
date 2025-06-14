// Copyright Epic Games, Inc. All Rights Reserved.

#include "NiagaraComponent.h"
#include "SportsGameCharacter.h"
#include "Kismet/GameplayStatics.h"
#include "Interactable.h"
#include "Ball.h"
#include "Enemy.h"
#include "Engine/LocalPlayer.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/Controller.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Goal.h"
#include "InputActionValue.h"
#include "Components/PointLightComponent.h"
#include "Particles/ParticleSystemComponent.h"
#include "EngineUtils.h"

DEFINE_LOG_CATEGORY(LogTemplateCharacter);

//////////////////////////////////////////////////////////////////////////
// ASportsGameCharacter

ASportsGameCharacter::ASportsGameCharacter()
{
	// Set size for collision capsule
	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.0f);
		
	// Don't rotate when the controller rotates. Let that just affect the camera.
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	// Configure character movement
	GetCharacterMovement()->bOrientRotationToMovement = true; // Character moves in the direction of input...	
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 500.0f, 0.0f); // ...at this rotation rate

	// Note: For faster iteration times these variables, and many more, can be tweaked in the Character Blueprint
	// instead of recompiling to adjust them
	GetCharacterMovement()->JumpZVelocity = 700.f;
	GetCharacterMovement()->AirControl = 0.35f;
	GetCharacterMovement()->MaxWalkSpeed = 500.f;
	GetCharacterMovement()->MinAnalogWalkSpeed = 20.f;
	GetCharacterMovement()->BrakingDecelerationWalking = 2000.f;
	GetCharacterMovement()->BrakingDecelerationFalling = 1500.0f;

	// Create a camera boom (pulls in towards the player if there is a collision)
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 400.0f; // The camera follows at this distance behind the character	
	CameraBoom->bUsePawnControlRotation = true; // Rotate the arm based on the controller

	// Create a follow camera
	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName); // Attach the camera to the end of the boom and let the boom adjust to match the controller orientation
	FollowCamera->bUsePawnControlRotation = false; // Camera does not rotate relative to arm

	// Note: The skeletal mesh and anim blueprint references on the Mesh component (inherited from Character) 
	// are set in the derived blueprint asset named ThirdPersonCharacter (to avoid direct content references in C++)
	// Create and attach power light
	PowerLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("PowerLight"));
	PowerLight->SetupAttachment(GetMesh());
	PowerLight->SetRelativeLocation(FVector(0, 0, 100)); // Position above character
	PowerLight->SetIntensity(0); // Start with light off
	PowerLight->SetLightColor(PowerGlowColor);
	PowerLight->SetAttenuationRadius(300.f);
	PowerLight->SetCastShadows(false);

	// Create particle system component
	PowerParticles = CreateDefaultSubobject<UParticleSystemComponent>(TEXT("PowerParticles"));
	PowerParticles->SetupAttachment(GetMesh());
	PowerParticles->SetRelativeLocation(FVector(0, 0, 50));
	PowerParticles->bAutoActivate = false;
	
	// Create Niagara component and attach it to the capsule
	SprintEffectComponent = CreateDefaultSubobject<UNiagaraComponent>(TEXT("SprintEffectComponent"));
	SprintEffectComponent->SetupAttachment(GetCapsuleComponent());
	SprintEffectComponent->SetAutoActivate(false); // We will activate it manually

	PowerUpEffectComponent = CreateDefaultSubobject<UNiagaraComponent>(TEXT("PowerKickEffectComponent"));
	PowerUpEffectComponent->SetupAttachment(GetCapsuleComponent());
	PowerUpEffectComponent->SetAutoActivate(false);

	OverlayMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("OverlayMesh"));
	OverlayMesh->SetupAttachment(GetMesh()); // Attach to body
	OverlayMesh->SetLeaderPoseComponent(GetMesh());
	OverlayMesh->SetVisibility(false); // Hide until needed
	OverlayMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision); // Don't interfere

}

//////////////////////////////////////////////////////////////////////////
// Input

void ASportsGameCharacter::NotifyControllerChanged()
{
	Super::NotifyControllerChanged();

	// Add Input Mapping Context
	if (APlayerController* PlayerController = Cast<APlayerController>(Controller))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer()))
		{
			Subsystem->AddMappingContext(DefaultMappingContext, 0);
		}
	}
}

void ASportsGameCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	// Set up action bindings
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent)) {
		
		// Jumping
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);

		// Moving
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ASportsGameCharacter::Move);

		// Looking
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &ASportsGameCharacter::Look);

		EnhancedInputComponent->BindAction(KickAction, ETriggerEvent::Started, this, &ASportsGameCharacter::Kick);
		EnhancedInputComponent->BindAction(SprintAction, ETriggerEvent::Started, this, &ASportsGameCharacter::SprintStart);
		EnhancedInputComponent->BindAction(SprintAction, ETriggerEvent::Completed, this, &ASportsGameCharacter::SprintEnd);

		EnhancedInputComponent->BindAction(UseAction, ETriggerEvent::Started, this, &ASportsGameCharacter::Use);
		// Power Kick
		EnhancedInputComponent->BindAction(PowerKickAction, ETriggerEvent::Started, this, &ASportsGameCharacter::PowerKick);

		EnhancedInputComponent->BindAction(PauseAction, ETriggerEvent::Started, this, &ASportsGameCharacter::PauseGame);

		EnhancedInputComponent->BindAction(RewindAction, ETriggerEvent::Started, this, &ASportsGameCharacter::StartRewind);
		EnhancedInputComponent->BindAction(RewindAction, ETriggerEvent::Completed, this, &ASportsGameCharacter::StopRewind);

	}
	else
	{
		UE_LOG(LogTemplateCharacter, Error, TEXT("'%s' Failed to find an Enhanced Input component! This template is built to use the Enhanced Input system. If you intend to use the legacy system, then you will need to update this C++ file."), *GetNameSafe(this));
	}
}

void ASportsGameCharacter::Kick()
{
	// If we are currently in precision mode and have a valid target ball
	if (bInPrecisionMode && PrecisionTargetBall)
	{
		// Reset time dilation back to normal speed
		UGameplayStatics::SetGlobalTimeDilation(GetWorld(), 1.0f);

		// Clear the timer that ends precision strike mode
		GetWorld()->GetTimerManager().ClearTimer(PrecisionStrikeTimer);

        // Check if accuracy meter value is within the sweet spot
		float StrikePower = (AccuracyMeterValue >= SweetSpotMin && AccuracyMeterValue <= SweetSpotMax)
			? MaxStrikeForce
			: MinStrikeForce;

        // Find the nearest goal to the ball, so we can aim at it
		AGoal* NearestGoal = nullptr;
		float MinDistanceToGoal = FLT_MAX;
		for (TActorIterator<AGoal> It(GetWorld()); It; ++It)
		{
			AGoal* Goal = *It;
			float Dist = FVector::Dist(PrecisionTargetBall->GetActorLocation(), Goal->GetActorLocation());
			if (Dist < MinDistanceToGoal)
			{
				MinDistanceToGoal = Dist;
				NearestGoal = Goal;
			}
		}
		
		// Calculate direction to the nearest goal, or fallback to character's forward vector
		FVector ToGoal = NearestGoal
			? (NearestGoal->GetActorLocation() - PrecisionTargetBall->GetActorLocation()).GetSafeNormal()
			: GetActorForwardVector(); // fallback

        // Add a bit of upward lift to the direction to create an arc in the kick
		FVector CurlDirection = ToGoal + FVector(0.f, 0.f, 0.25f); // Add upward arc
		CurlDirection = CurlDirection.GetSafeNormal();

		// Apply impulse to the ball in the calculated direction multiplied by strike power
		PrecisionTargetBall->BallMesh->AddImpulse(CurlDirection * StrikePower, NAME_None, true);

		// If max strike force was applied, add spin to make the ball curve
		if (StrikePower == MaxStrikeForce){
			FVector SpinAxis = FVector(0.f, 0.f, 1.f); // Spin around vertical
			float CurlStrength = 400.0f; 
			PrecisionTargetBall->BallMesh->AddAngularImpulseInDegrees(SpinAxis * CurlStrength, NAME_None, true);
		}

        // Reset precision mode flags and UI
		bInPrecisionMode = false;
		if (InGameUI)
		{
			InGameUI->UpdateAccuracyBar(0.0f);
			InGameUI->SetAccuracyMeterVisible(false);
		}
		// Clear the target ball pointer now that we kicked it
		PrecisionTargetBall->LastTouch = this;
		PrecisionTargetBall = nullptr;
		return;
	}
	
	// If not in precision mode, check cooldown timer before allowing kick
	if(CurrentKickTimer >= KickCooldown)
	{
		CurrentKickTimer = 0;
		FVector Location = GetActorLocation() + GetActorForwardVector() * KickOffset;
		TArray<FHitResult> Hits;
		FCollisionShape Cube = FCollisionShape::MakeBox(FVector(KickOffset));
		GetWorld()->SweepMultiByChannel(Hits, Location, Location, GetActorQuat(), ECC_WorldDynamic, Cube);
		DrawDebugBox(GetWorld(), Location, Cube.GetExtent(), FColor::Blue);
		TArray<AActor*> HitEnemies;
		for (FHitResult Hit : Hits)
		{
			if (Hit.GetActor() != this)
			{
				ABall* Ball = Cast<ABall>(Hit.GetActor());
				if (Ball)
				{
					Ball->LastTouch = this;

					// Find nearest goal to player for precision strike check
					AGoal* NearestGoal = nullptr;
					float MinDistanceToGoal = FLT_MAX;

					for (TActorIterator<AGoal> It(GetWorld()); It; ++It)
					{
						AGoal* Goal = *It;
						float Dist = FVector::Dist(GetActorLocation(), Goal->GetActorLocation());
						if (Dist < MinDistanceToGoal)
						{
							MinDistanceToGoal = Dist;
							NearestGoal = Goal;
						}
					}
					// Check if ball is near a goal for precision strike
					bool bIsNearGoal = NearestGoal && FVector::Dist(Ball->GetActorLocation(), NearestGoal->GetActorLocation()) <= PrecisionStrikeRange;

					if (bIsNearGoal)
					{
						// Enable precision mode and show accuracy meter UI
						bInPrecisionMode = true;
						if (InGameUI)
						{
							InGameUI->SetAccuracyMeterVisible(true);
						}
						// Set the ball as precision target
						PrecisionTargetBall = Ball;
						// Slow down time for precision strike effect
						UGameplayStatics::SetGlobalTimeDilation(GetWorld(), SlowMoFactor);
						// Set timer to end precision strike mode after window expires
						GetWorld()->GetTimerManager().SetTimer(
							PrecisionStrikeTimer,
							[this]()
							{
								if (!PrecisionTargetBall) return;
								// Restore normal time speed
								UGameplayStatics::SetGlobalTimeDilation(GetWorld(), 1.0f);
								// Reset precision mode
								bInPrecisionMode = false;
								PrecisionTargetBall = nullptr;
							},
							StrikeWindow * SlowMoFactor,
							false
						);
					}
					else
					{
						// Not near goal, so apply a regular kick impulse to the ball
						FVector LaunchDirection = Ball->BallMesh->GetComponentLocation() - GetActorLocation();
						LaunchDirection.Normalize();
						LaunchDirection *= 3;
						LaunchDirection += FVector::UpVector;
						Ball->BallMesh->AddImpulse(LaunchDirection * KickPower);
					}
				}

				
				AEnemy* Enemy = Cast<AEnemy>(Hit.GetActor());
				if (Enemy)
				{
					Enemy->Ragdoll();
					FVector LaunchDirection = Enemy->GetActorLocation() - GetActorLocation();
					LaunchDirection.Normalize();
					LaunchDirection *= 3;
					LaunchDirection += FVector::UpVector;
					Enemy->GetMesh()->AddImpulse(LaunchDirection*KickPower);
					if (!HitEnemies.Contains(Enemy))
					{
						HitEnemies.Add(Enemy);
						if (HitTextClass)
						{
							UHitTextUI* SpawnedHit = Cast<UHitTextUI>(CreateWidget(GetGameInstance(), HitTextClass));
							UGameplayStatics::ProjectWorldToScreen(GetWorld()->GetFirstPlayerController(), Enemy->GetMesh()->GetComponentLocation(), SpawnedHit->CurrentLocation);
							SpawnedHit->HitText->SetText(FText::FromString(SpawnedHit->WordList[FMath::RandRange(0, SpawnedHit->WordList.Num() - 1)]));
							SpawnedHit->TargetLocation += SpawnedHit->CurrentLocation;
							SpawnedHit->AddToViewport();
						}
					}
				}
			}
		}
		if(KickEffectClass)
		{
			UNiagaraComponent* SpawnedEffect = UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), KickEffectClass, GetActorLocation(), GetActorRotation());
			SpawnedEffect->SetColorParameter(FName("User.SpawnColour"), FLinearColor::MakeRandomColor());
		}
	}
}

void ASportsGameCharacter::SprintStart()
{
	if (!bIsSprinting && CurrentStamina > 0)
	{
		GetCharacterMovement()->MaxWalkSpeed += SprintAmount;
		bIsSprinting = true;
		bIsStaminaRegen = false;

		// Activate Sprint VFX
		if (SprintEffectComponent && SprintEffectClass)
		{
			SprintEffectComponent->SetAsset(SprintEffectClass);
			SprintEffectComponent->SetRelativeLocation(FVector(0.f, 0.f, -90.f)); // Position around feet
			SprintEffectComponent->Activate(true);
			UNiagaraComponent* SpawnedEffect = UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), SprintEffectClass, GetActorLocation(), GetActorRotation());
			SpawnedEffect->SetColorParameter(FName("User.HangingParticulatesColor"), FLinearColor::MakeRandomColor());
		}
	}
}


void ASportsGameCharacter::SprintEnd()
{
	if (bIsSprinting)
	{
		GetCharacterMovement()->MaxWalkSpeed -= SprintAmount;
		bIsSprinting = false;

		// Deactivate Sprint VFX
		if (SprintEffectComponent)
		{
			SprintEffectComponent->Deactivate();
		}

		GetWorld()->GetTimerManager().SetTimer(StaminaRegenHandle, this, &ASportsGameCharacter::StartStaminaRegen, StaminaRefreshCooldown);
	}
}


void ASportsGameCharacter::Use()
{
	FVector Start = GetActorLocation();
	FVector End = Start + GetFollowCamera()->GetForwardVector() * UseDistance;

	FHitResult HitData;

	TArray<AActor*> ActorsToIgnore;
	ActorsToIgnore.Add(this);

	FCollisionQueryParams TraceParams;
	TraceParams.bTraceComplex = true;
	TraceParams.bReturnPhysicalMaterial = false;
	TraceParams.AddIgnoredActors(ActorsToIgnore);
	TraceParams.TraceTag = FName("Use Trace Tag");
	GetWorld()->DebugDrawTraceTag = TraceParams.TraceTag;
	bool bSweep = GetWorld()->LineTraceSingleByChannel(HitData, Start, End, ECC_Visibility, TraceParams);
	if (bSweep)
	{
		if (HitData.GetActor())
		{
			UE_LOG(LogTemp, Warning, TEXT("We hit: %s"), *HitData.GetActor()->GetName());
			if (HitData.GetActor()->GetClass()->ImplementsInterface(UInteractable::StaticClass()))
			{
				IInteractable::Execute_Interact(HitData.GetActor());
			}
			else
			{
				UE_LOG(LogTemp, Warning, TEXT("Actor not interactable!"));
			}
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("What happened?!"));
		}
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("Didn't hit an actor!"));
	}
}

void ASportsGameCharacter::StartStaminaRegen()
{
	if (!bIsSprinting)
    {
     bIsStaminaRegen = true;
    }
}

void ASportsGameCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	
	// Update distance-to-goal UI every frame
	InGameUI -> UpdateDistanceValues();
	
	if(bIsSprinting)
    {
		ReduceStamina(StaminaRate * DeltaSeconds);
    }
    if(bIsStaminaRegen)
    {
    	ReduceStamina(-StaminaRate * DeltaSeconds *2);
    }
    if(CurrentKickTimer < KickCooldown)
    {
    	CurrentKickTimer += DeltaSeconds;
    	if(InGameUI)
    	{
    		InGameUI->UpdateValues();
    	}
    }
	// Update the oscillating accuracy bar value
	if (InGameUI)
	{
		float TimeSeconds = GetWorld()->GetTimeSeconds();
		float OscillatingValue = (FMath::Sin(TimeSeconds * 9.f) + 1.f) * 0.5f; // Value oscillates between 0-1
		AccuracyMeterValue = OscillatingValue; // Value to use in Precision Strike
		InGameUI->UpdateAccuracyBar(OscillatingValue); // Update the UI
	}
	
	// Power kick timer countdown and UI update
	if (bIsPowerKickTimerActive)
	{
		PowerKickRemainingTime -= DeltaSeconds;

		if (InGameUI)
		{
			InGameUI->UpdatePowerKickCountdownSlider(PowerKickRemainingTime, PowerKickTotalTime);
		}
		// Power kick expired
		if (PowerKickRemainingTime <= 0.f)
		{
			RemovePowerKick();
		}
	}

	if (bHasPowerKick)
	{
		TArray<AActor*> NearbyActors;
		UGameplayStatics::GetAllActorsWithTag(GetWorld(), FName("Ice"), NearbyActors);

		for (AActor* Actor : NearbyActors)
		{
			if (!Actor) continue;

			if (FVector::Dist(Actor->GetActorLocation(), GetActorLocation()) < 200.f)
			{
				TArray<UStaticMeshComponent*> MeshComponents;
				Actor->GetComponents<UStaticMeshComponent>(MeshComponents);

				for (UStaticMeshComponent* MeshComp : MeshComponents)
				{
					int32 NumMaterials = MeshComp->GetNumMaterials();
					for (int i = 0; i < NumMaterials; i++)
					{
						UMaterialInterface* Mat = MeshComp->GetMaterial(i);
						UMaterialInstanceDynamic* DynMat = Cast<UMaterialInstanceDynamic>(Mat);

						if (!DynMat)
						{
							DynMat = MeshComp->CreateAndSetMaterialInstanceDynamic(i);
						}

						if (DynMat)
						{
							DynMat->SetScalarParameterValue(FName("Frost"), 0.5f); // fire
						}
					}
				}
			}
		}
	}
	if (bIsRewinding)
	{
		float CurrentTime = GetWorld()->GetTimeSeconds();
		float RewindProgress = (CurrentTime - RewindStartTime) / RewindDuration;
        
		if (RewindProgress >= 1.0f)
		{
			StopRewind();
		}
		else
		{
			// Use fixed timestep for smoother rewind
			static const float RewindTickRate = 0.016f; // ~60fps
			static float AccumulatedTime = 0.f;
			AccumulatedTime += DeltaSeconds;
            
			while (AccumulatedTime >= RewindTickRate)
			{
				AccumulatedTime -= RewindTickRate;
				float TargetTime = FMath::Lerp(RewindStartTime, RewindStartTime - RewindDuration, 
											  RewindProgress + (RewindTickRate / RewindDuration));
				ApplyRewindData(TargetTime);
			}
		}
	}
}

void ASportsGameCharacter::BeginPlay()
{
	Super::BeginPlay();
	// ActivatePlayerLight(true);

	// Create and show in-game UI
	if(InGameUIClass)
	{
		InGameUI = Cast<UInGameUI>(CreateWidget(GetGameInstance(), InGameUIClass));
		InGameUI->Player = this;
		InGameUI->UpdateValues();
		InGameUI->AddToViewport();
		InGameUI->SetAccuracyMeterVisible(false);
	}
	OverlayMesh->SetSkeletalMeshAsset(GetMesh()->GetSkeletalMeshAsset());
	GetWorld()->GetTimerManager().SetTimer(RewindRecordTimer, this, &ASportsGameCharacter::RecordRewindData, RewindRecordInterval, true);

}
// void ASportsGameCharacter::ActivatePlayerLight(bool bActive)
// {
// 	if (PowerLight)
// 	{
// 		PowerLight->SetIntensity(bActive ? 3000.f : 0.f);
// 		PowerLight->SetLightColor(PlayerPowerColor);
        
// 		// Optional pulsing effect
// 		if (bActive)
// 		{
// 			PowerLight->SetLightFunctionMaterial(nullptr); // Remove if you had any light functions
// 		}
// 	}
// }

void ASportsGameCharacter::ReduceStamina(float Amount)
{
	CurrentStamina = FMath::Clamp(CurrentStamina - Amount,0, MaxStamina);
	if(CurrentStamina ==0)
	{
		SprintEnd();
	}
	if(CurrentStamina == MaxStamina)
	{
		bIsStaminaRegen = false;
	}
	if(InGameUI)
	{
		InGameUI->UpdateValues();
	}
}

void ASportsGameCharacter::StartStun()
{
	bIsStunned = true;
	GetWorld()->GetTimerManager().SetTimer(StunHandle, this, &ASportsGameCharacter::EndStun, 2);
}

void ASportsGameCharacter::EndStun()
{
	bIsStunned = false;
}

void ASportsGameCharacter::PowerKick()
{
	if (!bHasPowerKick) return;
	// if (PowerUpEffectClass)
	// {
	// 	UNiagaraComponent* PowerUpEffect = UNiagaraFunctionLibrary::SpawnSystemAttached(
	// 		PowerUpEffectClass,
	// 		GetCapsuleComponent(),              // Attach to the Capsule Component
	// 		NAME_None,                          // Or use a custom socket name if needed
	// 		FVector::ZeroVector,                // Offset position
	// 		FRotator::ZeroRotator,              // Offset rotation
	// 		EAttachLocation::SnapToTarget,      // Use component's origin
	// 		true                                // Auto destroy
	// 	);
	// 	if (PowerUpEffect)
	// 	{
	// 		PowerUpEffect->SetColorParameter(FName("User.SpawnColour"), FLinearColor::MakeRandomColor());
	// 	}
	// }


	// Use forward vector to define the hit area in front of player
	FVector Location = GetActorLocation() + GetActorForwardVector() * KickOffset;
	TArray<FHitResult> Hits;
	FCollisionShape Cube = FCollisionShape::MakeBox(FVector(KickOffset));

	// Check for any overlapping actors 
	GetWorld()->SweepMultiByChannel(Hits, Location, Location, GetActorQuat(), ECC_WorldDynamic, Cube);
	DrawDebugBox(GetWorld(), Location, Cube.GetExtent(), FColor::Red);

	for (FHitResult Hit : Hits)
	{
		if (Hit.GetActor() != this)
		{
			// If we hit the ball, apply power kick logic
			ABall* Ball = Cast<ABall>(Hit.GetActor());
			if (Ball)
			{
				Ball->LastTouch = this;
				Ball->ActivatePowerKick(PowerKickRadius, 3.0f); // Special kick effects for 3 sec
				// Launch ball forward with full high force
				FVector LaunchDirection = Ball->BallMesh->GetComponentLocation() - GetActorLocation();
				LaunchDirection.Normalize();
				LaunchDirection *= 3;
				Ball->BallMesh->AddImpulse(LaunchDirection * PowerKickPower);
			}
			// If we hit an enemy, ragdoll and knock them back with upward force
			AEnemy* Enemy = Cast<AEnemy>(Hit.GetActor());
			if (Enemy)
			{
				Enemy->Ragdoll();
				FVector LaunchDirection = Enemy->GetActorLocation() - GetActorLocation();
				LaunchDirection.Normalize();
				LaunchDirection *= 5;
				LaunchDirection += FVector::UpVector * 1.5f;
				Enemy->GetMesh()->AddImpulse(LaunchDirection * PowerKickPower);
			}
		}
	}
}

void ASportsGameCharacter::AcquirePowerKick()
{
	if (!GetMesh()) return;
	// Cache original materials if this is the first time
	if (OriginalMaterials.Num() == 0)
	{
		OriginalMaterials = GetMesh()->GetMaterials();
	}
    
	// Reset timer
	GetWorld()->GetTimerManager().ClearTimer(PowerKickTimerHandle);
    
	bHasPowerKick = true;
	bIsPowerKickTimerActive = true;
	PowerKickRemainingTime = PowerKickTotalTime;

    
	// Apply glow to materials
	for (int32 i = 0; i < OriginalMaterials.Num(); i++)
	{
		UMaterialInstanceDynamic* DynamicMaterial = UMaterialInstanceDynamic::Create(OriginalMaterials[i], this);
		GetMesh()->SetMaterial(i, DynamicMaterial);
		DynamicMaterial->SetVectorParameterValue("GlowColor", PowerGlowColor);
		DynamicMaterial->SetScalarParameterValue("GlowIntensity", 1.0f);
	}
	if (OverlayMaterial && OverlayMesh)
	{
		OverlayMesh->SetMaterial(0, OverlayMaterial); // Fire or glow material
		OverlayMesh->SetMaterial(1, OverlayMaterial); // Fire or glow material
		OverlayMesh->SetVisibility(true);
	}



	// // Trigger VFX and lighting
	PowerLight->SetIntensity(5000.f);
	if (PowerUpEffect) PowerParticles->Activate(true);
	
	if (PowerUpEffectComponent && PowerUpEffectClass)
	{
		if (PowerUpEffectComponent && PowerUpEffectClass)
		{
			PowerUpEffectComponent->SetAsset(PowerUpEffectClass);
			PowerUpEffectComponent->SetColorParameter(FName("User.OrbitColour"), FLinearColor(20.0f, 1.214f, 0.0f, 1.0f));
			PowerUpEffectComponent->Activate(true);
		}
	}
    
	// Set 20-second timer
	GetWorld()->GetTimerManager().SetTimer(
		PowerKickTimerHandle,
		this,
		&ASportsGameCharacter::RemovePowerKick,
		25.0f,
		false
	);
}

void ASportsGameCharacter::RemovePowerKick()
{
	if (!GetMesh()) return;
    
	bHasPowerKick = false;
	bIsPowerKickTimerActive = false;
	// In RemovePowerKick()
	if (PowerUpEffectComponent)
	{
		PowerUpEffectComponent->Deactivate();
	}
	for (int32 i = 0; i < OriginalMaterials.Num(); i++)
	{
		GetMesh()->SetMaterial(i, OriginalMaterials[i]);
	}

	if (OverlayMesh)
	{
		OverlayMesh->SetVisibility(false);
		OverlayMesh->SetMaterial(0, nullptr); // Clear if needed
		OverlayMesh->SetMaterial(1, nullptr); // Clear if needed
	}

    
	// Turn off effects
	PowerLight->SetIntensity(0);
	PowerParticles->Deactivate();
}

void ASportsGameCharacter::AddEXP(int EXPToAdd)
{
	CurrentEXP += EXPToAdd;
	while(CurrentEXP > EXPToLevel)
	{
		CurrentEXP -= EXPToLevel;
		EXPToLevel *= IncreaseMultiplier;
		KickPower *= IncreaseMultiplier;
		MaxStamina *= IncreaseMultiplier;
		ReduceStamina(-MaxStamina);
	}
	InGameUI->UpdateValues();
}

void ASportsGameCharacter::PauseGame()
{
	if(!UGameplayStatics::IsGamePaused(GetWorld()))
	{
		UGameplayStatics::SetGamePaused(GetWorld(), true);
		UPauseMenu* PauseMenu = Cast<UPauseMenu>(CreateWidget(GetGameInstance(),PauseMenuClass));
		if(PauseMenu)
		{
			GetWorld()->GetFirstPlayerController()->SetShowMouseCursor(true);
			GetWorld()->GetFirstPlayerController()->SetInputMode(FInputModeUIOnly());
			PauseMenu->AddToViewport();
		}
	}
}

void ASportsGameCharacter::StartRewind()
{
    if (bIsRewinding || CharacterRewindData.Num() == 0) return;
    
    bIsRewinding = true;
    RewindStartTime = GetWorld()->GetTimeSeconds();

    // Store pre-rewind state
    bWasPhysicsEnabled = GetMesh()->IsSimulatingPhysics();
    PreRewindMovementMode = GetCharacterMovement()->MovementMode;
    PreRewindGravityScale = GetCharacterMovement()->GravityScale;
    bPreRewindAnimUpdate = GetMesh()->bPauseAnims;
    PreRewindAnimTickOption = GetMesh()->VisibilityBasedAnimTickOption;

    // Disable physics and movement
    GetMesh()->SetSimulatePhysics(false);
    GetMesh()->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    GetCharacterMovement()->DisableMovement();
    GetCharacterMovement()->StopMovementImmediately();
    GetCharacterMovement()->SetMovementMode(MOVE_None);
    GetCharacterMovement()->GravityScale = 0.f;
    
    // Pause animation
    GetMesh()->bPauseAnims = true;
    GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
    GetMesh()->PutAllRigidBodiesToSleep();

    // Disable controller input
    if (APlayerController* PC = Cast<APlayerController>(GetController()))
    {
        PC->SetIgnoreMoveInput(true);
    }

    // Pause recording
    GetWorld()->GetTimerManager().PauseTimer(RewindRecordTimer);
}

void ASportsGameCharacter::StopRewind()
{
    if (!bIsRewinding) return;
    
    bIsRewinding = false;

    // Restore physics
    GetMesh()->SetSimulatePhysics(bWasPhysicsEnabled);
    GetMesh()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);

    // Restore movement
    GetCharacterMovement()->SetMovementMode(PreRewindMovementMode);
    GetCharacterMovement()->GravityScale = PreRewindGravityScale;
    GetCharacterMovement()->Velocity = FVector::ZeroVector;
    GetCharacterMovement()->Activate();

    // Restore animation
    GetMesh()->bPauseAnims = bPreRewindAnimUpdate;
    GetMesh()->VisibilityBasedAnimTickOption = PreRewindAnimTickOption;

    // Restore controller input
    if (APlayerController* PC = Cast<APlayerController>(GetController()))
    {
        PC->SetIgnoreMoveInput(false);
    }

    // Position correction
    FHitResult Hit;
    float TraceDistance = 200.f;
    FVector Start = GetActorLocation();
    FVector End = Start - FVector(0, 0, TraceDistance);
    
    if (GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility))
    {
        float HalfHeight = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
        SetActorLocation(Hit.Location + FVector(0, 0, HalfHeight + 2.0f), 
            false, nullptr, ETeleportType::ResetPhysics);
    }

    // Resume recording
    GetWorld()->GetTimerManager().UnPauseTimer(RewindRecordTimer);
}

void ASportsGameCharacter::ApplyRewindData(float TargetTime)
{
	// Player rewind - more robust implementation
	for (int32 i = CharacterRewindData.Num() - 1; i >= 0; i--)
	{
		if (CharacterRewindData[i].Timestamp <= TargetTime)
		{
			const FRewindData& Data = CharacterRewindData[i];
            
			// Order of operations is critical!
			GetCharacterMovement()->StopMovementImmediately();
            
			SetActorRotation(Data.Rotation, ETeleportType::TeleportPhysics);
			SetActorLocation(Data.Location, false, nullptr, ETeleportType::TeleportPhysics);
            
			GetCharacterMovement()->Velocity = Data.Velocity;
			GetCharacterMovement()->UpdateComponentVelocity();
            
			break;
		}
	}
	// Rewind balls - using TMap iterator
	for (auto It = BallRewindData.CreateIterator(); It; ++It)
	{
		ABall* Ball = It->Key;
		TArray<FRewindData>& DataArray = It->Value;
        
		for (int i = DataArray.Num() - 1; i >= 0; i--)
		{
			if (DataArray[i].Timestamp <= TargetTime)
			{
				Ball->SetActorLocationAndRotation(DataArray[i].Location, DataArray[i].Rotation);
				Ball->BallMesh->SetPhysicsLinearVelocity(DataArray[i].Velocity);
				Ball->BallMesh->SetPhysicsAngularVelocityInDegrees(DataArray[i].AngularVelocity);
				break;
			}
		}
	}

	// Rewind enemies - using TMap iterator
	for (auto It = EnemyRewindData.CreateIterator(); It; ++It)
	{
		AEnemy* Enemy = It->Key;
		TArray<FRewindData>& DataArray = It->Value;
        
		for (int i = DataArray.Num() - 1; i >= 0; i--)
		{
			if (DataArray[i].Timestamp <= TargetTime)
			{
				Enemy->SetActorLocationAndRotation(DataArray[i].Location, DataArray[i].Rotation);
				Enemy->GetMesh()->SetPhysicsLinearVelocity(DataArray[i].Velocity);
				Enemy->GetMesh()->SetPhysicsAngularVelocityInDegrees(DataArray[i].AngularVelocity);
				break;
			}
		}
	}
}

void ASportsGameCharacter::Move(const FInputActionValue& Value)
{
	// input is a Vector2D
	FVector2D MovementVector = Value.Get<FVector2D>();

	if (Controller != nullptr && !bIsStunned)
	{
		// find out which way is forward
		const FRotator Rotation = Controller->GetControlRotation();
		const FRotator YawRotation(0, Rotation.Yaw, 0);

		// get forward vector
		const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
	
		// get right vector 
		const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

		// add movement 
		AddMovementInput(ForwardDirection, MovementVector.Y);
		AddMovementInput(RightDirection, MovementVector.X);
	}
}

void ASportsGameCharacter::Look(const FInputActionValue& Value)
{
	// input is a Vector2D
	FVector2D LookAxisVector = Value.Get<FVector2D>();

	if (Controller != nullptr)
	{
		// add yaw and pitch input to controller
		AddControllerYawInput(LookAxisVector.X);
		AddControllerPitchInput(LookAxisVector.Y);
	}
}
