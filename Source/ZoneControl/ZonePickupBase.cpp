#include "ZonePickupBase.h"
#include "ZoneGameMode.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"
#include "ZoneControlCharacter.h"
#include "Kismet/GameplayStatics.h"

AZonePickupBase::AZonePickupBase()//Setting up constructor
{
	bReplicates = true;

	CollisionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("CollisionSphere"));
	CollisionSphere->InitSphereRadius(75.f);
	CollisionSphere->SetCollisionProfileName(TEXT("Trigger"));
	RootComponent = CollisionSphere;

	MeshComp = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MeshComp"));
	MeshComp->SetupAttachment(RootComponent);
	MeshComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	MeshComp->SetRelativeScale3D(FVector(0.6f));

	//Setting basic mesh because I really cannot make any meshes within the timeframe
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMeshAsset(
		TEXT("/Engine/BasicShapes/Sphere.Sphere")
	);
	if (SphereMeshAsset.Succeeded())
	{
		MeshComp->SetStaticMesh(SphereMeshAsset.Object);
	}

	//Some materials and allat 
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BaseMatAsset(
		TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")
	);
	if (BaseMatAsset.Succeeded())
	{
		MeshComp->SetMaterial(0, BaseMatAsset.Object);
	}
}

void AZonePickupBase::BeginPlay()
{
	Super::BeginPlay();

	if (HasAuthority() && bRandomizeTypeOnSpawn)
	{
		const int32 RandomIndex = FMath::RandRange(0, static_cast<int32>(EZonePickupType::ExtraLife)); //SPAWN AT RANDOM LOCATION!!!!!
		PickupType = static_cast<EZonePickupType>(RandomIndex);
	}

	ApplyVisualsForType();

	if (HasAuthority() && CollisionSphere)
	{
		CollisionSphere->OnComponentBeginOverlap.AddDynamic(this, &AZonePickupBase::OnPickupOverlap); //If collided then do inof one of the things
	}
}

void AZonePickupBase::ApplyVisualsForType() //Stuff to add a bit of flare
{
	if (!MeshComp)
	{
		return;
	}

	UMaterialInstanceDynamic* DynMat = MeshComp->CreateAndSetMaterialInstanceDynamic(0);
	if (!DynMat)
	{
		return;
	}

	//Colors to tell the pickups apart. Coincidentally Pacman xd
	FLinearColor TintColor = FLinearColor::White;
	switch (PickupType)
	{
	case EZonePickupType::Points:
		TintColor = FLinearColor(1.f, 0.8f, 0.1f, 1.f); // Yella
		break;
	case EZonePickupType::Health:
		TintColor = FLinearColor(0.15f, 0.9f, 0.25f, 1.f); // GreeeEN
		break;
	case EZonePickupType::MedKit:
		TintColor = FLinearColor(0.1f, 0.85f, 0.95f, 1.f); // Cyan
		break;
	case EZonePickupType::ExtraLife:
		TintColor = FLinearColor(0.95f, 0.2f, 0.5f, 1.f); //Purp
		break;
	}

	DynMat->SetVectorParameterValue(TEXT("Color"), TintColor);
}


//On collision enter basically, and depending on what type of pickup it is, changes values.
void AZonePickupBase::OnPickupOverlap(
	UPrimitiveComponent* OverlappedComp,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult
)
{
	if (!HasAuthority() || !OtherActor)
	{
		return;
	}

	AZoneControlCharacter* PlayerChar = Cast<AZoneControlCharacter>(OtherActor);
	if (!PlayerChar)
	{
		return;
	}

	switch (PickupType)
	{
	case EZonePickupType::Points:
		AZoneGameMode::NotifyScoreChanged(this, PointValue);
		break;
	case EZonePickupType::Health:
		PlayerChar->Health = FMath::Clamp(PlayerChar->Health + HealAmount, 0.f, PlayerChar->MaxHealth);
		break;
	case EZonePickupType::MedKit:
		PlayerChar->Health = PlayerChar->MaxHealth;
		break;
	case EZonePickupType::ExtraLife:
		PlayerChar->Lives += 1;
		break;
	}
	if (PickupSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, PickupSound, GetActorLocation());
	}

	Destroy();
}