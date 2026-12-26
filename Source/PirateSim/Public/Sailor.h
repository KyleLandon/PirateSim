#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Sailor.generated.h"

class AShip;
class UCameraComponent;
class UInputAction;
class UInputMappingContext;

// First-person crew member. Walks the moving deck and can take the helm.
UCLASS()
class PIRATESIM_API ASailor : public ACharacter
{
	GENERATED_BODY()

public:
	ASailor();
	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	bool IsAtHelm() const { return bAtHelm; }
	bool CanTakeHelm() const;

private:
	AShip* FindShip() const;
	float Read(const UInputAction* Action) const;
	void OnInteract();
	void OnCrewTrim();
	void OnSails();
	void RecoverIfOverboard();
	void ApplyHelm();

	UFUNCTION(Server, Reliable)
	void ServerInteract();
	UFUNCTION(Server, Reliable)
	void ServerCrewTrim();
	UFUNCTION(Server, Reliable)
	void ServerSails();
	UFUNCTION(Server, Unreliable)
	void ServerSteer(float Helm, float SheetChange, float DeltaSeconds);
	UFUNCTION()
	void OnRep_AtHelm();

	UPROPERTY(VisibleAnywhere, Category = "Sailor")
	TObjectPtr<UCameraComponent> Camera;

	UPROPERTY(ReplicatedUsing = OnRep_AtHelm)
	bool bAtHelm = false;

	UPROPERTY(Transient) TObjectPtr<UInputMappingContext> Mapping;
	UPROPERTY(Transient) TObjectPtr<UInputAction> ForwardAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> RightAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> LookAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> InteractAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> CrewTrimAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> SailsAction;

	float LastShipYaw = 0.f;
};
