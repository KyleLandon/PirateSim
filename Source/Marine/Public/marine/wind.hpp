#pragma once

#include "marine/api.hpp"
#include "marine/vec3.hpp"

namespace marine {

// Horizontal true wind. Speed is metres per second.
struct TrueWind {
  double speed_mps = 0.0;
  // Direction the wind comes FROM, radians, 0 = from +X, increasing toward +Y.
  double from_rad = 0.0;
};

// Unit vector pointing toward the meteorological source.
MARINE_API Vec3 wind_from_direction(double from_rad);

// Unit vector pointing in the direction the air is moving.
MARINE_API Vec3 wind_toward_direction(double from_rad);

// Air velocity in world SI units. Z is zero for the baseline field.
MARINE_API Vec3 true_wind_velocity_mps(const TrueWind& wind);

MARINE_API TrueWind true_wind_from_knots(double speed_knots, double from_deg);

}  // namespace marine
