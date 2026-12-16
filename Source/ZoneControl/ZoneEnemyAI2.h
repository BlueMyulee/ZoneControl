// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "TimerManager.h"
#include "ZoneEnemyAI2.generated.h"

class UStaticMeshComponent;
class UMaterialInterface;
class AZoneControlCharacter;
class AZonePickupBase;

UCLASS()
class ZONECONTROL_API AZoneEnemyAI2 : public ACharacter
{
	GENERATED_BODY()

public:
	AZoneEnemyAI2();

	virtual void Tick(float DeltaSeconds) override;
	virtual void OnConstruction(const FTransform& Transform) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy Visuals")
	TObjectPtr<UStaticMeshComponent> EnemyBoxMesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy Visuals")
	TObjectPtr<UMaterialInterface> EnemyMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy Stats")
	float MaxHealth = 30.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy Stats")
	float Health = 30.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy Stats")
	float EnemyRespawnDelay = 4.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy AI")
	float DetectionRange = 1200.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy AI")
	float AttackRange = 160.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy AI")
	float AttackDamage = 10.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy AI")
	float AttackCooldown = 1.5f;

	UFUNCTION(BlueprintCallable, Category = "Enemy Stats")
	void ApplyDamageToEnemy(float DamageAmount);

protected:
	float LastAttackTime = -10.f;
	bool bIsDead = false;
	FTimerHandle RespawnTimerHandle;

	void ApplyEnemyMaterial();
	AZoneControlCharacter* FindNearestLivingPlayer() const;
	void TryAttackPlayer(AZoneControlCharacter* TargetPlayer);
	void DieAndDropPickup();
	void RespawnAtPlayerStart();
};