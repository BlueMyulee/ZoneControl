#include "ZoneEnemyAI2.h"
#include "ZoneControlCharacter.h"
#include "ZonePickupBase.h"
#include "Components/StaticMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Materials/MaterialInterface.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerStart.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

AZoneEnemyAI2::AZoneEnemyAI2()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	SetReplicateMovement(true);

	Health = MaxHealth;

	GetCapsuleComponent()->InitCapsuleSize(45.f, 60.f);

	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		MoveComp->bOrientRotationToMovement = true;
		MoveComp->RotationRate = FRotator(0.0f, 450.0f, 0.0f);
		MoveComp->MaxWalkSpeed = 380.f;
	}

	EnemyBoxMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("EnemyBoxMesh"));
	if (EnemyBoxMesh)
	{
		EnemyBoxMesh->SetupAttachment(GetCapsuleComponent());
		EnemyBoxMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		EnemyBoxMesh->SetRelativeLocation(FVector::ZeroVector);
		EnemyBoxMesh->SetRelativeScale3D(FVector(1.0f, 1.0f, 1.0f));
		EnemyBoxMesh->SetVisibility(true);
		EnemyBoxMesh->SetHiddenInGame(false);

		static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMeshAsset(TEXT("/Engine/BasicShapes/Cube.Cube"));
		if (CubeMeshAsset.Succeeded())
		{
			EnemyBoxMesh->SetStaticMesh(CubeMeshAsset.Object);
		}
	}
}

void AZoneEnemyAI2::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	if (EnemyBoxMesh && EnemyBoxMesh->GetStaticMesh() == nullptr)
	{
		if (UStaticMesh* CubeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")))
		{
			EnemyBoxMesh->SetStaticMesh(CubeMesh);
		}
	}

	ApplyEnemyMaterial();
}

void AZoneEnemyAI2::ApplyEnemyMaterial()
{
	if (EnemyBoxMesh && EnemyMaterial)
	{
		EnemyBoxMesh->SetMaterial(0, EnemyMaterial);
	}
}

void AZoneEnemyAI2::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	ApplyEnemyMaterial();

	if (!HasAuthority() || bIsDead)
	{
		return;
	}

	AZoneControlCharacter* TargetPlayer = FindNearestLivingPlayer();
	if (!TargetPlayer)
	{
		return;
	}

	const FVector ToTarget = TargetPlayer->GetActorLocation() - GetActorLocation();
	const float Distance = ToTarget.Size();

	if (Distance <= DetectionRange)
	{
		FVector MoveDir = ToTarget;
		MoveDir.Z = 0.0f;
		if (!MoveDir.IsNearlyZero())
		{
			MoveDir.Normalize();
			if (Distance > AttackRange * 0.8f)
			{
				AddMovementInput(MoveDir, 1.0f);
			}
			const FRotator LookRot = MoveDir.Rotation();
			SetActorRotation(FRotator(0.0f, LookRot.Yaw, 0.0f));
		}

		if (Distance <= AttackRange)
		{
			TryAttackPlayer(TargetPlayer);
		}
	}
}

AZoneControlCharacter* AZoneEnemyAI2::FindNearestLivingPlayer() const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	AZoneControlCharacter* BestTarget = nullptr;
	float BestDistSq = FMath::Square(DetectionRange);

	for (TActorIterator<AZoneControlCharacter> It(World); It; ++It)
	{
		AZoneControlCharacter* Candidate = *It;
		if (!Candidate || Candidate->bIsDead || Candidate->Health <= 0.f)
		{
			continue;
		}

		const float DistSq = FVector::DistSquared(GetActorLocation(), Candidate->GetActorLocation());
		if (DistSq <= BestDistSq)
		{
			BestDistSq = DistSq;
			BestTarget = Candidate;
		}
	}

	return BestTarget;
}

void AZoneEnemyAI2::TryAttackPlayer(AZoneControlCharacter* TargetPlayer)
{
	if (!TargetPlayer || !HasAuthority() || bIsDead)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const float Now = World->GetTimeSeconds();
	if (Now - LastAttackTime < AttackCooldown)
	{
		return;
	}

	LastAttackTime = Now;
	TargetPlayer->ApplyDamageToPlayer(AttackDamage);
}

void AZoneEnemyAI2::ApplyDamageToEnemy(float DamageAmount)
{
	if (!HasAuthority() || bIsDead || DamageAmount <= 0.f || Health <= 0.f)
	{
		return;
	}

	Health = FMath::Clamp(Health - DamageAmount, 0.f, MaxHealth);

	if (Health <= 0.f)
	{
		DieAndDropPickup();
	}
}

void AZoneEnemyAI2::DieAndDropPickup()
{
	if (!HasAuthority() || bIsDead)
	{
		return;
	}

	bIsDead = true;

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const FVector DropLocation = GetActorLocation() + FVector(0.0f, 0.0f, 40.0f);
	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	World->SpawnActor<AZonePickupBase>(AZonePickupBase::StaticClass(), DropLocation, FRotator::ZeroRotator, SpawnParams);

	if (EnemyBoxMesh)
	{
		EnemyBoxMesh->SetHiddenInGame(true, true);
	}

	if (UCapsuleComponent* Cap = GetCapsuleComponent())
	{
		Cap->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}

	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		MoveComp->StopMovementImmediately();
		MoveComp->DisableMovement();
	}

	World->GetTimerManager().SetTimer(
		RespawnTimerHandle,
		this,
		&AZoneEnemyAI2::RespawnAtPlayerStart,
		EnemyRespawnDelay,
		false
	);
}

void AZoneEnemyAI2::RespawnAtPlayerStart()
{
	if (!HasAuthority())
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	TArray<APlayerStart*> PlayerStarts;
	for (TActorIterator<APlayerStart> It(World); It; ++It)
	{
		if (*It)
		{
			PlayerStarts.Add(*It);
		}
	}

	if (PlayerStarts.Num() > 0)
	{
		const int32 PickIndex = FMath::RandRange(0, PlayerStarts.Num() - 1);
		if (APlayerStart* ChosenStart = PlayerStarts[PickIndex])
		{
			SetActorLocationAndRotation(
				ChosenStart->GetActorLocation(),
				ChosenStart->GetActorRotation(),
				false,
				nullptr,
				ETeleportType::TeleportPhysics
			);
		}
	}

	Health = MaxHealth;
	bIsDead = false;

	if (EnemyBoxMesh)
	{
		EnemyBoxMesh->SetHiddenInGame(false, true);
	}

	if (UCapsuleComponent* Cap = GetCapsuleComponent())
	{
		Cap->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	}

	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		MoveComp->SetMovementMode(MOVE_Walking);
	}
}