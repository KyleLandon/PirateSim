#include "Ship.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Greybox.h"
#include "MarineConversions.h"
#include "Net/UnrealNetwork.h"
#include "PirateGameState.h"
#include "Sailor.h"

namespace
{
	constexpr double DeckM = 0.85;
	constexpr double EyeStandM = 0.92; // capsule half height plus a small gap
	constexpr int32 MaxStepsPerFrame = 24;
}

AShip::AShip()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PrePhysics;
	bReplicates = true;
	bAlwaysRelevant = true;
	SetNetUpdateFrequency(30.f);
	Boat = MakeUnique<marine::SailingBoat>();

	using Greybox::AddPart;
	using Greybox::EShape;
	// Origin is midships at the waterline. +X bow, +Y starboard. Metres.
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	AddPart(this, RootComponent, TEXT("Hull"), EShape::Box, FVector(-0.9, 0, 0.2), FVector(6.2, 2.6, 1.3), TEXT("hull"), true);
	AddPart(this, RootComponent, TEXT("BowPort"), EShape::Box, FVector(2.75, -0.55, 0.2), FVector(2.75, 0.9, 1.3), TEXT("hull"), true, FRotator(0, 22, 0));
	AddPart(this, RootComponent, TEXT("BowStarboard"), EShape::Box, FVector(2.75, 0.55, 0.2), FVector(2.75, 0.9, 1.3), TEXT("hull"), true, FRotator(0, -22, 0));
	AddPart(this, RootComponent, TEXT("Keel"), EShape::Box, FVector(0.2, 0, -0.75), FVector(5.4, 0.18, 0.7), TEXT("hull"), false);
	AddPart(this, RootComponent, TEXT("Planks"), EShape::Box, FVector(-0.9, 0, DeckM - 0.01), FVector(6.0, 2.3, 0.04), TEXT("deck"), true);
	AddPart(this, RootComponent, TEXT("RailPort"), EShape::Box, FVector(-0.9, -1.28, 1.15), FVector(6.2, 0.08, 0.6), TEXT("hull"), true);
	AddPart(this, RootComponent, TEXT("RailStarboard"), EShape::Box, FVector(-0.9, 1.28, 1.15), FVector(6.2, 0.08, 0.6), TEXT("hull"), true);
	AddPart(this, RootComponent, TEXT("RailStern"), EShape::Box, FVector(-3.96, 0, 1.15), FVector(0.08, 2.6, 0.6), TEXT("hull"), true);
	AddPart(this, RootComponent, TEXT("RailBowPort"), EShape::Box, FVector(2.95, -0.86, 1.1), FVector(2.4, 0.08, 0.5), TEXT("hull"), true, FRotator(0, 22, 0));
	AddPart(this, RootComponent, TEXT("RailBowStarboard"), EShape::Box, FVector(2.95, 0.86, 1.1), FVector(2.4, 0.08, 0.5), TEXT("hull"), true, FRotator(0, -22, 0));
	AddPart(this, RootComponent, TEXT("Bowsprit"), EShape::Cylinder, FVector(4.9, 0, 1.25), FVector(0.12, 0.12, 2.4), TEXT("spar"), false, FRotator(-82, 0, 0));
	AddPart(this, RootComponent, TEXT("Mast"), EShape::Cylinder, FVector(1.2, 0, 4.9), FVector(0.2, 0.2, 8.2), TEXT("spar"), true);

	BoomPivot = CreateDefaultSubobject<USceneComponent>(TEXT("BoomPivot"));
	BoomPivot->SetupAttachment(RootComponent);
	BoomPivot->SetRelativeLocation(FVector(120, 0, 295));
	AddPart(this, BoomPivot, TEXT("Boom"), EShape::Cylinder, FVector(-2.3, 0, 0), FVector(0.11, 0.11, 4.6), TEXT("spar"), false, FRotator(90, 0, 0));
	AddPart(this, BoomPivot, TEXT("Mainsail"), EShape::Box, FVector(-2.15, 0, 2.05), FVector(4.0, 0.03, 4.0), TEXT("sail"), false);

	JibPivot = CreateDefaultSubobject<USceneComponent>(TEXT("JibPivot"));
	JibPivot->SetupAttachment(RootComponent);
	JibPivot->SetRelativeLocation(FVector(480, 0, 160));
	AddPart(this, JibPivot, TEXT("Jib"), EShape::Box, FVector(-1.45, 0, 1.75), FVector(2.5, 0.03, 3.2), TEXT("sail"), false);

	PennantPivot = CreateDefaultSubobject<USceneComponent>(TEXT("PennantPivot"));
	PennantPivot->SetupAttachment(RootComponent);
	PennantPivot->SetRelativeLocation(FVector(120, 0, 915));
	AddPart(this, PennantPivot, TEXT("Pennant"), EShape::Box, FVector(-0.6, 0, 0), FVector(1.2, 0.03, 0.22), TEXT("red"), false);

	TillerPivot = CreateDefaultSubobject<USceneComponent>(TEXT("TillerPivot"));
	TillerPivot->SetupAttachment(RootComponent);
	TillerPivot->SetRelativeLocation(FVector(-385, 0, 175));
	AddPart(this, TillerPivot, TEXT("Tiller"), EShape::Box, FVector(0.6, 0, 0), FVector(1.2, 0.07, 0.07), TEXT("spar"), false);

	HelmPoint = CreateDefaultSubobject<USceneComponent>(TEXT("HelmPoint"));
	HelmPoint->SetupAttachment(RootComponent);
	HelmPoint->SetRelativeLocation(FVector(-290, 60, (DeckM + EyeStandM) * 100.0));
}

