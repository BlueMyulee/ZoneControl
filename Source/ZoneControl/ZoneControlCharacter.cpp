#include "ZoneControlCharacter.h"
#include "ZoneGameMode.h"
#include "ZoneEnemyAI2.h"
#include "Engine/LocalPlayer.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/OverlapResult.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Particles/ParticleSystemComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/GameModeBase.h"
#include "EnhancedInputComponent.h"
#include "InputActionValue.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Net/UnrealNetwork.h"

DEFINE_LOG_CATEGORY(LogTemplateCharacter);
//So firstly here's all the decl, constructor.
//All variables are set here.
AZoneControlCharacter::AZoneControlCharacter()
{
	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.0f);

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 500.0f, 0.0f);

	GetCharacterMovement()->JumpZVelocity = 500.f;
	GetCharacterMovement()->AirControl = 0.35f;
	GetCharacterMovement()->MaxWalkSpeed = 500.f;
	GetCharacterMovement()->MinAnalogWalkSpeed = 20.f;
	GetCharacterMovement()->BrakingDecelerationWalking = 2000.f;
	GetCharacterMovement()->BrakingDecelerationFalling = 1500.0f;

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 400.0f;
	CameraBoom->bUsePawnControlRotation = true;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	DeathParticleComp = CreateDefaultSubobject<UParticleSystemComponent>(TEXT("DeathParticleComp")); //Added this in hopes to add particles but might have no time
	DeathParticleComp->SetupAttachment(RootComponent);
	DeathParticleComp->bAutoActivate = false;

	DeathBeaconLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("DeathBeaconLight")); //Added this as a fallback cuz particle wasn't a priority.
	DeathBeaconLight->SetupAttachment(RootComponent);
	DeathBeaconLight->SetLightColor(FLinearColor(1.0f, 0.02f, 0.02f, 1.0f));
	DeathBeaconLight->SetIntensity(8000.0f);
	DeathBeaconLight->SetAttenuationRadius(450.0f);
	DeathBeaconLight->SetVisibility(false);
}

//Instead of using IMC i decided to set everything incode
void AZoneControlCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	if (PlayerInputComponent)
	{
		PlayerInputComponent->BindKey(EKeys::E, IE_Pressed, this, &AZoneControlCharacter::Shove); //Shove is mapped to E for debug
		PlayerInputComponent->BindKey(EKeys::LeftMouseButton, IE_Pressed, this, &AZoneControlCharacter::Shove); //And also LMB which is the main use key
	}

	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		if (JumpAction)
		{
			EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);//Using Character.cpp's Jump
			EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping); //this too.
		}

		if (MoveAction)
		{
			EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AZoneControlCharacter::Move);//using Character.cpp's default Move input
		}

		if (MouseLookAction)
		{
			EnhancedInputComponent->BindAction(MouseLookAction, ETriggerEvent::Triggered, this, &AZoneControlCharacter::Look);//using Character.cpp's default look input
		}

		if (LookAction)
		{
			EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &AZoneControlCharacter::Look); //using the Character.cpp's default look input
		}

		if (ShoveAction)
		{
			EnhancedInputComponent->BindAction(ShoveAction, ETriggerEvent::Started, this, &AZoneControlCharacter::Shove);//using newly implemented shove
		}
	}
	else
	{
		UE_LOG(LogTemplateCharacter, Error, TEXT("'%s'Fail.... by jove !! where input?"), *GetNameSafe(this)); //try catch type of stuff incase of failure
	}
}

void AZoneControlCharacter::Shove()
{
	if (bIsDead)
	{
		return; //Disable if player is DEAD .. Das ein TOT player
	}

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 1.5f, FColor::Cyan, TEXT("Shove triggered!")); //Debug
	}

	if (!HasAuthority())
	{
		Server_Shove(); //passin!!!
	}
	else
	{
		Server_Shove_Implementation(); //Explained below
	}
}

