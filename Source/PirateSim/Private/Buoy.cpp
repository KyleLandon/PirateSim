#include "Buoy.h"

#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "Greybox.h"
#include "PirateGameState.h"

ABuoy::ABuoy()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Greybox::AddPart(this, RootComponent, TEXT("Float"), Greybox::EShape::Sphere, FVector(0, 0, 0), FVector(2.5, 2.5, 1.8), TEXT("red"), false);
	Greybox::AddPart(this, RootComponent, TEXT("Pole"), Greybox::EShape::Cylinder, FVector(0, 0, 4), FVector(0.25, 0.25, 8), TEXT("spar"), false);
	Greybox::AddPart(this, RootComponent, TEXT("Flag"), Greybox::EShape::Box, FVector(0.9, 0, 7.3), FVector(1.8, 0.06, 1.2), TEXT("red"), false);
}

void ABuoy::BeginPlay()
{
	Super::BeginPlay();
	Greybox::Paint(this);
}

void ABuoy::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (APirateGameState* State = GetWorld()->GetGameState<APirateGameState>())
	{
		FVector Location = GetActorLocation();
		Location.Z = State->WaterHeightCm(Location);
		SetActorLocation(Location);
	}
}
