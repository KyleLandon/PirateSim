#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Buoy.generated.h"

// Tall floating course mark.
UCLASS()
class PIRATESIM_API ABuoy : public AActor
{
	GENERATED_BODY()

public:
	ABuoy();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
};