void AShip::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AShip, Snapshot);
	DOREPLIFETIME(AShip, Helmsman);
	DOREPLIFETIME(AShip, bCrewTrims);
}

void AShip::BeginPlay()
{
	Super::BeginPlay();
	Greybox::Paint(this);

	marine::BoatDefinition Definition;
	Definition.main.area_m2 *= Feel.SailPower;
	Definition.jib.area_m2 *= Feel.SailPower;
	Definition.rudder.area_m2 *= Feel.RudderPower;
	Definition.inertia_kg_m2.z *= Feel.TurnWeight;
	Definition.inertia_kg_m2.x *= Feel.RollWeight;
	Boat = MakeUnique<marine::SailingBoat>(Definition);

	const FVector Start = GetActorLocation();
	Boat->reset(Start.X * 0.01, Start.Y * 0.01, FMath::DegreesToRadians(GetActorRotation().Yaw));
	Previous = Boat->state;
	if (!HasAuthority())
	{
		OnRep_Snapshot();
	}
	ShowPose(1.0);
}

void AShip::Steer(float Helm, float SheetChange, float DeltaSeconds)
{
	// A NaN from a bad client would poison the whole simulation.
	if (!FMath::IsFinite(Helm) || !FMath::IsFinite(SheetChange))
	{
		return;
	}
	Controls.helm = FMath::Clamp(Helm, -1.f, 1.f);
	if (FMath::Abs(SheetChange) > 0.1f)
	{
		bCrewTrims = false;
		const double Step = 0.45 * FMath::Clamp(DeltaSeconds, 0.f, 0.1f) * FMath::Clamp(SheetChange, -1.f, 1.f);
		Controls.sheet = FMath::Clamp(Controls.sheet + Step, 0.0, 1.0);
	}
}

void AShip::ToggleCrewTrim() { bCrewTrims = !bCrewTrims; }

void AShip::CycleSails()
{
	Controls.sail_set = Controls.sail_set > 0.9 ? 0.5 : Controls.sail_set > 0.1 ? 0.0 : 1.0;
}

bool AShip::TakeHelm(ASailor* Sailor)
{
	if (Helmsman && Helmsman != Sailor)
	{
		return false;
	}
	Helmsman = Sailor;
	return true;
}

void AShip::LeaveHelm(ASailor* Sailor)
{
	if (Helmsman == Sailor)
	{
		Helmsman = nullptr;
		Controls.helm = 0.0;
	}
}

FTransform AShip::DeckSpawn(int32 Slot) const
{
	const FVector Local(-60.0 - 80.0 * (Slot % 3), (Slot % 2) ? 45.0 : -45.0, (DeckM + EyeStandM + 0.1) * 100.0);
	return FTransform(FRotator(0.0, GetActorRotation().Yaw, 0.0), GetActorTransform().TransformPosition(Local));
}

