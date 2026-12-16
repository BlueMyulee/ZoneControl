#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "ZoneGameState.generated.h"

UCLASS()
class ZONECONTROL_API AZoneGameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Match")
	int32 Score = 0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Match")
	int32 TargetScore = 100;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Match")
	bool bMatchEnded = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Match")
	bool bPlayerWon = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Match")
	bool bRoundResetting = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Match")
	float RoundResetRemaining = 0.0f;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Match")
	FString WinnerName = TEXT("");
};