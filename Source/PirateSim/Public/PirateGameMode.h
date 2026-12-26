#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "PirateGameMode.generated.h"

// Builds the greybox voyage in code: sea, ship, and a three-buoy course.
UCLASS()
class PIRATESIM_API APirateGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	APirateGameMode();
	virtual void Tick(float DeltaSeconds) override;
	virtual void RestartPlayer(AController* NewPlayer) override;

	// Console, host only: "Wind 25 90" sets knots and the direction it blows from.
	UFUNCTION(Exec)
	void Wind(float Knots, float FromDegrees);

private:
	void BuildVoyage();
	int32 SpawnedPlayers = 0;
};
