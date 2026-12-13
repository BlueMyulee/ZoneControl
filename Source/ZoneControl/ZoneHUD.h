#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "ZoneHUD.generated.h"

UENUM()
enum class EMenuState : uint8
{
	MainMenu,
	NamePrompt,
	Playing,
	Paused
};

UCLASS()
class ZONECONTROL_API AZoneHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void BeginPlay() override;
	virtual void DrawHUD() override;

protected:
	EMenuState MenuState = EMenuState::MainMenu;
	FString EnteredName = TEXT("Player");

	FBox2D StartButtonBox;
	FBox2D ConfirmButtonBox;
	FBox2D ResumeButtonBox;
	FBox2D QuitButtonBox;

	void OnMouseClick();
	void OnAnyKeyPressed(FKey Key);
	void SubmitPlayerName();
	void TogglePause();

	UFUNCTION(Server, Reliable)
	void Server_SetPlayerName(const FString& NewName);
};