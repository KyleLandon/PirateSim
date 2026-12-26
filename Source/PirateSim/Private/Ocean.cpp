#include "Ocean.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "MarineConversions.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "PirateGameState.h"
#include "ProceduralMeshComponent.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr int32 GridPoints = 129;
	constexpr double HalfSizeM = 3000.0;
	constexpr double SnapM = 4.0;
}

AOcean::AOcean()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostPhysics;
	bReplicates = true;
	bAlwaysRelevant = true;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	Surface = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Surface"));
	Surface->SetupAttachment(RootComponent);
	Surface->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Surface->SetCastShadow(false);
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Material(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	Surface->SetMaterial(0, Material.Object);

	Sun = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Sun"));
	Sun->SetupAttachment(RootComponent);
	Sun->SetMobility(EComponentMobility::Movable);
	Sun->SetRelativeRotation(FRotator(-32.0, 140.0, 0.0));
	Sun->SetIntensity(8.f);
	Sun->SetAtmosphereSunLight(true);

	Atmosphere = CreateDefaultSubobject<USkyAtmosphereComponent>(TEXT("Atmosphere"));
	Atmosphere->SetupAttachment(RootComponent);

	SkyLight = CreateDefaultSubobject<USkyLightComponent>(TEXT("SkyLight"));
	SkyLight->SetupAttachment(RootComponent);
	SkyLight->SetMobility(EComponentMobility::Movable);
	SkyLight->bRealTimeCapture = true;

	Fog = CreateDefaultSubobject<UExponentialHeightFogComponent>(TEXT("Fog"));
	Fog->SetupAttachment(RootComponent);
	Fog->SetFogDensity(0.012f);
}

void AOcean::BeginPlay()
{
	Super::BeginPlay();
	if (GetNetMode() == NM_DedicatedServer)
	{
		SetActorTickEnabled(false);
		return;
	}
	// Fine grid near the camera, stretching out toward the horizon.
	for (int32 i = 0; i < GridPoints; ++i)
	{
		const double T = 2.0 * i / (GridPoints - 1) - 1.0;
		GridOffsetsM.Add(T * 60.0 + FMath::Sign(T) * FMath::Pow(FMath::Abs(T), 5.0) * (HalfSizeM - 60.0));
	}
	Vertices.SetNum(GridPoints * GridPoints);
	Normals.SetNum(GridPoints * GridPoints);
	if (UMaterialInstanceDynamic* Water = Surface->CreateAndSetMaterialInstanceDynamic(0))
	{
		Water->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.012f, 0.07f, 0.10f));
	}
	UpdateSurface(true);
}

void AOcean::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UpdateSurface(false);
}

void AOcean::UpdateSurface(bool bCreate)
{
	FVector Eye = FVector::ZeroVector;
	if (const APlayerController* Player = GetWorld()->GetFirstPlayerController())
	{
		FRotator Unused;
		Player->GetPlayerViewPoint(Eye, Unused);
	}
	// Move in whole steps so vertices do not swim under the camera.
	const double CentreX = FMath::GridSnap(Eye.X * 0.01, SnapM);
	const double CentreY = FMath::GridSnap(Eye.Y * 0.01, SnapM);

	APirateGameState* State = GetWorld()->GetGameState<APirateGameState>();
	const marine::WaveDefinition Calm;
	const marine::WaveDefinition& Sea = State ? State->GetSea() : Calm;

	int32 Index = 0;
	for (int32 Row = 0; Row < GridPoints; ++Row)
	{
		for (int32 Column = 0; Column < GridPoints; ++Column, ++Index)
		{
			const double X = CentreX + GridOffsetsM[Column];
			const double Y = CentreY + GridOffsetsM[Row];
			const marine::WaterSample Sample = marine::displace_rest_point(Sea, X, Y);
			// Distant cells are far larger than a wave, so flatten them.
			const double Far = FMath::Max(FMath::Abs(GridOffsetsM[Column]), FMath::Abs(GridOffsetsM[Row]));
			const double Keep = 1.0 - FMath::SmoothStep(80.0, 260.0, Far);
			Vertices[Index] = PirateUnits::ToUnreal(marine::Vec3{X, Y, 0.0} + Sample.displacement_m * Keep);
			Normals[Index] = FMath::Lerp(FVector::UpVector, PirateUnits::Raw(Sample.normal_world), Keep).GetSafeNormal();
		}
	}

	const TArray<FVector2D> NoUVs;
	const TArray<FColor> NoColours;
	const TArray<FProcMeshTangent> NoTangents;
	if (!bCreate)
	{
		Surface->UpdateMeshSection(0, Vertices, Normals, NoUVs, NoColours, NoTangents);
		return;
	}
	TArray<int32> Triangles;
	Triangles.Reserve((GridPoints - 1) * (GridPoints - 1) * 6);
	for (int32 Row = 0; Row < GridPoints - 1; ++Row)
	{
		for (int32 Column = 0; Column < GridPoints - 1; ++Column)
		{
			const int32 A = Row * GridPoints + Column;
			const int32 B = A + 1;
			const int32 C = A + GridPoints;
			const int32 D = C + 1;
			Triangles.Append({A, C, B, B, C, D});
		}
	}
	Surface->CreateMeshSection(0, Vertices, Triangles, Normals, NoUVs, NoColours, NoTangents, false);
}
