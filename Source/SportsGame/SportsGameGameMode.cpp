// Copyright Epic Games, Inc. All Rights Reserved.

#include "SportsGameGameMode.h"
#include "SportsGameCharacter.h"
#include "SportsGameGameInstance.h"
#include "Trapdoor.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

ASportsGameGameMode::ASportsGameGameMode()
{
	// set default pawn class to our Blueprinted character
	static ConstructorHelpers::FClassFinder<APawn> PlayerPawnBPClass(TEXT("/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter"));
	if (PlayerPawnBPClass.Class != NULL)
	{
		DefaultPawnClass = PlayerPawnBPClass.Class;
	}
}

void ASportsGameGameMode::BeginPlay()
{
	Super::BeginPlay();
	GetWorld()->GetFirstPlayerController()->SetInputMode(FInputModeGameOnly());
	GetWorld()->GetFirstPlayerController()->SetShowMouseCursor(false);
	GetWorld()->OnWorldBeginPlay.AddUObject(this, &ASportsGameGameMode::PostBeginPlay);
}

// Saves all relevant game state to the save game object
void ASportsGameGameMode::Save(USportsGameSaveGame* SaveGame)
{
	ASportsGameCharacter* PlayerCharacter = Cast<ASportsGameCharacter>(GetWorld()->GetFirstPlayerController()->GetPawn());
	if (PlayerCharacter && SaveGame)
	{
		// Basic player stats
		SaveGame->PlayerPosition = PlayerCharacter->GetActorLocation();
		SaveGame->PlayerRotation = PlayerCharacter->GetActorRotation();
		SaveGame->PlayerCurrentStamina = PlayerCharacter->CurrentStamina;
		SaveGame->PlayerMaxStamina = PlayerCharacter->MaxStamina;
		SaveGame->PlayerKickPower = PlayerCharacter->KickPower;
		SaveGame->PlayerCurrentEXP = PlayerCharacter->CurrentEXP;
		SaveGame->PlayerEXPToLevel = PlayerCharacter->EXPToLevel;
		SaveGame->PlayerCurrentKickCooldown = PlayerCharacter->CurrentKickTimer;

		// Save all enemy states
		TArray<AActor*> Enemies;
		UGameplayStatics::GetAllActorsOfClass(GetWorld(), AEnemy::StaticClass(), Enemies);
		for (int i = 0; i < Enemies.Num(); i++)
		{
			AEnemy* CurrentEnemy = Cast<AEnemy>(Enemies[i]);
			SaveGame->EnemyLocations.Add(CurrentEnemy->GetActorLocation());
			SaveGame->EnemyRotations.Add(CurrentEnemy->GetActorRotation());
			SaveGame->EnemyRagdollStates.Add(CurrentEnemy->GetMesh()->GetCollisionProfileName() == "Ragdoll");
			SaveGame->EnemyMeshLocations.Add(CurrentEnemy->GetMesh()->GetComponentLocation());
			SaveGame->EnemyMeshVelocities.Add(CurrentEnemy->GetMesh()->GetComponentVelocity());
		}
		// Save power kick ability state
		SaveGame->PowerKickTotalTimeSaved = PlayerCharacter->PowerKickTotalTime;
		SaveGame->bHasPowerKickSaved = PlayerCharacter->bHasPowerKick;
		SaveGame->PowerKickRemainingTimeSaved = PlayerCharacter->PowerKickRemainingTime;
		SaveGame->PowerGlowColorSaved = PlayerCharacter->PowerGlowColor;
		SaveGame->bIsPowerKickTimerActiveSaved = PlayerCharacter->bIsPowerKickTimerActive;
	}

	// Save game score state
	ASportsGameState* SportsGameGameState = GetGameState<ASportsGameState>();
	if(SportsGameGameState && SaveGame)
	{
		SaveGame->SavedPlayerScore = SportsGameGameState->PlayerScore;
		SaveGame->SavedEnemyScore = SportsGameGameState->EnemyScore;
	}

    // Save ball state
	TArray<AActor*> Balls;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), ABall::StaticClass(), Balls);
	if(Balls.Num() > 0 && SaveGame)
	{
		ABall* Ball = Cast<ABall>(Balls[0]); 
		if(Ball)
		{
			SaveGame->BallLocation = Ball->GetActorLocation();
			SaveGame->BallVelocity = Ball->BallMesh->GetPhysicsLinearVelocity();
			SaveGame->bBallIsPowerKicked = Ball->bIsPowerKicked;
			SaveGame->BallPowerKickTimeRemaining = Ball->PowerKickTimeRemaining;
		}
	}

	// Save trapdoor states
	TArray<AActor*> Trapdoors;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), ATrapdoor::StaticClass(), Trapdoors);
	for(AActor* TrapdoorActor : Trapdoors)
	{
		ATrapdoor* Trapdoor = Cast<ATrapdoor>(TrapdoorActor);
		if(Trapdoor)
		{
			SaveGame->TrapdoorLeftDoorTransforms.Add(Trapdoor->LeftDoor->GetComponentTransform());
			SaveGame->TrapdoorRightDoorTransforms.Add(Trapdoor->RightDoor->GetComponentTransform());
			SaveGame->TrapdoorPhysicsStates.Add(Trapdoor->LeftDoor->IsSimulatingPhysics());
		}
	}
	
    // Save ground material states
	TArray<AActor*> GroundActors;
	UGameplayStatics::GetAllActorsWithTag(GetWorld(), FName("Ice"), GroundActors); // Get all ice-able ground
    
	for (AActor* GroundActor : GroundActors)
	{
		SaveGame->GroundActorTransforms.Add(GroundActor->GetTransform());
    
		// Save the frost value from the material
		float FrostValue = 0.0f; // Default to no frost
		TArray<UStaticMeshComponent*> MeshComponents;
		GroundActor->GetComponents<UStaticMeshComponent>(MeshComponents);
    
		for (UStaticMeshComponent* MeshComp : MeshComponents)
		{
			for (int32 i = 0; i < MeshComp->GetNumMaterials(); i++)
			{
				UMaterialInstanceDynamic* DynMat = Cast<UMaterialInstanceDynamic>(MeshComp->GetMaterial(i));
				if (DynMat && DynMat->GetScalarParameterValue(FName("Frost"), FrostValue))
				{
					break; 
				}
			}
		}
    
		SaveGame->GroundFrostValues.Add(FrostValue);
	}
}

