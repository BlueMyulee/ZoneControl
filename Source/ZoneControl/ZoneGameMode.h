#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "ZoneGameMode.generated.h"

UCLASS()
class ZONECONTROL_API AZoneGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AZoneGameMode();
	virtual void PostLogin(APlayerController* NewPlayer) override;
};