// Copyright Epic Games, Inc. All Rights Reserved.

#include "ZoneControlCharacter.h"
#include "Engine/LocalPlayer.h"
#include "Engine/Engine.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/Controller.h"
#include "EnhancedInputComponent.h"
#include "InputActionValue.h"
#include "Kismet/KismetSystemLibrary.h"

DEFINE_LOG_CATEGORY(LogTemplateCharacter);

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
}

void AZoneControlCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	if (PlayerInputComponent)
	{
		PlayerInputComponent->BindKey(EKeys::E, IE_Pressed, this, &AZoneControlCharacter::Shove);
		PlayerInputComponent->BindKey(EKeys::LeftMouseButton, IE_Pressed, this, &AZoneControlCharacter::Shove);
	}

	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		if (JumpAction)
		{
			EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
			EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
		}

		if (MoveAction)
		{
			EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AZoneControlCharacter::Move);
		}

		if (MouseLookAction)
		{
			EnhancedInputComponent->BindAction(MouseLookAction, ETriggerEvent::Triggered, this, &AZoneControlCharacter::Look);
		}

		if (LookAction)
		{
			EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &AZoneControlCharacter::Look);
		}

		if (ShoveAction)
		{
			EnhancedInputComponent->BindAction(ShoveAction, ETriggerEvent::Started, this, &AZoneControlCharacter::Shove);
		}
	}
	else
	{
		UE_LOG(LogTemplateCharacter, Error, TEXT("'%s' Failed to find an Enhanced Input component!"), *GetNameSafe(this));
	}
}

void AZoneControlCharacter::Shove()
{
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 1.5f, FColor::Cyan, TEXT("Shove triggered!"));
	}

	if (!HasAuthority())
	{
		Server_Shove();
	}
	else
	{
		Server_Shove_Implementation();
	}
}

void AZoneControlCharacter::Server_Shove_Implementation()
{
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 1.5f, FColor::Yellow, TEXT("Server_Shove executed!"));
	}

	const float CurrentTime = GetWorld()->GetTimeSeconds();
	const float ShoveCooldown = 1.5f;

	if (CurrentTime - LastShoveTime < ShoveCooldown)
	{
		return;
	}
	LastShoveTime = CurrentTime;

	const FVector Forward = GetActorForwardVector();

	LaunchCharacter(Forward * 800.0f + FVector(0.0f, 0.0f, 150.0f), true, true);

	const FVector HitCenter = GetActorLocation() + (Forward * 120.0f);
	TArray<AActor*> ActorsToIgnore = { this };
	TArray<AActor*> HitActors;

	TArray<TEnumAsByte<EObjectTypeQuery>> ObjectTypes;
	ObjectTypes.Add(UEngineTypes::ConvertToObjectType(ECC_Pawn));

	UKismetSystemLibrary::SphereOverlapActors(
		GetWorld(),
		HitCenter,
		150.0f,
		ObjectTypes,
		ACharacter::StaticClass(),
		ActorsToIgnore,
		HitActors
	);

	for (AActor* HitActor : HitActors)
	{
		if (ACharacter* TargetChar = Cast<ACharacter>(HitActor))
		{
			FVector KnockbackDir = (TargetChar->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
			if (KnockbackDir.IsNearlyZero())
			{
				KnockbackDir = Forward;
			}
			TargetChar->LaunchCharacter(KnockbackDir * 1400.0f + FVector(0.0f, 0.0f, 350.0f), true, true);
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
	if (GetController() != nullptr)
	{
		AddControllerYawInput(Yaw);
		AddControllerPitchInput(Pitch);
	}
}

void AZoneControlCharacter::DoJumpStart()
{
	Jump();
}

void AZoneControlCharacter::DoJumpEnd()
{
	StopJumping();
}