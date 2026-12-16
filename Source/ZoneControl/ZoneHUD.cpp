#include "ZoneHUD.h"
#include "ZoneGameState.h"
#include "ZoneControlCharacter.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Components/InputComponent.h"
#include "Kismet/KismetSystemLibrary.h"

void AZoneHUD::BeginPlay()
{
	Super::BeginPlay();

	APlayerController* PC = GetOwningPlayerController();
	if (!PC) return;

	PC->bShowMouseCursor = true;
	PC->SetIgnoreMoveInput(true);
	PC->SetIgnoreLookInput(true);

	EnableInput(PC);
	if (InputComponent)
	{
		FInputKeyBinding& ClickBinding = InputComponent->BindKey(EKeys::LeftMouseButton, IE_Pressed, this, &AZoneHUD::OnMouseClick);
		ClickBinding.bConsumeInput = false;

		FInputKeyBinding& AnyKeyBinding = InputComponent->BindKey(EKeys::AnyKey, IE_Pressed, this, &AZoneHUD::OnAnyKeyPressed);
		AnyKeyBinding.bConsumeInput = false;
		InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &AZoneHUD::TogglePause);
		InputComponent->BindKey(EKeys::P, IE_Pressed, this, &AZoneHUD::TogglePause);
	}
}

void AZoneHUD::DrawHUD()
{
	Super::DrawHUD();

	if (!Canvas)
	{
		return;
	}

	UFont* Font = GEngine ? GEngine->GetLargeFont() : nullptr;
	if (!Font)
	{
		return;
	}

	const AZoneGameState* GS = GetWorld() ? GetWorld()->GetGameState<AZoneGameState>() : nullptr;
	if (GS && !GS->bRoundResetting && !GS->bMatchEnded && MenuState == EMenuState::GameOver)
	{
		MenuState = EMenuState::Playing;
		if (APlayerController* PC = GetOwningPlayerController())
		{
			PC->bShowMouseCursor = false;
			PC->SetIgnoreMoveInput(false);
			PC->SetIgnoreLookInput(false);
			PC->SetInputMode(FInputModeGameOnly());
		}
	}

	if (GS && GS->bRoundResetting)
	{
		const float CenterX = Canvas->ClipX * 0.5f;
		const float CenterY = Canvas->ClipY * 0.5f;

		DrawRect(FLinearColor(0.02f, 0.02f, 0.05f, 0.75f), 0.0f, 0.0f, Canvas->ClipX, Canvas->ClipY);

		FString LocalPlayerName;
		if (const APlayerController* PC = GetOwningPlayerController())
		{
			if (PC->PlayerState)
			{
				LocalPlayerName = PC->PlayerState->GetPlayerName();
			}
		}

		const bool bIsTeamWin = GS->bPlayerWon && GS->WinnerName.Equals(TEXT("TEAM"), ESearchCase::IgnoreCase);
		const bool bIsLocalWinner = GS->bPlayerWon &&
			(bIsTeamWin || (!GS->WinnerName.IsEmpty() && !LocalPlayerName.IsEmpty() && GS->WinnerName == LocalPlayerName));

		const FString StatusBanner = bIsLocalWinner
			? (bIsTeamWin ? TEXT("WINNER TEAM") : FString::Printf(TEXT("WINNER %s"), *GS->WinnerName))
			: TEXT("GAME OVER YOU LOSE");

		const FLinearColor BannerColor = bIsLocalWinner ? FLinearColor::Green : FLinearColor::Red;

		const FString CountdownLine = FString::Printf(
			TEXT("resetting round in %.1fs"),
			GS->RoundResetRemaining
		);

		float TextW = 0.0f, TextH = 0.0f;
		GetTextSize(StatusBanner, TextW, TextH, Font, 2.2f);
		DrawText(StatusBanner, BannerColor, CenterX - (TextW * 0.5f), CenterY - 70.0f, Font, 2.2f);

		GetTextSize(CountdownLine, TextW, TextH, Font, 1.5f);
		DrawText(CountdownLine, FLinearColor::Yellow, CenterX - (TextW * 0.5f), CenterY + 10.0f, Font, 1.5f);
		return;
	}

	if (GS && GS->bMatchEnded && MenuState != EMenuState::GameOver)
	{
		MenuState = EMenuState::GameOver;
		if (APlayerController* PC = GetOwningPlayerController())
		{
			PC->bShowMouseCursor = true;
			PC->SetIgnoreMoveInput(true);
			PC->SetIgnoreLookInput(true);
			PC->SetInputMode(FInputModeGameAndUI());
		}
	}

	if (MenuState == EMenuState::Playing)
	{
		if (APlayerController* PC = GetOwningPlayerController())
		{
			if (const AZoneControlCharacter* PlayerChar = Cast<AZoneControlCharacter>(PC->GetPawn()))
			{
				if (PlayerChar->bIsDead)
				{
					const float CenterX = Canvas->ClipX * 0.5f;
					const float CenterY = Canvas->ClipY * 0.5f;

					DrawRect(FLinearColor(0.15f, 0.0f, 0.0f, 0.65f), 0.0f, 0.0f, Canvas->ClipX, Canvas->ClipY);

					const FString DeathTitle = TEXT("YOU DIED");
					const FString CountdownText = FString::Printf(
						TEXT("Respawning in %.1fs..."),
						PlayerChar->RespawnCountdownRemaining
					);

					float TextW = 0.0f, TextH = 0.0f;
					GetTextSize(DeathTitle, TextW, TextH, Font, 2.5f);
					DrawText(DeathTitle, FLinearColor::Red, CenterX - (TextW * 0.5f), CenterY - 70.0f, Font, 2.5f);

					GetTextSize(CountdownText, TextW, TextH, Font, 1.5f);
					DrawText(CountdownText, FLinearColor::White, CenterX - (TextW * 0.5f), CenterY + 5.0f, Font, 1.5f);
					return;
				}

				float X = 32.0f;
				float Y = 32.0f;
				const float LineHeight = 28.0f;

				const FString StatsText = FString::Printf(
					TEXT("Health: %.0f / %.0f   |   Lives: %d"),
					PlayerChar->Health,
					PlayerChar->MaxHealth,
					PlayerChar->Lives
				);
				DrawText(StatsText, FLinearColor::White, X, Y, Font, 1.2f);
				Y += LineHeight;

				if (GS)
				{
					const FString ScoreText = FString::Printf(TEXT("Score: %d / %d"), GS->Score, GS->TargetScore);
					DrawText(ScoreText, FLinearColor::Yellow, X, Y, Font, 1.2f);
				}
				return;
			}
		}

		if (GS)
		{
			const FString ScoreText = FString::Printf(TEXT("Score: %d / %d"), GS->Score, GS->TargetScore);
			DrawText(ScoreText, FLinearColor::Yellow, 32.0f, 60.0f, Font, 1.2f);
		}
		return;
	}

	const float CenterX = Canvas->ClipX * 0.5f;
	const float CenterY = Canvas->ClipY * 0.5f;

	// Full-screen translucent dark backdrop
	DrawRect(FLinearColor(0.02f, 0.02f, 0.05f, 0.85f), 0.0f, 0.0f, Canvas->ClipX, Canvas->ClipY);

	if (MenuState == EMenuState::MainMenu)
	{
		FString Title = TEXT("ZONE CONTROL");
		float TextW, TextH;
		GetTextSize(Title, TextW, TextH, Font, 2.5f);
		DrawText(Title, FLinearColor::White, CenterX - (TextW * 0.5f), CenterY - 170.0f, Font, 2.5f);

		FString Objective = TEXT("Capture the central point before others!");
		GetTextSize(Objective, TextW, TextH, Font, 1.3f);
		DrawText(Objective, FLinearColor::Yellow, CenterX - (TextW * 0.5f), CenterY - 100.0f, Font, 1.3f);

		const float BtnW = 260.0f;
		const float BtnH = 65.0f;
		const float BtnX = CenterX - (BtnW * 0.5f);
		const float BtnY = CenterY - 30.0f;
		StartButtonBox = FBox2D(FVector2D(BtnX, BtnY), FVector2D(BtnX + BtnW, BtnY + BtnH));

		DrawRect(FLinearColor(0.1f, 0.55f, 0.95f, 1.0f), BtnX, BtnY, BtnW, BtnH);

		FString BtnText = TEXT("START");
		GetTextSize(BtnText, TextW, TextH, Font, 1.5f);
		DrawText(BtnText, FLinearColor::White, CenterX - (TextW * 0.5f), BtnY + (BtnH - TextH) * 0.5f, Font, 1.5f);

		FString MoveCtrl = TEXT("Move - W A S D");
		GetTextSize(MoveCtrl, TextW, TextH, Font, 1.25f);
		DrawText(MoveCtrl, FLinearColor::White, CenterX - (TextW * 0.5f), BtnY + BtnH + 28.0f, Font, 1.25f);

		FString ShoveCtrl = TEXT("Shove - E");
		GetTextSize(ShoveCtrl, TextW, TextH, Font, 1.25f);
		DrawText(ShoveCtrl, FLinearColor::White, CenterX - (TextW * 0.5f), BtnY + BtnH + 62.0f, Font, 1.25f);
	}
	else if (MenuState == EMenuState::NamePrompt)
	{
		FString Prompt = TEXT("ENTER YOUR NAME:");
		float TextW, TextH;
		GetTextSize(Prompt, TextW, TextH, Font, 1.5f);
		DrawText(Prompt, FLinearColor::White, CenterX - (TextW * 0.5f), CenterY - 120.0f, Font, 1.5f);

		const float BoxW = 360.0f;
		const float BoxH = 55.0f;
		const float BoxX = CenterX - (BoxW * 0.5f);
		const float BoxY = CenterY - 55.0f;
		DrawRect(FLinearColor(0.15f, 0.15f, 0.2f, 1.0f), BoxX, BoxY, BoxW, BoxH);

		FString DisplayName = EnteredName + TEXT("_");
		GetTextSize(DisplayName, TextW, TextH, Font, 1.4f);
		DrawText(DisplayName, FLinearColor::Yellow, CenterX - (TextW * 0.5f), BoxY + (BoxH - TextH) * 0.5f, Font, 1.4f);

		const float BtnW = 240.0f;
		const float BtnH = 55.0f;
		const float BtnX = CenterX - (BtnW * 0.5f);
		const float BtnY = CenterY + 30.0f;
		ConfirmButtonBox = FBox2D(FVector2D(BtnX, BtnY), FVector2D(BtnX + BtnW, BtnY + BtnH));

		DrawRect(FLinearColor(0.15f, 0.75f, 0.35f, 1.0f), BtnX, BtnY, BtnW, BtnH);

		FString ConfirmText = TEXT("JOIN MATCH");
		GetTextSize(ConfirmText, TextW, TextH, Font, 1.3f);
		DrawText(ConfirmText, FLinearColor::White, CenterX - (TextW * 0.5f), BtnY + (BtnH - TextH) * 0.5f, Font, 1.3f);
	}
	else if (MenuState == EMenuState::Paused)
	{
		FString Title = TEXT("PAUSED");
		float TextW, TextH;
		GetTextSize(Title, TextW, TextH, Font, 2.2f);
		DrawText(Title, FLinearColor::White, CenterX - (TextW * 0.5f), CenterY - 140.0f, Font, 2.2f);

		const float BtnW = 280.0f;
		const float BtnH = 60.0f;
		const float BtnX = CenterX - (BtnW * 0.5f);

		const float ResumeY = CenterY - 30.0f;
		ResumeButtonBox = FBox2D(FVector2D(BtnX, ResumeY), FVector2D(BtnX + BtnW, ResumeY + BtnH));
		DrawRect(FLinearColor(0.15f, 0.75f, 0.35f, 1.0f), BtnX, ResumeY, BtnW, BtnH);

		FString ResumeText = TEXT("RESUME GAME");
		GetTextSize(ResumeText, TextW, TextH, Font, 1.3f);
		DrawText(ResumeText, FLinearColor::White, CenterX - (TextW * 0.5f), ResumeY + (BtnH - TextH) * 0.5f, Font, 1.3f);

		const float QuitY = CenterY + 50.0f;
		QuitButtonBox = FBox2D(FVector2D(BtnX, QuitY), FVector2D(BtnX + BtnW, QuitY + BtnH));
		DrawRect(FLinearColor(0.85f, 0.2f, 0.2f, 1.0f), BtnX, QuitY, BtnW, BtnH);

		FString QuitText = TEXT("QUIT GAME");
		GetTextSize(QuitText, TextW, TextH, Font, 1.3f);
		DrawText(QuitText, FLinearColor::White, CenterX - (TextW * 0.5f), QuitY + (BtnH - TextH) * 0.5f, Font, 1.3f);
	}
	else if (MenuState == EMenuState::GameOver)
	{
		const bool bWon = GS ? GS->bPlayerWon : false;
		const int32 FinalScore = GS ? GS->Score : 0;

		FString Banner = bWon ? TEXT("YOU WIN!") : TEXT("GAME OVER YOU LOSE");
		FLinearColor BannerColor = bWon ? FLinearColor::Green : FLinearColor::Red;

		float TextW, TextH;
		GetTextSize(Banner, TextW, TextH, Font, 2.4f);
		DrawText(Banner, BannerColor, CenterX - (TextW * 0.5f), CenterY - 150.0f, Font, 2.4f);

		FString ScoreLine = FString::Printf(TEXT("FINAL SCORE: %d"), FinalScore);
		GetTextSize(ScoreLine, TextW, TextH, Font, 1.4f);
		DrawText(ScoreLine, FLinearColor::White, CenterX - (TextW * 0.5f), CenterY - 85.0f, Font, 1.4f);

		const float BtnW = 280.0f;
		const float BtnH = 60.0f;
		const float BtnX = CenterX - (BtnW * 0.5f);

		const float PlayAgainY = CenterY - 10.0f;
		PlayAgainButtonBox = FBox2D(FVector2D(BtnX, PlayAgainY), FVector2D(BtnX + BtnW, PlayAgainY + BtnH));
		DrawRect(FLinearColor(0.15f, 0.75f, 0.35f, 1.0f), BtnX, PlayAgainY, BtnW, BtnH);

		FString PlayAgainText = TEXT("PLAY AGAIN");
		GetTextSize(PlayAgainText, TextW, TextH, Font, 1.3f);
		DrawText(PlayAgainText, FLinearColor::White, CenterX - (TextW * 0.5f), PlayAgainY + (BtnH - TextH) * 0.5f, Font, 1.3f);

		const float QuitY = CenterY + 70.0f;
		GameOverQuitButtonBox = FBox2D(FVector2D(BtnX, QuitY), FVector2D(BtnX + BtnW, QuitY + BtnH));
		DrawRect(FLinearColor(0.85f, 0.2f, 0.2f, 1.0f), BtnX, QuitY, BtnW, BtnH);

		FString QuitText = TEXT("QUIT GAME");
		GetTextSize(QuitText, TextW, TextH, Font, 1.3f);
		DrawText(QuitText, FLinearColor::White, CenterX - (TextW * 0.5f), QuitY + (BtnH - TextH) * 0.5f, Font, 1.3f);
	}
}

