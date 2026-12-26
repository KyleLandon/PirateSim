#include "PirateGameMode.h"

#include "Buoy.h"
#include "Engine/World.h"
#include "Ocean.h"
#include "PirateGameState.h"
#include "PirateHUD.h"
#include "Sailor.h"
#include "Ship.h"

APirateGameMode::APirateGameMode()
{
	PrimaryActorTick.bCanEverTick = true;
	DefaultPawnClass = ASailor::StaticClass();
	GameStateClass = APirateGameState::StaticClass();
	HUDClass = APirateHUD::StaticClass();
}

void APirateGameMode::BuildVoyage()
{
	APirateGameState* State = GetGameState<APirateGameState>();
	if (!State || State->Ship)
	{
		return;
	}
	UWorld* World = GetWorld();
	World->SpawnActor<AOcean>(FVector::ZeroVector, FRotator::ZeroRotator);
	State->Ship = World->SpawnActor<AShip>(FVector::ZeroVector, FRotator(0.0, 90.0, 0.0));
	// Wind comes from +X, so the legs are: across the wind, upwind, downwind.
	const FVector Marks[] = {FVector(0, 22000, 0), FVector(20000, 13000, 0), FVector(-9000, 3000, 0)};
	for (const FVector& Mark : Marks)
	{
		State->Marks.Add(World->SpawnActor<ABuoy>(Mark, FRotator::ZeroRotator));
	}
}

void APirateGameMode::RestartPlayer(AController* NewPlayer)
{
	// Players can arrive before BeginPlay, so the ship must be ready here.
	BuildVoyage();
	const APirateGameState* State = GetGameState<APirateGameState>();
	if (!State || !State->Ship)
	{
		Super::RestartPlayer(NewPlayer);
		return;
	}
	RestartPlayerAtTransform(NewPlayer, State->Ship->DeckSpawn(SpawnedPlayers++));
}

void APirateGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	APirateGameState* State = GetGameState<APirateGameState>();
	if (!State || !State->Ship || !State->Marks.IsValidIndex(State->NextMark) || !State->Marks[State->NextMark])
	{
		return;
	}
	if (FVector::Dist2D(State->Ship->GetActorLocation(), State->Marks[State->NextMark]->GetActorLocation()) > 1800.0)
	{
		return;
	}
	if (State->NextMark == 0)
	{
		const double Now = State->GetServerWorldTimeSeconds();
		if (State->LapStartTime > 0.0)
		{
			State->LastLapSeconds = static_cast<float>(Now - State->LapStartTime);
			State->BestLapSeconds = State->BestLapSeconds > 0.f ? FMath::Min(State->BestLapSeconds, State->LastLapSeconds) : State->LastLapSeconds;
		}
		State->LapStartTime = Now;
	}
	State->NextMark = (State->NextMark + 1) % State->Marks.Num();
}

void APirateGameMode::Wind(float Knots, float FromDegrees)
{
	if (APirateGameState* State = GetGameState<APirateGameState>())
	{
		State->WindKnots = FMath::Clamp(Knots, 0.f, 45.f);
		State->WindFromDegrees = FMath::Fmod(FromDegrees, 360.f);
	}
}