void AShip::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Simulate(DeltaSeconds);
	ShowPose(Accumulator / marine::SailingBoat::kStepSeconds);

	if (HasAuthority())
	{
		if (Helmsman && !IsValid(Helmsman))
		{
			Helmsman = nullptr;
			Controls.helm = 0.0;
		}
		const marine::BoatState& S = Boat->state;
		Snapshot.Position = PirateUnits::Raw(S.position_m);
		Snapshot.Rotation = PirateUnits::ToUnreal(S.rotation);
		Snapshot.Velocity = PirateUnits::Raw(S.velocity_mps);
		Snapshot.Omega = PirateUnits::Raw(S.omega_rad_s);
		Snapshot.Boom = static_cast<float>(S.boom_rad);
		Snapshot.Rudder = static_cast<float>(S.rudder);
		Snapshot.Helm = static_cast<float>(Controls.helm);
		Snapshot.Sheet = static_cast<float>(Controls.sheet);
		Snapshot.SailSet = static_cast<float>(Controls.sail_set);
	}
}

void AShip::Simulate(float DeltaSeconds)
{
	APirateGameState* State = GetWorld()->GetGameState<APirateGameState>();
	if (!State)
	{
		return;
	}
	constexpr double Step = marine::SailingBoat::kStepSeconds;
	const marine::TrueWind Wind = State->GetWind();
	marine::WaveDefinition Sea = State->GetSea();
	const double Now = Sea.time_s;

	Accumulator = FMath::Min(Accumulator + DeltaSeconds, Step * MaxStepsPerFrame);
	while (Accumulator >= Step)
	{
		if (bCrewTrims)
		{
			Controls.sheet = Boat->telemetry().best_sheet;
		}
		Previous = Boat->state;
		Sea.time_s = Now - Accumulator;
		Boat->step(Step, Controls, Wind, Sea);
		Accumulator -= Step;
	}
}

void AShip::ShowPose(double Alpha)
{
	const marine::BoatState& S = Boat->state;
	const FQuat Rotation = FQuat::Slerp(PirateUnits::ToUnreal(Previous.rotation), PirateUnits::ToUnreal(S.rotation), Alpha);
	const FVector Centre = FMath::Lerp(PirateUnits::ToUnreal(Previous.position_m), PirateUnits::ToUnreal(S.position_m), Alpha);
	const FVector Offset = Rotation.RotateVector(PirateUnits::ToUnreal(Boat->definition().centre_of_mass_m));
	SetActorLocationAndRotation(Centre - Offset, Rotation);

	// Boom angle is positive to starboard, which is negative yaw for a part pointing aft.
	BoomPivot->SetRelativeRotation(FRotator(0.0, -FMath::RadiansToDegrees(S.boom_rad), 0.0));
	JibPivot->SetRelativeRotation(FRotator(0.0, -FMath::RadiansToDegrees(S.jib_rad), 0.0));
	PennantPivot->SetRelativeRotation(FRotator(0.0, FMath::RadiansToDegrees(Boat->telemetry().apparent_from_rad), 0.0));
	TillerPivot->SetRelativeRotation(FRotator(0.0, -30.0 * S.rudder, 0.0));
	const double Furl = FMath::Max(Controls.sail_set, 0.06);
	BoomPivot->SetRelativeScale3D(FVector(1.0, 1.0, Furl));
	JibPivot->SetRelativeScale3D(FVector(1.0, 1.0, Furl));
}

void AShip::OnRep_Snapshot()
{
	if (Snapshot.Rotation.SizeSquared() < 0.5)
	{
		return; // nothing received yet
	}
	marine::BoatState& S = Boat->state;
	S.position_m = PirateUnits::Raw(Snapshot.Position);
	S.rotation = PirateUnits::ToMarine(Snapshot.Rotation);
	S.velocity_mps = PirateUnits::Raw(Snapshot.Velocity);
	S.omega_rad_s = PirateUnits::Raw(Snapshot.Omega);
	S.boom_rad = Snapshot.Boom;
	S.rudder = Snapshot.Rudder;
	Previous = S;
	Controls.helm = Snapshot.Helm;
	Controls.sheet = Snapshot.Sheet;
	Controls.sail_set = Snapshot.SailSet;
}
