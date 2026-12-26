#include "PirateHUD.h"

#include "Buoy.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "marine/units.hpp"
#include "PirateGameState.h"
#include "Sailor.h"
#include "Ship.h"

void APirateHUD::DrawHUD()
{
	Super::DrawHUD();
	const APirateGameState* State = GetWorld()->GetGameState<APirateGameState>();
	const ASailor* Sailor = Cast<ASailor>(GetOwningPawn());
	if (!State || !State->Ship || !Canvas)
	{
		return;
	}
	const AShip* Ship = State->Ship;
	const marine::Telemetry& T = Ship->GetTelemetry();
	const float Scale = FMath::Max(1.f, Canvas->SizeY / 900.f);
	float Y = 30.f * Scale;
	const auto Line = [&](const FString& Text, const FLinearColor& Colour)
	{
		DrawText(Text, Colour, 30.f * Scale, Y, nullptr, 1.3f * Scale);
		Y += 24.f * Scale;
	};
	const FLinearColor Ink(0.95f, 0.92f, 0.82f);
	const FLinearColor Alert(1.f, 0.55f, 0.2f);

	const double From = marine::rad_to_deg(T.apparent_from_rad);
	Line(FString::Printf(TEXT("Speed %.1f kn    Heel %.0f deg"), marine::mps_to_knots(T.speed_mps), FMath::Abs(marine::rad_to_deg(marine::heel_rad(Ship->GetBoat())))), Ink);
	Line(FString::Printf(TEXT("Wind %.0f kn, %.0f deg off the %s bow"), State->WindKnots, FMath::Abs(From), From >= 0.0 ? TEXT("starboard") : TEXT("port")), Ink);
	Line(FString::Printf(TEXT("Sheet %.0f%% out (%s)    Sails %.0f%%"), Ship->GetSheet() * 100.f, Ship->bCrewTrims ? TEXT("crew trims") : TEXT("you trim"), Ship->GetSailSet() * 100.f), Ink);
	if (Ship->GetSailSet() > 0.1f)
	{
		if (FMath::Abs(From) < 35.0)
		{
			Line(TEXT("Too close to the wind: hold the helm over to turn away"), Alert);
		}
		else if (!Ship->bCrewTrims && T.luffing)
		{
			Line(TEXT("Sail is flapping: haul in with W"), Alert);
		}
		else if (!Ship->bCrewTrims && Ship->GetSheet() < T.best_sheet - 0.2)
		{
			Line(TEXT("Sail is choked: ease out with S"), Alert);
		}
	}
	if (State->Marks.IsValidIndex(State->NextMark) && State->Marks[State->NextMark])
	{
		const FVector To = State->Marks[State->NextMark]->GetActorLocation() - Ship->GetActorLocation();
		const double Bearing = FMath::FindDeltaAngleDegrees(static_cast<double>(Ship->GetActorRotation().Yaw), FMath::RadiansToDegrees(FMath::Atan2(To.Y, To.X)));
		Line(FString::Printf(TEXT("Buoy %d: %.0f m, %.0f deg to %s"), State->NextMark + 1, To.Size2D() * 0.01, FMath::Abs(Bearing), Bearing >= 0.0 ? TEXT("starboard") : TEXT("port")), Ink);
	}
	const double Lap = State->LapStartTime > 0.0 ? State->GetServerWorldTimeSeconds() - State->LapStartTime : 0.0;
	Line(FString::Printf(TEXT("Lap %.0f s    Last %.0f s    Best %.0f s"), Lap, State->LastLapSeconds, State->BestLapSeconds), Ink);

	Y = Canvas->SizeY - 60.f * Scale;
	if (Sailor && Sailor->IsAtHelm())
	{
		Line(TEXT("A/D steer    W/S haul or ease sheet    T crew trim    F reef    E leave helm"), Ink);
	}
	else if (Sailor && Sailor->CanTakeHelm())
	{
		Line(TEXT("E take the helm"), Alert);
	}
	else
	{
		Line(TEXT("WASD walk    Mouse look    The tiller is at the stern"), Ink);
	}
}