void AZoneHUD::TogglePause()
{
	if (MenuState != EMenuState::Playing && MenuState != EMenuState::Paused)
	{
		return;
	}

	APlayerController* PC = GetOwningPlayerController();
	if (!PC) return;

	if (MenuState == EMenuState::Playing)
	{
		MenuState = EMenuState::Paused;
		PC->bShowMouseCursor = true;
		PC->SetIgnoreMoveInput(true);
		PC->SetIgnoreLookInput(true);
		PC->SetInputMode(FInputModeGameAndUI());
	}
	else if (MenuState == EMenuState::Paused)
	{
		MenuState = EMenuState::Playing;
		PC->bShowMouseCursor = false;
		PC->SetIgnoreMoveInput(false);
		PC->SetIgnoreLookInput(false);
		PC->SetInputMode(FInputModeGameOnly());
	}
}

void AZoneHUD::RequestPlayAgain()
{
	if (APlayerController* PC = GetOwningPlayerController())
	{
		if (AZoneControlCharacter* PlayerChar = Cast<AZoneControlCharacter>(PC->GetPawn()))
		{
			PlayerChar->RequestRoundReset();
		}

		PC->bShowMouseCursor = false;
		PC->SetIgnoreMoveInput(false);
		PC->SetIgnoreLookInput(false);
		PC->SetInputMode(FInputModeGameOnly());
	}

	MenuState = EMenuState::Playing;
}

