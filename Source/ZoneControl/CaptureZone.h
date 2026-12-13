#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CaptureZone.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class UTextRenderComponent;

UCLASS()
class ZONECONTROL_API ACaptureZone : public AActor
{
	GENERATED_BODY()

public:
	ACaptureZone();
	virtual void Tick(float DeltaTime) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere)
	USphereComponent* TriggerSphere;

	UPROPERTY(VisibleAnywhere)
	UStaticMeshComponent* RingMesh;

	UPROPERTY(VisibleAnywhere)
	UTextRenderComponent* StatusText;

	UPROPERTY(ReplicatedUsing = OnRep_StatusString)
	FString ReplicatedStatus;

	UFUNCTION()
	void OnRep_StatusString();

private:
	TMap<APlayerState*, float> PlayerScores;
	float ScoreToWin = 30.0f; // 30 seconds to win
	bool bGameOver = false;
};