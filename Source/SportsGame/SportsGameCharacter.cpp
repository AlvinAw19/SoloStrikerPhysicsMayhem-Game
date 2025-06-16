// Copyright Epic Games, Inc. All Rights Reserved.

#include "SportsGameCharacter.h"
#include "NiagaraComponent.h"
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

// Constructor - Sets up default properties and components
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
	// Left foot light
	LeftFootLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("LeftFootLight"));
	LeftFootLight->SetupAttachment(GetMesh(), TEXT("ball_l")); // Attach to left foot bone
	LeftFootLight->SetRelativeLocation(FVector(0, 0, -5)); // Slightly below foot
	LeftFootLight->SetLightColor(PlayerGlowColor);
	LeftFootLight->SetIntensity(3000.f);
	LeftFootLight->SetAttenuationRadius(150.f);
	LeftFootLight->SetSourceRadius(15.f);
	LeftFootLight->SetCastShadows(false);

	// Right foot light 
	RightFootLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("RightFootLight"));
	RightFootLight->SetupAttachment(GetMesh(), TEXT("ball_r")); // Attach to right foot bone
	RightFootLight->SetRelativeLocation(FVector(0, 0, -5));
	RightFootLight->SetLightColor(PlayerGlowColor);
	RightFootLight->SetIntensity(3000.f);
	RightFootLight->SetAttenuationRadius(150.f);
	RightFootLight->SetSourceRadius(15.f);
	RightFootLight->SetCastShadows(false);
}

//////////////////////////////////////////////////////////////////////////
// Input

// Called when controller changes - Sets up input mapping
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

// Sets up all input bindings for player actions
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
		// Pause
		EnhancedInputComponent->BindAction(PauseAction, ETriggerEvent::Started, this, &ASportsGameCharacter::PauseGame);
		// Time Rewind
		EnhancedInputComponent->BindAction(RewindAction, ETriggerEvent::Started, this, &ASportsGameCharacter::StartRewind);
		EnhancedInputComponent->BindAction(RewindAction, ETriggerEvent::Completed, this, &ASportsGameCharacter::StopRewind);

	}
	else
	{
		UE_LOG(LogTemplateCharacter, Error, TEXT("'%s' Failed to find an Enhanced Input component! This template is built to use the Enhanced Input system. If you intend to use the legacy system, then you will need to update this C++ file."), *GetNameSafe(this));
	}
}

