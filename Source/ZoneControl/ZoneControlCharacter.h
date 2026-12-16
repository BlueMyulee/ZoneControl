#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Logging/LogMacros.h"
#include "TimerManager.h"
#include "ZoneControlCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UInputAction;
class UAnimMontage;
class UParticleSystemComponent;
class UPointLightComponent;
struct FInputActionValue;

DECLARE_LOG_CATEGORY_EXTERN(LogTemplateCharacter, Log, All);

UCLASS()
class AZoneControlCharacter : public ACharacter
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	USpringArmComponent* CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	UCameraComponent* FollowCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Death", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UParticleSystemComponent> DeathParticleComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Death", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UPointLightComponent> DeathBeaconLight;

protected:
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* JumpAction;

	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* MoveAction;

	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* LookAction;

	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* MouseLookAction;

	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* ShoveAction;

	float LastShoveTime = -10.0f;

	FTimerHandle RespawnTimerHandle;

	void BeginDeathSequence();
	void TickRespawnCountdown();
	void SetPlayerDisabled(bool bDisabled);
	void UpdateDeathVisuals(bool bDead);

public:
	AZoneControlCharacter();

	UFUNCTION(BlueprintCallable, Category = "Input")
	virtual void DoMove(float Right, float Forward);

	UFUNCTION(BlueprintCallable, Category = "Input")
	virtual void DoLook(float Yaw, float Pitch);

	UFUNCTION(BlueprintCallable, Category = "Input")
	virtual void DoJumpStart();

	UFUNCTION(BlueprintCallable, Category = "Input")
	virtual void DoJumpEnd();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	TObjectPtr<UAnimMontage> ShoveMontage;

	UFUNCTION(BlueprintCallable, Category = "Combat")
	void Shove();

	UFUNCTION(Server, Reliable)
	void Server_Shove();

	UFUNCTION(NetMulticast, Reliable)
	void Multicast_PlayShoveFX();

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Stats")
	float MaxHealth = 50.f;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Stats")
	float Health = 20.f;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Stats")
	int32 Lives = 1;

	UPROPERTY(ReplicatedUsing = OnRep_IsDead, BlueprintReadOnly, Category = "Stats")
	bool bIsDead = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Stats")
	float RespawnCountdownRemaining = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float RespawnDelay = 3.0f;

	UFUNCTION()
	void OnRep_IsDead();

	UFUNCTION(BlueprintCallable, Category = "Stats")
	void ApplyDamageToPlayer(float DamageAmount);

	UFUNCTION(BlueprintCallable, Category = "Match")
	void RequestRoundReset();

	UFUNCTION(Server, Reliable)
	void ServerRequestRoundReset();

	void RespawnPlayer();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);
};