// Loads all game state from the save game object
void ASportsGameGameMode::Load(USportsGameSaveGame* LoadedGame)
{
	// Load player state
	ASportsGameCharacter* PlayerCharacter = Cast<ASportsGameCharacter>(GetWorld()->GetFirstPlayerController()->GetPawn());
    if (PlayerCharacter && LoadedGame)
    {
    	// Basic player stats
	     PlayerCharacter->SetActorLocationAndRotation(LoadedGame->PlayerPosition, LoadedGame->PlayerRotation);
	     PlayerCharacter->KickPower = LoadedGame->PlayerKickPower;
	     PlayerCharacter->CurrentStamina = LoadedGame->PlayerCurrentStamina;
	     PlayerCharacter->MaxStamina = LoadedGame->PlayerMaxStamina;
	     PlayerCharacter->CurrentEXP = LoadedGame->PlayerCurrentEXP;
	     PlayerCharacter->EXPToLevel = LoadedGame->PlayerEXPToLevel;
    	 PlayerCharacter->CurrentKickTimer = LoadedGame->PlayerCurrentKickCooldown;
	     PlayerCharacter->InGameUI->UpdateValues();

    	// Load enemy states
	     for (int i = 0; i < LoadedGame->EnemyLocations.Num(); i++)
	     {
		     FActorSpawnParameters SpawnParameters;
		     SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		     AEnemy* SpawnedEnemy = Cast<AEnemy>(GetWorld()->SpawnActor(EnemyClass, nullptr, nullptr, SpawnParameters));
		     if (SpawnedEnemy)
		     {
			     SpawnedEnemy->SetActorLocationAndRotation(LoadedGame->EnemyLocations[i], LoadedGame->EnemyRotations[i]);
			     if (LoadedGame->EnemyRagdollStates[i])
			     {
				     SpawnedEnemy->Ragdoll();
				     SpawnedEnemy->GetCharacterMovement()->GravityScale = 0;
				     SpawnedEnemy->GetMesh()->SetWorldLocation(LoadedGame->EnemyMeshLocations[i],false, nullptr, ETeleportType::TeleportPhysics);
				     SpawnedEnemy->GetMesh()->SetAllPhysicsLinearVelocity(LoadedGame->EnemyMeshVelocities[i], true);
			     }
		     }
		}
    	
        // Load power kick ability state
    	if (LoadedGame->bHasPowerKickSaved)
    	{
    		PlayerCharacter->bHasPowerKick = true;
    		PlayerCharacter->PowerKickTotalTime = LoadedGame->PowerKickTotalTimeSaved;
    		PlayerCharacter->PowerKickRemainingTime = LoadedGame->PowerKickRemainingTimeSaved;
    		PlayerCharacter->PowerGlowColor = LoadedGame->PowerGlowColorSaved;
    		PlayerCharacter->bIsPowerKickTimerActive = LoadedGame->bIsPowerKickTimerActiveSaved;

    		// Reactivate effects first
    		PlayerCharacter->AcquirePowerKick();

    		// Then handle timer
    		if (PlayerCharacter->PowerKickRemainingTime > 0)
    		{
    			PlayerCharacter->GetWorld()->GetTimerManager().ClearTimer(PlayerCharacter->PowerKickTimerHandle);
    			PlayerCharacter->GetWorld()->GetTimerManager().SetTimer(
					PlayerCharacter->PowerKickTimerHandle,
					PlayerCharacter,
					&ASportsGameCharacter::RemovePowerKick,
					PlayerCharacter->PowerKickRemainingTime,
					false
				);
    		}

            // Update UI
    		if (PlayerCharacter->InGameUI)
    		{
    			PlayerCharacter->InGameUI->UpdatePowerKickCountdownSlider(
					PlayerCharacter->PowerKickRemainingTime,
					PlayerCharacter->PowerKickTotalTime
				);
    		}
    	}
    }

	// Load game score state
	ASportsGameState* SportsGameGameState = GetGameState<ASportsGameState>();
	if(SportsGameGameState)
	{
		SportsGameGameState->PlayerScore = LoadedGame->SavedPlayerScore;
		SportsGameGameState->EnemyScore = LoadedGame->SavedEnemyScore;
    
		// Update UI 
		if(PlayerCharacter && PlayerCharacter->InGameUI)
		{
			PlayerCharacter->InGameUI->UpdateValues();
		}
	}

	// Load trapdoor states
	TArray<AActor*> Trapdoors;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), ATrapdoor::StaticClass(), Trapdoors);
	for(int32 i = 0; i < Trapdoors.Num() && i < LoadedGame->TrapdoorLeftDoorTransforms.Num(); i++)
	{
		ATrapdoor* Trapdoor = Cast<ATrapdoor>(Trapdoors[i]);
		if(Trapdoor)
		{
			// Reset any active timers
			Trapdoor->GetWorld()->GetTimerManager().ClearTimer(Trapdoor->ResetTimerHandle);
        
			// Restore physics state
			Trapdoor->LeftDoor->SetSimulatePhysics(LoadedGame->TrapdoorPhysicsStates[i]);
			Trapdoor->RightDoor->SetSimulatePhysics(LoadedGame->TrapdoorPhysicsStates[i]);
        
			// Restore transforms
			if(!LoadedGame->TrapdoorPhysicsStates[i])
			{
				Trapdoor->LeftDoor->SetWorldTransform(LoadedGame->TrapdoorLeftDoorTransforms[i]);
				Trapdoor->RightDoor->SetWorldTransform(LoadedGame->TrapdoorRightDoorTransforms[i]);
			}
			else
			{
				// If physics was active, just set location/rotation but keep physics
				Trapdoor->LeftDoor->SetWorldLocationAndRotation(
					LoadedGame->TrapdoorLeftDoorTransforms[i].GetLocation(),
					LoadedGame->TrapdoorLeftDoorTransforms[i].GetRotation()
				);
				Trapdoor->RightDoor->SetWorldLocationAndRotation(
					LoadedGame->TrapdoorRightDoorTransforms[i].GetLocation(),
					LoadedGame->TrapdoorRightDoorTransforms[i].GetRotation()
				);
			}
		}
	}

    // Load ball state
	TArray<AActor*> Balls;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), ABall::StaticClass(), Balls);
	if(Balls.Num() > 0 && LoadedGame)
	{
		ABall* Ball = Cast<ABall>(Balls[0]); // Assuming there's only one ball
		if(Ball)
		{
			Ball->SetActorLocation(LoadedGame->BallLocation);
			Ball->BallMesh->SetPhysicsLinearVelocity(LoadedGame->BallVelocity);
			Ball->bIsPowerKicked = LoadedGame->bBallIsPowerKicked;
			Ball->PowerKickTimeRemaining = LoadedGame->BallPowerKickTimeRemaining;
        
			// Handle power kick state 
			if(Ball->bIsPowerKicked && Ball->PowerKickTimeRemaining > 0)
			{
				// Restart the power kick effect
				Ball->GetWorld()->GetTimerManager().SetTimer(
					Ball->PowerKickTimerHandle, 
					Ball, 
					&ABall::AffectNearbyEnemies, 
					0.1f, 
					true 
				);
            
				// Set timer to end the power kick
				Ball->GetWorld()->GetTimerManager().SetTimer(
					Ball->PowerKickDurationHandle, 
					[Ball]() {
						Ball->bIsPowerKicked = false;
						Ball->GetWorld()->GetTimerManager().ClearTimer(Ball->PowerKickTimerHandle);
					},
					Ball->PowerKickTimeRemaining,
					false 
				);
			}
		}
	}
	
    // Load ground material states
	TArray<AActor*> GroundActors;
	UGameplayStatics::GetAllActorsWithTag(GetWorld(), FName("Ice"), GroundActors);

	for (int32 i = 0; i < GroundActors.Num() && i < LoadedGame->GroundActorTransforms.Num(); i++)
	{
		AActor* GroundActor = GroundActors[i];
		GroundActor->SetActorTransform(LoadedGame->GroundActorTransforms[i]);
    
		if (LoadedGame->GroundFrostValues.IsValidIndex(i))
		{
			float FrostValue = LoadedGame->GroundFrostValues[i];
			
			// Apply frost value to all materials on ground actor
			TArray<UStaticMeshComponent*> MeshComponents;
			GroundActor->GetComponents<UStaticMeshComponent>(MeshComponents);
        
			for (UStaticMeshComponent* MeshComp : MeshComponents)
			{
				for (int32 j = 0; j < MeshComp->GetNumMaterials(); j++)
				{
					UMaterialInterface* MatInterface = MeshComp->GetMaterial(j);
					UMaterialInstanceDynamic* DynMat = Cast<UMaterialInstanceDynamic>(MatInterface);
                
					if (!DynMat)
					{
						DynMat = MeshComp->CreateAndSetMaterialInstanceDynamic(j);
					}
                
					if (DynMat)
					{
						DynMat->SetScalarParameterValue(FName("Frost"), FrostValue);
					}
				}
			}
		}
	}
}

// Called after BeginPlay to handle save game loading
void ASportsGameGameMode::PostBeginPlay()
{
	USportsGameGameInstance* GameInstance = Cast<USportsGameGameInstance>(GetGameInstance());
	if(GameInstance)
	{
		if(GameInstance->bLoadSave)
		{
			USportsGameSaveGame* LoadedGame = Cast<USportsGameSaveGame>(UGameplayStatics::LoadGameFromSlot("TestSave",0));
			if(LoadedGame)
			{
				Load(LoadedGame);
			}
		}
	}
}