// Handles kicking logic for both normal and precision kicks
void ASportsGameCharacter::Kick()
{
	// Precision kick mode:
	// - Slows down time when near goal
	// - Uses accuracy meter for shot power
	// - Adds curve to ball trajectory
    
	// Normal kick mode:
	// - Basic kick with cooldown
	// - Can hit balls and enemies
	// - Applies physics impulses
	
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

// Starts sprinting if player has stamina
void ASportsGameCharacter::SprintStart()
{
	// Increases movement speed
	// Activates sprint VFX
	// Begins stamina drain
	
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

// Stops sprinting and starts stamina recovery
void ASportsGameCharacter::SprintEnd()
{
	// Resets movement speed
	// Deactivates sprint VFX
	// Starts stamina regen after cooldown
	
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

// Handles interaction with objects in the world
void ASportsGameCharacter::Use()
{
	// Performs line trace in camera direction
	// Detects interactable objects
	// Calls interact on hit objects
	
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

// Begins stamina regeneration process
void ASportsGameCharacter::StartStaminaRegen()
{
	if (!bIsSprinting)
    {
     bIsStaminaRegen = true;
    }
}

// Main update function called every frame
void ASportsGameCharacter::Tick(float DeltaSeconds)
{
	// Handles:
	// - Footlight pulsing effect
	// - UI distance updates
	// - Stamina management
	// - Kick cooldown
	// - Accuracy meter oscillation
	// - Power kick timer
	// - Ground fire effect during power kick
	// - Time rewind logic
	
	Super::Tick(DeltaSeconds);

	// === Player Glow Light Pulsing ===
	// Make foot lights pulse based on sine wave for visual feedback (during power up)
	float Pulse = 0.7f + FMath::Sin(GetWorld()->GetTimeSeconds() * 2.f) * 0.3f;
	if(LeftFootLight) LeftFootLight->SetIntensity(3000.f * Pulse);
	if(RightFootLight) RightFootLight->SetIntensity(3000.f * Pulse);
	
	// === Update In-Game UI Distance Display ===
	InGameUI -> UpdateDistanceValues();

	// === Stamina Consumption While Sprinting ===
	if(bIsSprinting)
    {
		ReduceStamina(StaminaRate * DeltaSeconds);
    }

	// === Stamina Regeneration ===
    if(bIsStaminaRegen)
    {
    	ReduceStamina(-StaminaRate * DeltaSeconds *2);
    }
	
	// === Kick Cooldown Timer Update ===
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
	
	// === Power Kick: Environmental Ground Interaction ===
	if (bHasPowerKick)
	{
		TArray<AActor*> NearbyActors;
		UGameplayStatics::GetAllActorsWithTag(GetWorld(), FName("Ice"), NearbyActors);

		for (AActor* Actor : NearbyActors)
		{
			if (!Actor) continue;
			
			// If close enough to the player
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
						// If not dynamic, create one
						if (!DynMat)
						{
							DynMat = MeshComp->CreateAndSetMaterialInstanceDynamic(i);
						}
						// Set frostiness to indicate ground on fire
						if (DynMat)
						{
							DynMat->SetScalarParameterValue(FName("Frost"), 0.5f); // fire
						}
					}
				}
			}
		}
	}
	// === Rewind State Update ===
	if (bIsRewinding) {

		// Determine how far into the rewind we are
		float RewindProgress = (GetWorld()->GetTimeSeconds() - RewindStartTime) / RewindDuration;

		// If done, stop rewind
		if (RewindProgress >= 1.0f) {
			StopRewind();
		} else {
			// Compute target rewind timestamp using linear interpolation
			float TargetTime = FMath::Lerp(
				RewindStartTime, 
				RewindStartTime - RewindDuration, 
				RewindProgress
			);
			// Move player, enemies, and ball back to that point in time
			ApplyRewindData(TargetTime);
		}
	}
}

// Initial setup when game begins
void ASportsGameCharacter::BeginPlay()
{
	Super::BeginPlay();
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
	// Start recording rewind data periodically
	GetWorld()->GetTimerManager().SetTimer(
		RewindRecordTimer, 
		this, 
		&ASportsGameCharacter::RecordRewindData, 
		RewindRecordInterval, 
		true
	);
}

// Modifies stamina value (positive or negative)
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

// Temporarily stuns the player
void ASportsGameCharacter::StartStun()
{
	bIsStunned = true;
	GetWorld()->GetTimerManager().SetTimer(StunHandle, this, &ASportsGameCharacter::EndStun, 2);
}


// Ends player stun state
void ASportsGameCharacter::EndStun()
{
	bIsStunned = false;
}

// Power kick ability
void ASportsGameCharacter::PowerKick()
{
	// Only works when power-up is active
	// Stronger than normal kick
	// Affects larger area
	// Special effects on ball/enemies
	
	if (!bHasPowerKick) return;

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

// Activates power kick ability
void ASportsGameCharacter::AcquirePowerKick()
{
	// Enables power kick state
	// Applies visual effects (glow, particles)
	// Starts countdown timer
	// Caches original materials
	
	if (!GetMesh()) return;
	// Cache original materials if this is the first time
	if (OriginalMaterials.Num() == 0)
	{
		OriginalMaterials = GetMesh()->GetMaterials();
	}
    
	// Reset timer
	GetWorld()->GetTimerManager().ClearTimer(PowerKickTimerHandle);
    
	bHasPowerKick = true;
	// Only reset timer if not loading from save
	if (!bIsPowerKickTimerActive)
	{
		PowerKickRemainingTime = PowerKickTotalTime;
		bIsPowerKickTimerActive = true;
	}

	// Update UI
	if (InGameUI)
	{
		InGameUI->UpdatePowerKickCountdownSlider(PowerKickRemainingTime, PowerKickTotalTime);
	}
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
		OverlayMesh->SetMaterial(0, OverlayMaterial); // Fire material
		OverlayMesh->SetMaterial(1, OverlayMaterial); // Fire material
		OverlayMesh->SetVisibility(true);
	}
	
	// Trigger VFX and lighting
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

// Deactivates power kick ability
void ASportsGameCharacter::RemovePowerKick()
{
	// Clears power kick state
	// Removes visual effects
	// Restores original materials
	
	if (!GetMesh()) return;
	
	// === Clear Power Kick Flags ===
	bHasPowerKick = false;
	bIsPowerKickTimerActive = false;

	// === Stop Niagara Visual Effects ===
	if (PowerUpEffectComponent)
	{
		PowerUpEffectComponent->Deactivate();
	}
	
	// === Restore Original Materials to Mesh ===
	for (int32 i = 0; i < OriginalMaterials.Num(); i++)
	{
		GetMesh()->SetMaterial(i, OriginalMaterials[i]);
	}
	
	// === Hide and Clear Overlay Visual Mesh ===
	if (OverlayMesh)
	{
		OverlayMesh->SetVisibility(false);
		OverlayMesh->SetMaterial(0, nullptr); 
		OverlayMesh->SetMaterial(1, nullptr); 
	}
	
	// === Disable Glow + Fire Effects ===
	PowerLight->SetIntensity(0);
	PowerParticles->Deactivate();
}

// Grants experience points to player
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

// Pauses the game and shows pause menu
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

// Starts time rewind effect
void ASportsGameCharacter::StartRewind() {
	// Begins rewinding player/enemies/ball
	// Freezes current physics
	// Pauses recording new rewind data
	
	if (bIsRewinding || CharacterRewindData.Num() == 0) return;
    
	bIsRewinding = true;
	RewindStartTime = GetWorld()->GetTimeSeconds();
    
	// Store pre-rewind state
	bWasPhysicsEnabled = GetMesh()->IsSimulatingPhysics();
    
	// Disable physics but keep collision
	GetMesh()->SetSimulatePhysics(false);
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    
	// Freeze movement
	GetCharacterMovement()->DisableMovement();
	GetCharacterMovement()->Velocity = FVector::ZeroVector;
    
	// Pause recording
	GetWorld()->GetTimerManager().PauseTimer(RewindRecordTimer);
}

// Stops time rewind effect
void ASportsGameCharacter::StopRewind() {
	// Ends rewind state
	// Restores physics
	// Resumes normal gameplay
	// Resumes recording rewind data
	
	if (!bIsRewinding) return;
    
	bIsRewinding = false;
    
	// Restore physics
	GetMesh()->SetSimulatePhysics(bWasPhysicsEnabled);
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    
	// Restore movement
	GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	GetCharacterMovement()->Velocity = FVector::ZeroVector;
    
	// Snap to ground (anti-sinking)
	FHitResult Hit;
	float TraceDist = GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 10.0f;
	if (GetWorld()->LineTraceSingleByChannel(
		Hit, 
		GetActorLocation(), 
		GetActorLocation() - FVector(0,0,TraceDist), 
		ECC_Visibility
	)) {
		SetActorLocation(Hit.Location + FVector(0,0,TraceDist), false, nullptr, ETeleportType::TeleportPhysics);
	}
    
	// Resume recording
	GetWorld()->GetTimerManager().UnPauseTimer(RewindRecordTimer);
}

// Moves player back to recorded state at TargetTime
void ASportsGameCharacter::ApplyRewindData(float TargetTime)
{
    // --- 1. Rewind PLAYER ---
    for (int32 i = CharacterRewindData.Num() - 1; i >= 0; i--)
    {
        if (CharacterRewindData[i].Timestamp <= TargetTime)
        {
            const FRewindData& Data = CharacterRewindData[i];
            
            // 1. Stop movement first
            GetCharacterMovement()->StopMovementImmediately();
            
            // 2. Teleport (NOT interpolate) to prevent sinking
            SetActorLocationAndRotation(
                Data.Location,
                Data.Rotation,
                false, nullptr,
                ETeleportType::TeleportPhysics  // Ensures collision updates
            );
            
            // 3. Force velocity update
            GetCharacterMovement()->Velocity = Data.Velocity;
            GetCharacterMovement()->UpdateComponentVelocity();
            
            break;
        }
    }

    // --- 2. Rewind BALLS ---
    for (auto& BallPair : BallRewindData)
    {
        ABall* Ball = BallPair.Key;
        if (!Ball || !IsValid(Ball)) continue;
        
        TArray<FRewindData>& DataArray = BallPair.Value;
        for (int32 i = DataArray.Num() - 1; i >= 0; i--)
        {
            if (DataArray[i].Timestamp <= TargetTime)
            {
                const FRewindData& Data = DataArray[i];
                
                // Only rewind if ball exists and has physics
                if (Ball->BallMesh && Ball->BallMesh->IsSimulatingPhysics())
                {
                    Ball->SetActorLocationAndRotation(Data.Location, Data.Rotation);
                    Ball->BallMesh->SetPhysicsLinearVelocity(Data.Velocity);
                }
                break;
            }
        }
    }

    // --- 3. Rewind ENEMIES ---
    for (auto& EnemyPair : EnemyRewindData)
    {
        AEnemy* Enemy = EnemyPair.Key;
        if (!Enemy || !IsValid(Enemy)) continue;
        
        TArray<FRewindData>& DataArray = EnemyPair.Value;
        for (int32 i = DataArray.Num() - 1; i >= 0; i--)
        {
            if (DataArray[i].Timestamp <= TargetTime)
            {
                const FRewindData& Data = DataArray[i];
                
                if (Enemy->GetMesh())
                {
                    Enemy->SetActorLocationAndRotation(Data.Location, Data.Rotation);
                    Enemy->GetMesh()->SetPhysicsLinearVelocity(Data.Velocity);
                }
                break;
            }
        }
    }
}

// Records current state for time rewind system
void ASportsGameCharacter::RecordRewindData()
{
	// Captures snapshots of:
	// - Player state
	// - All balls in level
	// - All enemies in level
	// Maintains circular buffer of recent states
	// Cleans up old data
	
    if (bIsRewinding) return;

    const float CurrentTime = GetWorld()->GetTimeSeconds();
    const float OldestAllowedTime = CurrentTime - RewindDuration;

    // --- 1. Record PLAYER Data ---
    FRewindData NewPlayerData;
    NewPlayerData.Location = GetActorLocation();
    NewPlayerData.Rotation = GetActorRotation();
    NewPlayerData.Velocity = GetVelocity();
    NewPlayerData.Timestamp = CurrentTime;
    
    CharacterRewindData.Add(NewPlayerData);

    // Remove old player data (both by time and max frames)
    while (CharacterRewindData.Num() > MaxRewindFrames || 
          (CharacterRewindData.Num() > 0 && CharacterRewindData[0].Timestamp < OldestAllowedTime))
    {
        CharacterRewindData.RemoveAt(0);
    }

    // --- 2. Record BALLS ---
    TArray<ABall*> ActiveBalls;
    for (TActorIterator<ABall> It(GetWorld()); It; ++It)
    {
        ABall* Ball = *It;
        if (!Ball || !IsValid(Ball)) continue;
        ActiveBalls.Add(Ball);

        // Get or create data array
        TArray<FRewindData>& BallDataArray = BallRewindData.FindOrAdd(Ball);
        
        FRewindData NewBallData;
        NewBallData.Location = Ball->GetActorLocation();
        NewBallData.Rotation = Ball->GetActorRotation();
        
        if (Ball->BallMesh && Ball->BallMesh->IsSimulatingPhysics())
        {
            NewBallData.Velocity = Ball->BallMesh->GetPhysicsLinearVelocity();
        }
        else
        {
            NewBallData.Velocity = FVector::ZeroVector;
        }
        NewBallData.Timestamp = CurrentTime;
        BallDataArray.Add(NewBallData);

        // Clean old data
        while (BallDataArray.Num() > MaxRewindFrames || 
              (BallDataArray.Num() > 0 && BallDataArray[0].Timestamp < OldestAllowedTime))
        {
            BallDataArray.RemoveAt(0);
        }
    }

    // Remove stale ball entries
    TArray<ABall*> BallsToRemove;
    for (auto& Elem : BallRewindData)
    {
        if (!ActiveBalls.Contains(Elem.Key))
        {
            BallsToRemove.Add(Elem.Key);
        }
    }
    for (ABall* Ball : BallsToRemove)
    {
        BallRewindData.Remove(Ball);
    }

    // --- 3. Record ENEMIES ---
    TArray<AEnemy*> ActiveEnemies;
    for (TActorIterator<AEnemy> It(GetWorld()); It; ++It)
    {
        AEnemy* Enemy = *It;
        if (!Enemy || !IsValid(Enemy)) continue;
        ActiveEnemies.Add(Enemy);

        TArray<FRewindData>& EnemyDataArray = EnemyRewindData.FindOrAdd(Enemy);
        
        FRewindData NewEnemyData;
        NewEnemyData.Location = Enemy->GetActorLocation();
        NewEnemyData.Rotation = Enemy->GetActorRotation();
        
        if (Enemy->GetMesh() && Enemy->GetMesh()->IsSimulatingPhysics())
        {
            NewEnemyData.Velocity = Enemy->GetMesh()->GetPhysicsLinearVelocity();
        }
        else
        {
            NewEnemyData.Velocity = FVector::ZeroVector;
        }
        NewEnemyData.Timestamp = CurrentTime;
        EnemyDataArray.Add(NewEnemyData);

        // Clean old data
        while (EnemyDataArray.Num() > MaxRewindFrames || 
              (EnemyDataArray.Num() > 0 && EnemyDataArray[0].Timestamp < OldestAllowedTime))
        {
            EnemyDataArray.RemoveAt(0);
        }
    }

    // Remove stale enemy entries
    TArray<AEnemy*> EnemiesToRemove;
    for (auto& Elem : EnemyRewindData)
    {
        if (!ActiveEnemies.Contains(Elem.Key))
        {
            EnemiesToRemove.Add(Elem.Key);
        }
    }
    for (AEnemy* Enemy : EnemiesToRemove)
    {
        EnemyRewindData.Remove(Enemy);
    }
}

// Handles movement input (WASD/gamepad)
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

// Handles look input (mouse/gamepad)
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
