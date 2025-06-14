

#pragma once

#include "NiagaraFunctionLibrary.h"
#include "CoreMinimal.h"
#include "Ball.h"
#include "HitTextUI.h"
#include "InGameUI.h"
#include "PauseMenu.h"
#include "Components/PointLightComponent.h"
#include "GameFramework/Character.h"
#include "Logging/LogMacros.h"
#include "SportsGameCharacter.generated.h"

class AEnemy;
class ABall;
class UInGameUI;
class USpringArmComponent;
class UCameraComponent;
class UInputMappingContext;
class UInputAction;
struct FInputActionValue;

DECLARE_LOG_CATEGORY_EXTERN(LogTemplateCharacter, Log, All);

UCLASS(config=Game)
class ASportsGameCharacter : public ACharacter
{
	GENERATED_BODY()

	/** Camera boom positioning the camera behind the character */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Camera, meta = (AllowPrivateAccess = "true"))
	USpringArmComponent* CameraBoom;

	/** Follow camera */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Camera, meta = (AllowPrivateAccess = "true"))
	UCameraComponent* FollowCamera;
	
	/** MappingContext */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	UInputMappingContext* DefaultMappingContext;

	/** Jump Input Action */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	UInputAction* JumpAction;

	/** Move Input Action */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	UInputAction* MoveAction;

	/** Look Input Action */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	UInputAction* LookAction;

	// Niagara system component for power kick aura
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "VFX", meta = (AllowPrivateAccess = "true"))
	UNiagaraComponent* SprintEffectComponent;

	// Niagara system component for power kick aura
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "VFX", meta = (AllowPrivateAccess = "true"))
	UNiagaraComponent* PowerUpEffectComponent;

	// Material to apply to the overlay mesh during power-up
	UPROPERTY(EditAnywhere)
	UMaterialInterface* OverlayMaterial;

	// Overlay mesh for effects like fire, power aura, etc.
	UPROPERTY(VisibleAnywhere)
	USkeletalMeshComponent* OverlayMesh;

	UPROPERTY(EditAnywhere)
	UPointLightComponent* PlayerLight;

	
public:
	ASportsGameCharacter();
	

protected:

	/** Called for movement input */
	void Move(const FInputActionValue& Value);

	/** Called for looking input */
	void Look(const FInputActionValue& Value);

	virtual void NotifyControllerChanged() override;

	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;


