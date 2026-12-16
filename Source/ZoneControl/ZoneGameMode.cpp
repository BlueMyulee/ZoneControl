#include "ZoneGameMode.h"
#include "ZoneHUD.h"
#include "ZoneControlCharacter.h"
#include "CaptureZone.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/GameStateBase.h"
#include "UObject/ConstructorHelpers.h"
#include "ZoneGameState.h"

AZoneGameMode::AZoneGameMode()
{
	bUseSeamlessTravel = false;
	bStartPlayersAsSpectators = false;
	GameStateClass = AZoneGameState::StaticClass();
	HUDClass = AZoneHUD::StaticClass();

	DefaultPawnClass = AZoneControlCharacter::StaticClass();

	static ConstructorHelpers::FClassFinder<APawn> PlayerPawnBPClass(TEXT("/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter.BP_ThirdPersonCharacter_C"));
	if (PlayerPawnBPClass.Class != nullptr)
	{
		DefaultPawnClass = PlayerPawnBPClass.Class;
	}

	static ConstructorHelpers::FClassFinder<APlayerController> PlayerControllerBPClass(TEXT("/Game/ThirdPerson/Blueprints/BP_ThirdPersonPlayerController.BP_ThirdPersonPlayerController_C"));
	if (PlayerControllerBPClass.Class != nullptr)
	{
		PlayerControllerClass = PlayerControllerBPClass.Class;
	}
}

void AZoneGameMode::PostLogin(APlayerController* NewPlayer)
{
	Super::PostLogin(NewPlayer);

	if (NewPlayer && NewPlayer->GetPawn() == nullptr && DefaultPawnClass)
	{
		AActor* StartSpot = FindPlayerStart(NewPlayer);
		const FTransform SpawnTransform = StartSpot ? StartSpot->GetActorTransform() : FTransform(FVector(0.0f, 0.0f, 200.0f));

		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

		if (APawn* SpawnedPawn = GetWorld()->SpawnActor<APawn>(DefaultPawnClass, SpawnTransform, SpawnParams))
		{
			NewPlayer->Possess(SpawnedPawn);
		}
	}

	SyncMatchStateToGameState();

	if (GEngine && NewPlayer)
	{
		const FString PawnName = NewPlayer->GetPawn() ? NewPlayer->GetPawn()->GetName() : TEXT("NONE");
		GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Green, FString::Printf(TEXT("GM: %s | Pawn: %s"), *GetName(), *PawnName));
	}
}

//Self explanintary, so basically, the code adds score declared in the header file, the passes it to sync state. It will update in hud.
void AZoneGameMode::AddScore(int32 Points)
{
	if (!HasAuthority() || bMatchEnded || bRoundResetting || Points == 0)
	{
		return;
	}

	Score = FMath::Max(0, Score + Points);
	SyncMatchStateToGameState();

	if (Score >= TargetScore)
	{
		StartRoundResetCountdown(TEXT("TEAM"), true);
	}
}

//Checks player lose condition, if lose then catces all characters in the world that has atkeast a few hp left. 
//Also, the Lives are kinda redundant, I WAS thinking of having it serve an actual function but... nope...
void AZoneGameMode::CheckLoseCondition()
{
	if (!HasAuthority() || bMatchEnded || bRoundResetting)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	bool bAnyPlayerAliveOrHasLives = false;
	for (TActorIterator<AZoneControlCharacter> It(World); It; ++It)
	{
		const AZoneControlCharacter* PlayerChar = *It;
		if (PlayerChar && (PlayerChar->Lives > 0 || PlayerChar->Health > 0.f))
		{
			bAnyPlayerAliveOrHasLives = true;
			break;
		}
	}

	if (!bAnyPlayerAliveOrHasLives)
	{
		StartRoundResetCountdown(TEXT("NONE"), false);
	}
}

void AZoneGameMode::TriggerGameOver(bool bWon)
{
	if (!HasAuthority() || bMatchEnded)
	{
		return;
	}

	StartRoundResetCountdown(bWon ? WinnerName : TEXT("NONE"), bWon);
}

