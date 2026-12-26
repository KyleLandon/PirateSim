#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "marine/sailing.hpp"
#include "Ship.generated.h"

class ASailor;

USTRUCT()
struct FShipSnapshot
{
	GENERATED_BODY()

	UPROPERTY() FVector Position = FVector::ZeroVector;    // metres, centre of mass
	UPROPERTY() FQuat Rotation = FQuat::Identity;
	UPROPERTY() FVector Velocity = FVector::ZeroVector;    // m/s
	UPROPERTY() FVector Omega = FVector::ZeroVector;       // rad/s
	UPROPERTY() float Boom = 0.f;
	UPROPERTY() float Rudder = 0.f;
	UPROPERTY() float Helm = 0.f;
	UPROPERTY() float Sheet = 0.5f;
	UPROPERTY() float SailSet = 1.f;
};

// The knobs that change feel. Tune in a Blueprint child, one at a time.
USTRUCT(BlueprintType)
struct FShipFeel
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feel", meta = (ClampMin = "0.2", ClampMax = "3"))
	float SailPower = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feel", meta = (ClampMin = "0.2", ClampMax = "4"))
	float RudderPower = 1.f;
	// Higher is slower to spin up and slower to stop turning.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feel", meta = (ClampMin = "0.3", ClampMax = "4"))
	float TurnWeight = 1.f;
	// Higher rolls more slowly in waves.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feel", meta = (ClampMin = "0.3", ClampMax = "4"))
	float RollWeight = 1.f;
};

// Eight metre gaff sloop. The server runs the tested sailing model and owns the
// hull. Clients run the same model between server updates to stay smooth.
UCLASS()
class PIRATESIM_API AShip : public AActor
{
	GENERATED_BODY()

public:
	AShip();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	// Server only.
	void Steer(float Helm, float SheetChange, float DeltaSeconds);
	void ToggleCrewTrim();
	void CycleSails();
	bool TakeHelm(ASailor* Sailor);
	void LeaveHelm(ASailor* Sailor);

	FTransform DeckSpawn(int32 Slot) const;
	const marine::Telemetry& GetTelemetry() const { return Boat->telemetry(); }
	const marine::BoatState& GetBoat() const { return Boat->state; }
	float GetSheet() const { return static_cast<float>(Controls.sheet); }
	float GetSailSet() const { return static_cast<float>(Controls.sail_set); }

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ship")
	TObjectPtr<USceneComponent> HelmPoint;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Ship")
	TObjectPtr<ASailor> Helmsman;

	// The crew trims the sails until a player touches the sheet.
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Ship")
	bool bCrewTrims = true;

	UPROPERTY(EditAnywhere, Category = "Feel")
	FShipFeel Feel;

private:
	UFUNCTION()
	void OnRep_Snapshot();
	void Simulate(float DeltaSeconds);
	void ShowPose(double Alpha);

	UPROPERTY(ReplicatedUsing = OnRep_Snapshot)
	FShipSnapshot Snapshot;

	UPROPERTY(VisibleAnywhere, Category = "Ship")
	TObjectPtr<USceneComponent> BoomPivot;
	UPROPERTY(VisibleAnywhere, Category = "Ship")
	TObjectPtr<USceneComponent> JibPivot;
	UPROPERTY(VisibleAnywhere, Category = "Ship")
	TObjectPtr<USceneComponent> PennantPivot;
	UPROPERTY(VisibleAnywhere, Category = "Ship")
	TObjectPtr<USceneComponent> TillerPivot;

	TUniquePtr<marine::SailingBoat> Boat;
	marine::BoatState Previous;
	marine::Controls Controls;
	double Accumulator = 0.0;
};