public:
	/** Returns CameraBoom subobject **/
	FORCEINLINE class USpringArmComponent* GetCameraBoom() const { return CameraBoom; }
	/** Returns FollowCamera subobject **/
	FORCEINLINE class UCameraComponent* GetFollowCamera() const { return FollowCamera; }

	UPROPERTY(EditAnywhere)
	float KickOffset = 100;
	UPROPERTY(EditAnywhere)
	float KickPower = 5000;
	UPROPERTY(EditAnywhere)
	float SprintAmount = 500;

	UPROPERTY(EditAnywhere)
	UInputAction* KickAction;
	UPROPERTY(EditAnywhere)
	UInputAction* SprintAction;

	UFUNCTION()
	void Kick();
	UFUNCTION()
	void SprintStart();
	UFUNCTION()
	void SprintEnd();

	UPROPERTY(EditAnywhere)
	UInputAction* UseAction;
	UPROPERTY(EditAnywhere)
	float UseDistance = 1000;
	UFUNCTION()
	void Use();

	UPROPERTY(EditAnywhere)
	float MaxStamina = 100;
	UPROPERTY(EditAnywhere)
	float StaminaRate = 20;
	UPROPERTY(EditAnywhere)
	float StaminaRefreshCooldown = 2;
	UPROPERTY(EditAnywhere)
	float KickCooldown = 0.5;
	UPROPERTY(EditAnywhere)
	TSubclassOf<UInGameUI> InGameUIClass;
	UPROPERTY()
	UInGameUI* InGameUI;
	float CurrentStamina = MaxStamina;
	float CurrentKickTimer = KickCooldown;
	bool bIsSprinting = false;
	bool bIsStaminaRegen = false;
	FTimerHandle StaminaRegenHandle;

	UFUNCTION()
	void StartStaminaRegen();
    virtual void Tick(float DeltaSeconds) override;
    virtual void BeginPlay() override;
    void ReduceStamina(float Amount);

	UPROPERTY(EditAnywhere)
	TSubclassOf<UHitTextUI> HitTextClass;

	void StartStun();
	UFUNCTION()
	void EndStun();
	bool bIsStunned = false;
	FTimerHandle StunHandle;
	
	// =============================
	//        Power Kick System
	// =============================
	
	// Power kick strength and area
	UPROPERTY(EditAnywhere)
	float PowerKickPower = 10000.0f;
	UPROPERTY(EditAnywhere)
	float PowerKickRadius = 300.0f;
	// Power kick state
	UPROPERTY(EditAnywhere)
	bool bHasPowerKick = false;
	// Power kick timer
	float PowerKickRemainingTime = 0.f;
	const float PowerKickTotalTime = 20.f;
	bool bIsPowerKickTimerActive = false;
	FTimerHandle PowerKickTimerHandle;

	// Input action binding for power kick
	UPROPERTY(EditAnywhere)
	UInputAction* PowerKickAction;
	
	// Power Kick Function and Logic
	UFUNCTION()
	void PowerKick();
	UFUNCTION()
	void AcquirePowerKick();
	UFUNCTION()
	void RemovePowerKick();
	
	// Visual effects for power kick
	UPROPERTY(EditAnywhere)
	UPointLightComponent* PowerLight;
	UPROPERTY(EditAnywhere)
	UParticleSystemComponent* PowerParticles;
	UPROPERTY(EditAnywhere)
	UParticleSystem* PowerUpEffect;
	UPROPERTY(EditAnywhere)
	FLinearColor PowerGlowColor = FLinearColor(1.0f, 0.65f, 0.0f, 1.0f);
	UPROPERTY(EditAnywhere)
	TArray<UMaterialInterface*> OriginalMaterials; // Store original materials
	// Add to existing power light variables
	// UPROPERTY(EditAnywhere, Category = "Power Light")
	// FLinearColor PlayerPowerColor = FLinearColor(0.2f, 0.5f, 1.0f); // Light blue

	// // Add to public functions
	// void ActivatePlayerLight(bool bActive);
	
	// =============================
	//     Precision Strike System
	// =============================

	// Strike range and slow motion factor
	UPROPERTY(EditAnywhere)
	float PrecisionStrikeRange = 2500.f;
	UPROPERTY(EditAnywhere)
	float SlowMoFactor = 0.2f;
	// Strike timing and force values
	UPROPERTY(EditAnywhere)
	float StrikeWindow = 10.0f; 
	UPROPERTY(EditAnywhere)
	float MaxStrikeForce = 2500.f;
	UPROPERTY(EditAnywhere)
	float MinStrikeForce = 100.f;
	UPROPERTY(EditAnywhere)
	ABall* PrecisionTargetBall = nullptr;
	bool bInPrecisionMode = false;
	// Sweet spot window for best timing
	UPROPERTY(EditAnywhere)
	float SweetSpotMin = 0.4f;
	UPROPERTY(EditAnywhere)
	float SweetSpotMax = 0.6f;
	float AccuracyMeterValue = 0.0f;
	FTimerHandle PrecisionStrikeTimer;

	
	UPROPERTY(EditAnywhere)
	int CurrentEXP = 0;
    UPROPERTY(EditAnywhere)
	int EXPToLevel = 50;
    UPROPERTY(EditAnywhere)
	float IncreaseMultiplier = 1.5;
    void AddEXP(int EXPToAdd);

	UPROPERTY(EditAnywhere)
	UInputAction* PauseAction;
	UPROPERTY(EditAnywhere)
	TSubclassOf<UPauseMenu> PauseMenuClass;
	UFUNCTION()
	void PauseGame();

	UPROPERTY(EditAnywhere)
	UNiagaraSystem* KickEffectClass;
	
	UPROPERTY(EditAnywhere)
	UNiagaraSystem* SprintEffectClass;

	UPROPERTY(EditAnywhere)
	UNiagaraSystem* PowerUpEffectClass;

	// Time Rewind System
	UPROPERTY(EditAnywhere, Category="Time Rewind")
	float RewindDuration = 5.0f;  
    
	UPROPERTY(EditAnywhere, Category="Time Rewind")
	float RewindRecordInterval = 0.01f;  
    
	UPROPERTY(EditAnywhere, Category="Time Rewind")
	int32 MaxRewindFrames = 100;  
    
	UPROPERTY(EditAnywhere, Category="Time Rewind")
	UInputAction* RewindAction;
    
	// Rewind Data Storage
	struct FRewindData {
		FVector Location;
		FRotator Rotation;
		FVector Velocity;
		float Timestamp;
	};
    
	TArray<FRewindData> CharacterRewindData;
	TMap<ABall*, TArray<FRewindData>> BallRewindData;
	TMap<AEnemy*, TArray<FRewindData>> EnemyRewindData;
    
	// State Tracking
	FTimerHandle RewindRecordTimer;
	bool bIsRewinding = false;
	float RewindStartTime = 0.f;
	bool bWasPhysicsEnabled = false;
    
	// Functions
	UFUNCTION() void StartRewind();
	UFUNCTION() void StopRewind();
	void RecordRewindData();
	void ApplyRewindData(float TargetTime);
	// Add to class variables
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Player Glow")
	UPointLightComponent* LeftFootLight;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Player Glow")
	UPointLightComponent* RightFootLight;

	UPROPERTY(EditAnywhere, Category = "Player Glow")
	FLinearColor PlayerGlowColor = FLinearColor(0.0f, 0.4f, 1.0f); // Blue
};