void AZoneHUD::OnMouseClick()
{
	if (MenuState == EMenuState::Playing) return;

	APlayerController* PC = GetOwningPlayerController();
	if (!PC) return;

	float MouseX, MouseY;
	if (PC->GetMousePosition(MouseX, MouseY))
	{
		FVector2D MousePos(MouseX, MouseY);

		if (MenuState == EMenuState::MainMenu && StartButtonBox.IsInside(MousePos))
		{
			MenuState = EMenuState::NamePrompt;
			EnteredName = TEXT("");
		}
		else if (MenuState == EMenuState::NamePrompt && ConfirmButtonBox.IsInside(MousePos))
		{
			SubmitPlayerName();
		}
		else if (MenuState == EMenuState::Paused)
		{
			if (ResumeButtonBox.IsInside(MousePos))
			{
				TogglePause();
			}
			else if (QuitButtonBox.IsInside(MousePos))
			{
				UKismetSystemLibrary::QuitGame(GetWorld(), PC, EQuitPreference::Quit, false);
			}
		}
		else if (MenuState == EMenuState::GameOver)
		{
			if (PlayAgainButtonBox.IsInside(MousePos))
			{
				RequestPlayAgain();
			}
			else if (GameOverQuitButtonBox.IsInside(MousePos))
			{
				UKismetSystemLibrary::QuitGame(GetWorld(), PC, EQuitPreference::Quit, false);
			}
		}
	}
}

