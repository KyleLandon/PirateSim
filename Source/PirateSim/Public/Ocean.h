#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Ocean.generated.h"

class UDirectionalLightComponent;
class UExponentialHeightFogComponent;
class UProceduralMeshComponent;
class USkyAtmosphereComponent;
class USkyLightComponent;

// Greybox sea plus daylight. The surface uses the same waves as the ship physics,
// so what you see is what the hull feels. Replace the look later, never the waves.
UCLASS()
class PIRATESIM_API AOcean : public AActor
{
	GENERATED_BODY()

public:
	AOcean();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	void UpdateSurface(bool bCreate);

	UPROPERTY(VisibleAnywhere, Category = "Ocean")
	TObjectPtr<UProceduralMeshComponent> Surface;
	UPROPERTY(VisibleAnywhere, Category = "Ocean")
	TObjectPtr<UDirectionalLightComponent> Sun;
	UPROPERTY(VisibleAnywhere, Category = "Ocean")
	TObjectPtr<USkyAtmosphereComponent> Atmosphere;
	UPROPERTY(VisibleAnywhere, Category = "Ocean")
	TObjectPtr<USkyLightComponent> SkyLight;
	UPROPERTY(VisibleAnywhere, Category = "Ocean")
	TObjectPtr<UExponentialHeightFogComponent> Fog;

	TArray<double> GridOffsetsM;
	TArray<FVector> Vertices;
	TArray<FVector> Normals;
};
