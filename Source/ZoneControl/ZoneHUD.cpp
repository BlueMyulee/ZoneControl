#include "ZoneHUD.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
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

		// Bind both Escape (for packaged builds) and P (for testing in Unreal Editor)
		InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &AZoneHUD::TogglePause);
		InputComponent->BindKey(EKeys::P, IE_Pressed, this, &AZoneHUD::TogglePause);
	}
}
void AZoneHUD::DrawHUD()
{
	Super::DrawHUD();

	if (MenuState == EMenuState::Playing || !Canvas)
	{
		return;
	}

	const float CenterX = Canvas->ClipX * 0.5f;
	const float CenterY = Canvas->ClipY * 0.5f;

	// Full-screen translucent dark backdrop
	DrawRect(FLinearColor(0.02f, 0.02f, 0.05f, 0.85f), 0.0f, 0.0f, Canvas->ClipX, Canvas->ClipY);

	UFont* Font = GEngine->GetLargeFont();

	if (MenuState == EMenuState::MainMenu)
	{
		FString Title = TEXT("ZONE CONTROL");
		float TextW, TextH;
		GetTextSize(Title, TextW, TextH, Font, 2.5f);
		DrawText(Title, FLinearColor::White, CenterX - (TextW * 0.5f), CenterY - 140.0f, Font, 2.5f);

		const float BtnW = 260.0f;
		const float BtnH = 65.0f;
		const float BtnX = CenterX - (BtnW * 0.5f);
		const float BtnY = CenterY - 10.0f;
		StartButtonBox = FBox2D(FVector2D(BtnX, BtnY), FVector2D(BtnX + BtnW, BtnY + BtnH));

		DrawRect(FLinearColor(0.1f, 0.55f, 0.95f, 1.0f), BtnX, BtnY, BtnW, BtnH);

		FString BtnText = TEXT("START");
		GetTextSize(BtnText, TextW, TextH, Font, 1.5f);
		DrawText(BtnText, FLinearColor::White, CenterX - (TextW * 0.5f), BtnY + (BtnH - TextH) * 0.5f, Font, 1.5f);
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
		// Paused Title
		FString Title = TEXT("PAUSED");
		float TextW, TextH;
		GetTextSize(Title, TextW, TextH, Font, 2.2f);
		DrawText(Title, FLinearColor::White, CenterX - (TextW * 0.5f), CenterY - 140.0f, Font, 2.2f);

		const float BtnW = 280.0f;
		const float BtnH = 60.0f;
		const float BtnX = CenterX - (BtnW * 0.5f);

		// RESUME GAME Button
		const float ResumeY = CenterY - 30.0f;
		ResumeButtonBox = FBox2D(FVector2D(BtnX, ResumeY), FVector2D(BtnX + BtnW, ResumeY + BtnH));
		DrawRect(FLinearColor(0.15f, 0.75f, 0.35f, 1.0f), BtnX, ResumeY, BtnW, BtnH);

		FString ResumeText = TEXT("RESUME GAME");
		GetTextSize(ResumeText, TextW, TextH, Font, 1.3f);
		DrawText(ResumeText, FLinearColor::White, CenterX - (TextW * 0.5f), ResumeY + (BtnH - TextH) * 0.5f, Font, 1.3f);

		// QUIT GAME Button
		const float QuitY = CenterY + 50.0f;
		QuitButtonBox = FBox2D(FVector2D(BtnX, QuitY), FVector2D(BtnX + BtnW, QuitY + BtnH));
		DrawRect(FLinearColor(0.85f, 0.2f, 0.2f, 1.0f), BtnX, QuitY, BtnW, BtnH);

		FString QuitText = TEXT("QUIT GAME");
		GetTextSize(QuitText, TextW, TextH, Font, 1.3f);
		DrawText(QuitText, FLinearColor::White, CenterX - (TextW * 0.5f), QuitY + (BtnH - TextH) * 0.5f, Font, 1.3f);
	}
}

void AZoneHUD::TogglePause()
{
	// Only allow pausing/unpausing once in active gameplay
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