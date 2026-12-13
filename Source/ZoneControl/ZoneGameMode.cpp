#include "ZoneGameMode.h"
#include "ZoneHUD.h"
#include "ZoneControlCharacter.h"
#include "Engine/Engine.h"
#include "GameFramework/PlayerController.h"
#include "UObject/ConstructorHelpers.h"

AZoneGameMode::AZoneGameMode()
{
	bStartPlayersAsSpectators = false;
	HUDClass = AZoneHUD::StaticClass();

	// Default fallback to C++ character if the Blueprint class cannot be found
	DefaultPawnClass = AZoneControlCharacter::StaticClass();

	// In cooked builds, generated Blueprint classes often resolve best with _C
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

	if (GEngine && NewPlayer)
	{
		const FString PawnName = NewPlayer->GetPawn() ? NewPlayer->GetPawn()->GetName() : TEXT("NONE");
		GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Green, FString::Printf(TEXT("GM: %s | Pawn: %s"), *GetName(), *PawnName));
	}
}