void AZoneHUD::OnAnyKeyPressed(FKey Key)
{
	if (MenuState != EMenuState::NamePrompt) return;

	if (Key == EKeys::Enter)
	{
		SubmitPlayerName();
		return;
	}

	if (Key == EKeys::BackSpace)
	{
		if (EnteredName.Len() > 0)
		{
			EnteredName.LeftChopInline(1);
		}
		return;
	}

	if (EnteredName.Len() < 16)
	{
		FString KeyName = Key.GetDisplayName().ToString();
		if (Key == EKeys::SpaceBar)
		{
			EnteredName += TEXT(" ");
		}
		else if (KeyName.Len() == 1)
		{
			EnteredName += KeyName;
		}
	}
}

void AZoneHUD::SubmitPlayerName()
{
	if (EnteredName.TrimStartAndEnd().IsEmpty())
	{
		EnteredName = TEXT("Player");
	}

	Server_SetPlayerName(EnteredName);

	APlayerController* PC = GetOwningPlayerController();
	if (PC)
	{
		PC->bShowMouseCursor = false;
		PC->SetIgnoreMoveInput(false);
		PC->SetIgnoreLookInput(false);
		PC->SetInputMode(FInputModeGameOnly());
	}

	MenuState = EMenuState::Playing;
}

void AZoneHUD::Server_SetPlayerName_Implementation(const FString& NewName)
{
	APlayerController* PC = GetOwningPlayerController();
	if (PC && PC->PlayerState)
	{
		PC->PlayerState->SetPlayerName(NewName);
	}
}