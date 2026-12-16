#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "TimerManager.h"
#include "ZoneGameMode.generated.h"

UCLASS()
class ZONECONTROL_API AZoneGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AZoneGameMode();
	virtual void PostLogin(APlayerController* NewPlayer) override;

	UPROPERTY(BlueprintReadOnly, Category = "Match")
	int32 Score = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Match")
	int32 TargetScore = 100;

	UPROPERTY(BlueprintReadOnly, Category = "Match")
	bool bMatchEnded = false;

	UPROPERTY(BlueprintReadOnly, Category = "Match")
	bool bPlayerWon = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Match")
	float RoundResetDelay = 5.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Match")
	bool bRoundResetting = false;

	UPROPERTY(BlueprintReadOnly, Category = "Match")
	float RoundResetRemaining = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Match")
	FString WinnerName = TEXT("");

	UFUNCTION(BlueprintCallable, Category = "Match")
	void AddScore(int32 Points);

	UFUNCTION(BlueprintCallable, Category = "Match")
	void CheckLoseCondition();

	UFUNCTION(BlueprintCallable, Category = "Match")
	void TriggerGameOver(bool bWon);

	UFUNCTION(BlueprintCallable, Category = "Match")
	void StartRoundResetCountdown(const FString& InWinnerName, bool bWon = true);

	UFUNCTION(BlueprintCallable, Category = "Match")
	void ResetRound();

	static void NotifyScoreChanged(const UObject* WorldContextObject, int32 Points);
	static void NotifyPlayerEliminated(const UObject* WorldContextObject);
	static void NotifyZoneWinner(const UObject* WorldContextObject, const FString& InWinnerName);

private:
	FTimerHandle RoundResetTimerHandle;
	void TickRoundResetCountdown();
	void SyncMatchStateToGameState();
};