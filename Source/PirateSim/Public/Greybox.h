#pragma once

#include "CoreMinimal.h"

class AActor;
class USceneComponent;
class UStaticMeshComponent;

// Builds placeholder art from engine shapes, so the prototype needs no assets.
namespace Greybox
{
	enum class EShape : uint8 { Box, Cylinder, Sphere };

	// Constructor only. Centre and Size are in metres. Colour is a tag read by Paint().
	UStaticMeshComponent* AddPart(AActor* Owner, USceneComponent* Parent, const TCHAR* Name, EShape Shape,
		const FVector& CentreM, const FVector& SizeM, FName Colour, bool bSolid, const FRotator& Rotation = FRotator::ZeroRotator);

	// Call from BeginPlay.
	void Paint(AActor* Owner);
}
