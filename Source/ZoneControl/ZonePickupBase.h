#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Sound/SoundBase.h"
#include "ZonePickupBase.generated.h"


class USphereComponent;
class UStaticMeshComponent;
class UMaterialInterface;

UENUM(BlueprintType)
enum class EZonePickupType : uint8
{
	Points    UMETA(DisplayName = "Extra Points"),
	Health    UMETA(DisplayName = "Health Points"),
	MedKit    UMETA(DisplayName = "Full Health Kit"),
	ExtraLife UMETA(DisplayName = "Extra Life")
};

UCLASS()
class ZONECONTROL_API AZonePickupBase : public AActor
{
	GENERATED_BODY()

public:
	AZonePickupBase();
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio")
	TObjectPtr<USoundBase> PickupSound;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USphereComponent> CollisionSphere;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> MeshComp;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pickup")
	bool bRandomizeTypeOnSpawn = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pickup")
	EZonePickupType PickupType = EZonePickupType::Points;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pickup")
	int32 PointValue = 25;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pickup")
	float HealAmount = 35.f;

	UFUNCTION()
	void OnPickupOverlap(
		UPrimitiveComponent* OverlappedComp,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult
	);

private:
	void ApplyVisualsForType();
};