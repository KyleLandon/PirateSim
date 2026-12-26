#pragma once

#include "CoreMinimal.h"
#include "marine/quat.hpp"
#include "marine/units.hpp"
#include "marine/vec3.hpp"

// The only place sailing units (metres) meet Unreal units (centimetres).
namespace PirateUnits
{
	inline FVector ToUnreal(const marine::Vec3& Metres) { return FVector(Metres.x, Metres.y, Metres.z) * 100.0; }
	inline marine::Vec3 ToMetres(const FVector& Cm) { return {Cm.X * 0.01, Cm.Y * 0.01, Cm.Z * 0.01}; }
	inline FQuat ToUnreal(const marine::Quat& Q) { return FQuat(Q.x, Q.y, Q.z, Q.w); }
	inline marine::Quat ToMarine(const FQuat& Q) { return {Q.X, Q.Y, Q.Z, Q.W}; }
	inline FVector Raw(const marine::Vec3& V) { return FVector(V.x, V.y, V.z); }
	inline marine::Vec3 Raw(const FVector& V) { return {V.X, V.Y, V.Z}; }
}
