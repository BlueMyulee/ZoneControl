#include "ZoneGameState.h"
#include "Net/UnrealNetwork.h"

void AZoneGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AZoneGameState, Score);
	DOREPLIFETIME(AZoneGameState, TargetScore);
	DOREPLIFETIME(AZoneGameState, bMatchEnded);
	DOREPLIFETIME(AZoneGameState, bPlayerWon);
	DOREPLIFETIME(AZoneGameState, bRoundResetting);
	DOREPLIFETIME(AZoneGameState, RoundResetRemaining);
	DOREPLIFETIME(AZoneGameState, WinnerName);
}