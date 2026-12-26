#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "PirateHUD.generated.h"

// Plain-text instruments for playtesting. Not the real interface.
UCLASS()
class PIRATESIM_API APirateHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;
};
