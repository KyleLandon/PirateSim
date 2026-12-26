#include "PirateGameState.h"

#include "Buoy.h"
#include "MarineConversions.h"
#include "Net/UnrealNetwork.h"
#include "Ship.h"

void APirateGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(APirateGameState, WindKnots);
	DOREPLIFETIME(APirateGameState, WindFromDegrees);
	DOREPLIFETIME(APirateGameState, Ship);
	DOREPLIFETIME(APirateGameState, Marks);
	DOREPLIFETIME(APirateGameState, NextMark);
	DOREPLIFETIME(APirateGameState, LapStartTime);
	DOREPLIFETIME(APirateGameState, LastLapSeconds);
	DOREPLIFETIME(APirateGameState, BestLapSeconds);
}

marine::TrueWind APirateGameState::GetWind() const
{
	return marine::true_wind_from_knots(WindKnots, WindFromDegrees);
}

const marine::WaveDefinition& APirateGameState::GetSea()
{
	if (SeaWindKnots != WindKnots || SeaWindFrom != WindFromDegrees)
	{
		const marine::TrueWind Wind = GetWind();
		Sea = marine::make_wind_sea(Wind.speed_mps, Wind.from_rad);
		SeaWindKnots = WindKnots;
		SeaWindFrom = WindFromDegrees;
	}
	Sea.time_s = GetServerWorldTimeSeconds();
	return Sea;
}

double APirateGameState::WaterHeightCm(const FVector& Location)
{
	return marine::query_water(GetSea(), Location.X * 0.01, Location.Y * 0.01).height_m * 100.0;
}