void AZoneGameMode::StartRoundResetCountdown(const FString& InWinnerName, bool bWon)
{
	if (!HasAuthority() || bRoundResetting)
	{
		return;
	}

	bMatchEnded = true;
	bPlayerWon = bWon;
	bRoundResetting = true;
	WinnerName = InWinnerName;
	RoundResetRemaining = RoundResetDelay;

	SyncMatchStateToGameState();

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(
			RoundResetTimerHandle,
			this,
			&AZoneGameMode::TickRoundResetCountdown,
			0.1f,
			true
		);
	}
}

void AZoneGameMode::TickRoundResetCountdown()
{
	if (!HasAuthority())
	{
		return;
	}

	RoundResetRemaining = FMath::Max(0.0f, RoundResetRemaining - 0.1f);
	SyncMatchStateToGameState();

	if (RoundResetRemaining <= 0.0f)
	{
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().ClearTimer(RoundResetTimerHandle);
		}
		ResetRound();
	}
}

void AZoneGameMode::ResetRound()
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

	World->GetTimerManager().ClearTimer(RoundResetTimerHandle);

	Score = 0;
	bMatchEnded = false;
	bPlayerWon = false;
	bRoundResetting = false;
	RoundResetRemaining = 0.0f;
	WinnerName = TEXT("");

	SyncMatchStateToGameState();

	TArray<APlayerStart*> PlayerStarts;
	for (TActorIterator<APlayerStart> It(World); It; ++It)
	{
		PlayerStarts.Add(*It);
	}

	// tp
	int32 StartIndex = 0;
	for (TActorIterator<AZoneControlCharacter> It(World); It; ++It)
	{
		AZoneControlCharacter* PlayerChar = *It;
		if (!PlayerChar)
		{
			continue;
		}

		PlayerChar->Lives = 1;
		PlayerChar->Health = PlayerChar->MaxHealth;

		if (PlayerStarts.Num() > 0)
		{
			APlayerStart* ChosenStart = PlayerStarts[StartIndex % PlayerStarts.Num()];
			StartIndex++;

			if (ChosenStart)
			{
				PlayerChar->SetActorLocationAndRotation(
					ChosenStart->GetActorLocation(),
					ChosenStart->GetActorRotation(),
					false,
					nullptr,
					ETeleportType::TeleportPhysics
				);

				if (AController* PC = PlayerChar->GetController())
				{
					PC->SetControlRotation(ChosenStart->GetActorRotation());
				}
			}
		}
	}

	//reset capt .. oui oui oui c'est le paris
	for (TActorIterator<ACaptureZone> It(World); It; ++It)
	{
		if (ACaptureZone* Zone = *It)
		{
			Zone->ResetZone();
		}
	}
}

void AZoneGameMode::SyncMatchStateToGameState()//Syncccccccc oui ! again, referencing the unreal doc
{
	if (AZoneGameState* GS = GetGameState<AZoneGameState>())
	{
		GS->Score = Score;
		GS->TargetScore = TargetScore;
		GS->bMatchEnded = bMatchEnded;
		GS->bPlayerWon = bPlayerWon;
		GS->bRoundResetting = bRoundResetting;
		GS->RoundResetRemaining = RoundResetRemaining;
		GS->WinnerName = WinnerName;
	}
}

void AZoneGameMode::NotifyScoreChanged(const UObject* WorldContextObject, int32 Points)
{
	if (!WorldContextObject)
	{
		return;
	}

	if (UWorld* World = WorldContextObject->GetWorld())
	{
		if (AZoneGameMode* GM = Cast<AZoneGameMode>(World->GetAuthGameMode()))
		{
			GM->AddScore(Points);
		}
	}
}

//This notifies the loser that they lost.
void AZoneGameMode::NotifyPlayerEliminated(const UObject* WorldContextObject)
{
	if (!WorldContextObject)
	{
		return;
	}

	if (UWorld* World = WorldContextObject->GetWorld())
	{
		if (AZoneGameMode* GM = Cast<AZoneGameMode>(World->GetAuthGameMode()))
		{
			GM->CheckLoseCondition();
		}
	}
}

void AZoneGameMode::NotifyZoneWinner(const UObject* WorldContextObject, const FString& InWinnerName)
{
	if (!WorldContextObject)
	{
		return;
	}

	if (UWorld* World = WorldContextObject->GetWorld())
	{
		if (AZoneGameMode* GM = Cast<AZoneGameMode>(World->GetAuthGameMode()))
		{
			GM->StartRoundResetCountdown(InWinnerName, true);
		}
	}
}