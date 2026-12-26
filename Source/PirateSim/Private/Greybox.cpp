#include "Greybox.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace Greybox
{
	static FLinearColor ColourFromTag(FName Tag)
	{
		if (Tag == TEXT("hull")) { return FLinearColor(0.09f, 0.045f, 0.02f); }
		if (Tag == TEXT("deck")) { return FLinearColor(0.35f, 0.21f, 0.10f); }
		if (Tag == TEXT("spar")) { return FLinearColor(0.20f, 0.11f, 0.05f); }
		if (Tag == TEXT("sail")) { return FLinearColor(0.80f, 0.74f, 0.60f); }
		if (Tag == TEXT("red")) { return FLinearColor(0.70f, 0.03f, 0.02f); }
		return FLinearColor(0.5f, 0.5f, 0.5f);
	}

	UStaticMeshComponent* AddPart(AActor* Owner, USceneComponent* Parent, const TCHAR* Name, EShape Shape,
		const FVector& CentreM, const FVector& SizeM, FName Colour, bool bSolid, const FRotator& Rotation)
	{
		static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
		static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
		static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
		static ConstructorHelpers::FObjectFinder<UMaterialInterface> Material(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

		UStaticMeshComponent* Part = Owner->CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Part->SetupAttachment(Parent);
		Part->SetStaticMesh(Shape == EShape::Box ? Cube.Object : Shape == EShape::Cylinder ? Cylinder.Object : Sphere.Object);
		Part->SetMaterial(0, Material.Object);
		Part->SetRelativeLocation(CentreM * 100.0);
		Part->SetRelativeRotation(Rotation);
		Part->SetRelativeScale3D(SizeM); // engine shapes are 1 m across
		Part->SetCollisionProfileName(bSolid ? UCollisionProfile::BlockAllDynamic_ProfileName : UCollisionProfile::NoCollision_ProfileName);
		Part->ComponentTags.Add(Colour);
		return Part;
	}

	void Paint(AActor* Owner)
	{
		TInlineComponentArray<UStaticMeshComponent*> Parts(Owner);
		for (UStaticMeshComponent* Part : Parts)
		{
			if (Part->ComponentTags.Num() > 0)
			{
				if (UMaterialInstanceDynamic* Material = Part->CreateAndSetMaterialInstanceDynamic(0))
				{
					Material->SetVectorParameterValue(TEXT("Color"), ColourFromTag(Part->ComponentTags[0]));
				}
			}
		}
	}
}
