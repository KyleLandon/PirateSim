#pragma once

#include "marine/vec3.hpp"

namespace marine {

// Marine math library units: SI throughout.
// Length metre, time second, mass kilogram, force newton, torque newton-metre,
// angles radian unless a name ends in _deg.

inline constexpr double kPi = 3.14159265358979323846;
inline constexpr double kGravityMps2 = 9.80665;
inline constexpr double kNauticalMileM = 1852.0;
inline constexpr double kSecondsPerHour = 3600.0;
inline constexpr double kKnotToMps = kNauticalMileM / kSecondsPerHour;  // 0.514444...
inline constexpr double kMpsToKnot = kSecondsPerHour / kNauticalMileM;

inline constexpr double deg_to_rad(double deg) { return deg * kPi / 180.0; }
inline constexpr double rad_to_deg(double rad) { return rad * 180.0 / kPi; }
inline constexpr double knots_to_mps(double knots) { return knots * kKnotToMps; }
inline constexpr double mps_to_knots(double mps) { return mps * kMpsToKnot; }

// Unreal Engine length unit: 1 UU = 1 centimetre.
inline constexpr double kMetresToUnreal = 100.0;
inline constexpr double kUnrealToMetres = 0.01;

// Chaos / Unreal gameplay force uses kg * UU / s^2.
// 1 N = 1 kg m / s^2 = 100 kg cm / s^2.
inline constexpr double kNewtonsToUnrealForce = 100.0;
inline constexpr double kUnrealForceToNewtons = 0.01;

// Torque: 1 N m = 1 kg m^2 / s^2 = 10000 kg cm^2 / s^2.
inline constexpr double kNewtonMetresToUnrealTorque = 10000.0;
inline constexpr double kUnrealTorqueToNewtonMetres = 0.0001;

}  // namespace marine