void AZoneControlCharacter::Server_Shove_Implementation()
{
	if (!HasAuthority() || bIsDead || Health <= 0.f)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	constexpr float LocalShoveCooldown = 0.75f;
	constexpr float LocalShoveRadius = 220.f;
	constexpr float LocalShoveConeDot = 0.35f;
	constexpr float LocalShoveDamage = 15.f;
	constexpr float LocalShoveImpulse = 700.f;
	constexpr float LocalShoveUpwardBoost = 250.f;

	const float Now = World->GetTimeSeconds();
	if (Now - LastShoveTime < LocalShoveCooldown)
	{
		return;
	}

	LastShoveTime = Now;

	const FVector Origin = GetActorLocation();
	const FVector Forward = GetActorForwardVector().GetSafeNormal2D();

	TArray<FOverlapResult> Overlaps;
	FCollisionShape Sphere = FCollisionShape::MakeSphere(LocalShoveRadius);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(ShoveOverlap), false, this);

	if (World->OverlapMultiByChannel(Overlaps, Origin, FQuat::Identity, ECC_Pawn, Sphere, Params))
	{
		TSet<AActor*> HitActors;
		for (const FOverlapResult& Res : Overlaps)
		{
			AActor* HitActor = Res.GetActor();
			if (!HitActor || HitActor == this || HitActors.Contains(HitActor))
			{
				continue;
			}

			FVector ToTarget = HitActor->GetActorLocation() - Origin;
			ToTarget.Z = 0.f;
			const float Dist = ToTarget.Size();
			if (Dist <= KINDA_SMALL_NUMBER)
			{
				continue;
			}

			const FVector Dir = ToTarget / Dist;
			const float Dot = FVector::DotProduct(Forward, Dir);
			if (Dot < LocalShoveConeDot)
			{
				continue;
			}

			if (AZoneEnemyAI2* EnemyTarget = Cast<AZoneEnemyAI2>(HitActor))
			{
				HitActors.Add(HitActor);

				EnemyTarget->ApplyDamageToEnemy(LocalShoveDamage);

				FVector LaunchVel = Dir * LocalShoveImpulse;
				LaunchVel.Z = FMath::Max(LocalShoveUpwardBoost, 180.f);
				EnemyTarget->LaunchCharacter(LaunchVel, true, true);
				continue;
			}

			ACharacter* OtherChar = Cast<ACharacter>(HitActor);
			if (!OtherChar)
			{
				continue;
			}

			HitActors.Add(HitActor);

			FVector LaunchVel = Dir * LocalShoveImpulse;
			LaunchVel.Z = FMath::Max(LocalShoveUpwardBoost, 180.f);
			OtherChar->LaunchCharacter(LaunchVel, true, true);

			if (AZoneControlCharacter* ZoneTarget = Cast<AZoneControlCharacter>(OtherChar))
			{
				ZoneTarget->ApplyDamageToPlayer(LocalShoveDamage);
			}
		}
	}

	Multicast_PlayShoveFX();
}

void AZoneControlCharacter::Multicast_PlayShoveFX_Implementation() //Animation + lunging for shovin'
{
	if (bIsDead)
	{
		return;
	}

	const FVector ForwardDir = GetActorForwardVector().GetSafeNormal2D();
	if (!ForwardDir.IsNearlyZero())
	{
		const FVector LungeVelocity = ForwardDir * 420.f + FVector(0.f, 0.f, 140.f);
		LaunchCharacter(LungeVelocity, false, false);
	}

	if (ShoveMontage)
	{
		if (USkeletalMeshComponent* MeshComp = GetMesh())
		{
			if (UAnimInstance* AnimInst = MeshComp->GetAnimInstance())
			{
				AnimInst->Montage_Play(ShoveMontage, 1.0f);
			}
		}
	}
}

void AZoneControlCharacter::Move(const FInputActionValue& Value)
{
	FVector2D MovementVector = Value.Get<FVector2D>();
	DoMove(MovementVector.X, MovementVector.Y);
}

void AZoneControlCharacter::Look(const FInputActionValue& Value)
{
	FVector2D LookAxisVector = Value.Get<FVector2D>();
	DoLook(LookAxisVector.X, LookAxisVector.Y);
}

void AZoneControlCharacter::DoMove(float Right, float Forward)
{
	if (bIsDead)
	{
		return;
	}

	if (GetController() != nullptr)
	{
		const FRotator Rotation = GetController()->GetControlRotation();
		const FRotator YawRotation(0, Rotation.Yaw, 0);

		const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
		const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

		AddMovementInput(ForwardDirection, Forward);
		AddMovementInput(RightDirection, Right);
	}
}

void AZoneControlCharacter::DoLook(float Yaw, float Pitch)
{
	if (bIsDead)
	{
		return;
	}

	if (GetController() != nullptr)
	{
		AddControllerYawInput(Yaw);
		AddControllerPitchInput(Pitch);
	}
}

void AZoneControlCharacter::DoJumpStart()
{
	if (bIsDead)
	{
		return;
	}

	Jump();
}

void AZoneControlCharacter::DoJumpEnd()
{
	StopJumping();
}

void AZoneControlCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AZoneControlCharacter, MaxHealth);
	DOREPLIFETIME(AZoneControlCharacter, Health);
	DOREPLIFETIME(AZoneControlCharacter, Lives);
	DOREPLIFETIME(AZoneControlCharacter, bIsDead);
	DOREPLIFETIME(AZoneControlCharacter, RespawnCountdownRemaining);
}

void AZoneControlCharacter::ApplyDamageToPlayer(float DamageAmount)
{
	if (!HasAuthority() || DamageAmount <= 0.f || Health <= 0.f || bIsDead)
	{
		return;
	}

	Health = FMath::Clamp(Health - DamageAmount, 0.f, MaxHealth);

	if (Health <= 0.f)
	{
		Lives = FMath::Max(0, Lives - 1);
		BeginDeathSequence();
	}
}

void AZoneControlCharacter::BeginDeathSequence()
{
	if (!HasAuthority() || bIsDead)
	{
		return;
	}

	bIsDead = true;
	RespawnCountdownRemaining = RespawnDelay;
	SetPlayerDisabled(true);

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(
			RespawnTimerHandle,
			this,
			&AZoneControlCharacter::TickRespawnCountdown,
			0.1f,
			true
		);
	}
}

void AZoneControlCharacter::TickRespawnCountdown()
{
	if (!HasAuthority())
	{
		return;
	}

	RespawnCountdownRemaining = FMath::Max(0.0f, RespawnCountdownRemaining - 0.1f);

	if (RespawnCountdownRemaining <= 0.0f)
	{
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().ClearTimer(RespawnTimerHandle);
		}

		bIsDead = false;
		RespawnCountdownRemaining = 0.0f;
		RespawnPlayer();
		SetPlayerDisabled(false);
	}
}

void AZoneControlCharacter::SetPlayerDisabled(bool bDisabled)
{
	UpdateDeathVisuals(bDisabled);

	if (UCapsuleComponent* Cap = GetCapsuleComponent())
	{
		Cap->SetCollisionEnabled(bDisabled ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryAndPhysics);
	}

	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		if (bDisabled)
		{
			StopJumping();
			MoveComp->StopMovementImmediately();
			MoveComp->DisableMovement();
		}
		else
		{
			MoveComp->SetMovementMode(MOVE_Walking);
		}
	}

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		PC->SetIgnoreMoveInput(bDisabled);
		PC->SetIgnoreLookInput(bDisabled);
	}
}

void AZoneControlCharacter::UpdateDeathVisuals(bool bDead)
{
	if (USkeletalMeshComponent* MeshComp = GetMesh())
	{
		MeshComp->SetHiddenInGame(bDead, true);
	}

	if (DeathBeaconLight)
	{
		DeathBeaconLight->SetVisibility(bDead);
	}

	if (DeathParticleComp)
	{
		if (bDead)
		{
			DeathParticleComp->SetColorParameter(TEXT("Color"), FLinearColor(1.0f, 0.05f, 0.05f, 1.0f));
			DeathParticleComp->Activate(true);
		}
		else
		{
			DeathParticleComp->Deactivate();
		}
	}
}

void AZoneControlCharacter::OnRep_IsDead()
{
	SetPlayerDisabled(bIsDead);
}

void AZoneControlCharacter::RequestRoundReset()
{
	if (!HasAuthority())
	{
		ServerRequestRoundReset();
	}
	else
	{
		ServerRequestRoundReset_Implementation();
	}
}

void AZoneControlCharacter::ServerRequestRoundReset_Implementation()
{
	if (UWorld* World = GetWorld())
	{
		if (AZoneGameMode* GM = Cast<AZoneGameMode>(World->GetAuthGameMode()))
		{
			GM->ResetRound();
		}
	}
}

void AZoneControlCharacter::RespawnPlayer()
{
	if (!HasAuthority())
	{
		return;
	}

	Health = MaxHealth;
	if (Lives <= 0)
	{
		Lives = 1;
	}

	if (UWorld* World = GetWorld())
	{
		if (AGameModeBase* GM = World->GetAuthGameMode())
		{
			if (AActor* StartSpot = GM->FindPlayerStart(GetController()))
			{
				SetActorLocationAndRotation(
					StartSpot->GetActorLocation(),
					StartSpot->GetActorRotation(),
					false,
					nullptr,
					ETeleportType::TeleportPhysics
				);

				if (AController* PC = GetController())
				{
					PC->SetControlRotation(StartSpot->GetActorRotation());
				}
			}
		}
	}
}