

#pragma once

#include "CoreMinimal.h"
#include "Ball.h"
#include "HitTextUI.h"
#include "InGameUI.h"
#include "Components/PointLightComponent.h"
#include "GameFramework/Character.h"
#include "Logging/LogMacros.h"
#include "SportsGameCharacter.generated.h"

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

	UPROPERTY(EditAnywhere)
	float PowerKickPower = 10000.0f;
	UPROPERTY(EditAnywhere)
	float PowerKickRadius = 300.0f;
	UPROPERTY(EditAnywhere)
	UInputAction* PowerKickAction;
	UFUNCTION()
	void PowerKick();

	UPROPERTY(EditAnywhere)
	bool bHasPowerKick = false;

	UFUNCTION(BlueprintCallable)
	void AcquirePowerKick();

	UFUNCTION(BlueprintCallable)
	void RemovePowerKick();
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	UPointLightComponent* PowerLight;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	UParticleSystemComponent* PowerParticles;

	UPROPERTY(EditDefaultsOnly, Category = "Power Up")
	UParticleSystem* PowerUpEffect;

	UPROPERTY(EditDefaultsOnly, Category = "Power Up")
	FLinearColor PowerGlowColor = FLinearColor(1.0f, 0.65f, 0.0f, 1.0f);

	FTimerHandle PowerKickTimerHandle;
	UPROPERTY()
	TArray<UMaterialInterface*> OriginalMaterials; // Store original materials
	
	
	UPROPERTY(EditAnywhere, Category="Precision Strike")
	float PrecisionStrikeRange = 8000.f;
	bool bPrecisionStrikeTriggered;
	UPROPERTY(EditAnywhere, Category="Precision Strike")
	float SlowMoFactor = 0.2f;
	UPROPERTY(EditAnywhere, Category="Precision Strike")
	float StrikeWindow = 10.0f; // Real-time seconds
	UPROPERTY(EditAnywhere, Category="Precision Strike")
	float MaxStrikeForce = 2000.f;
	UPROPERTY(EditAnywhere, Category="Precision Strike")
	float MinStrikeForce = 10.f;
	UPROPERTY(EditAnywhere, Category="Precision Strike")
	FVector GoalLocation = FVector(-520.0f, 1750.0f, 1250.0f); // goal position

	FTimerHandle PrecisionStrikeTimer;
	FVector SelectedTargetPoint;
	bool bInPrecisionMode = false;

	UPROPERTY()
	ABall* PrecisionTargetBall = nullptr;
	
	UPROPERTY(EditAnywhere, Category = "Precision Strike")
	float SweetSpotMin = 0.45f;

	UPROPERTY(EditAnywhere, Category = "Precision Strike")
	float SweetSpotMax = 0.55f;

	UPROPERTY(EditAnywhere, Category = "Precision Strike")
	float AccuracyOscillationSpeed = 1.5f; // seconds to go from 0 to 1 and back

	bool bAccuracyMeterActive = false;
	bool bAccuracyMeterIncreasing = true;
	float AccuracyMeterValue = 0.0f;
	
	
	// UPROPERTY(EditAnywhere)
 //     int CurrentEXP =0
 //    ;
 //    UPROPERTY
 //    (EditAnywhere
 //    )
 //     int EXPToLevel = 50
 //    ;
 //    UPROPERTY
 //    (EditAnywhere
 //    )
 //     float IncreaseMultiplier = 1.5
 //    ;
 //    void AddEXP
 //    (int EXPToAdd);
};

