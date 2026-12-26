#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "marine/waves.hpp"
#include "marine/wind.hpp"
#include "PirateGameState.generated.h"

class ABuoy;
class AShip;

// Shared truth about wind, sea, ship and course. Replicated to everyone aboard.
UCLASS()
class PIRATESIM_API APirateGameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	marine::TrueWind GetWind() const;
	// The sea at this instant. Ship physics and the visible ocean both use it.
	const marine::WaveDefinition& GetSea();
	double WaterHeightCm(const FVector& Location);

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Weather")
	float WindKnots = 14.f;

	// Compass direction the wind comes from. 0 is world +X, growing toward +Y.
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Weather")
	float WindFromDegrees = 0.f;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Voyage")
	TObjectPtr<AShip> Ship;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Voyage")
	TArray<TObjectPtr<ABuoy>> Marks;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Voyage")
	int32 NextMark = 0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Voyage")
	double LapStartTime = 0.0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Voyage")
	float LastLapSeconds = 0.f;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Voyage")
	float BestLapSeconds = 0.f;

private:
	marine::WaveDefinition Sea;
	float SeaWindKnots = -1.f;
	float SeaWindFrom = 0.f;
};
