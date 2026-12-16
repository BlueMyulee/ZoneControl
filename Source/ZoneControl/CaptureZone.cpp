#include "CaptureZone.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerState.h"
#include "Net/UnrealNetwork.h"
#include "ZoneGameMode.h"
#include "ZoneControlCharacter.h"

ACaptureZone::ACaptureZone()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;

	TriggerSphere = CreateDefaultSubobject<USphereComponent>(TEXT("TriggerSphere"));
	TriggerSphere->InitSphereRadius(350.0f);
	TriggerSphere->SetCollisionProfileName(TEXT("Trigger"));
	RootComponent = TriggerSphere;

	RingMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RingMesh"));
	RingMesh->SetupAttachment(RootComponent);
	RingMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	StatusText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("StatusText"));
	StatusText->SetupAttachment(RootComponent);
	StatusText->SetRelativeLocation(FVector(0.f, 0.f, 220.f));
	StatusText->SetHorizontalAlignment(EHTA_Center);
	StatusText->SetWorldSize(48.0f);
}

void ACaptureZone::BeginPlay()
{
	Super::BeginPlay();
	ReplicatedStatus = TEXT("CONTEST THE ZONE (30s)");
	OnRep_StatusString();
}

void ACaptureZone::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ACaptureZone, ReplicatedStatus);
}

void ACaptureZone::OnRep_StatusString()
{
	if (StatusText)
	{
		StatusText->SetText(FText::FromString(ReplicatedStatus));
	}
}
void ACaptureZone::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// Run game logic strictly on the Server
	if (!HasAuthority() || bGameOver) return;

	TArray<AActor*> OverlappingActors;
	TriggerSphere->GetOverlappingActors(OverlappingActors, AZoneControlCharacter::StaticClass());

	TArray<AZoneControlCharacter*> ActivePlayers;
	for (AActor* Actor : OverlappingActors)
	{
		AZoneControlCharacter* PlayerChar = Cast<AZoneControlCharacter>(Actor);
		if (PlayerChar && !PlayerChar->bIsDead && PlayerChar->Health > 0.f)
		{
			ActivePlayers.Add(PlayerChar);
		}
	}

	if (ActivePlayers.Num() == 0)
	{
		ReplicatedStatus = TEXT("ZONE EMPTY");
	}
	else if (ActivePlayers.Num() > 1)
	{
		ReplicatedStatus = TEXT("CONTESTED!");
	}
	else
	{
		AZoneControlCharacter* CapturingChar = ActivePlayers[0];
		APlayerState* PS = CapturingChar ? CapturingChar->GetPlayerState() : nullptr;

		if (PS)
		{
			float& CurrentScore = PlayerScores.FindOrAdd(PS);
			CurrentScore += DeltaTime;

			if (CurrentScore >= ScoreToWin)
			{
				bGameOver = true;
				ReplicatedStatus = FString::Printf(TEXT("WINNER: %s!"), *PS->GetPlayerName());
				AZoneGameMode::NotifyZoneWinner(this, PS->GetPlayerName());
			}
			else
			{
				ReplicatedStatus = FString::Printf(TEXT("%s: %.1f / %.0fs"), *PS->GetPlayerName(), CurrentScore, ScoreToWin);
			}
		}
	}

	OnRep_StatusString();
}
void ACaptureZone::ResetZone()
{
	PlayerScores.Empty();
	bGameOver = false;
	ReplicatedStatus = TEXT("CONTEST THE ZONE (30s)");
	OnRep_StatusString();
}