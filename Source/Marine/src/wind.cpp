#include "marine/wind.hpp"

#include "marine/units.hpp"

#include <cmath>

namespace marine {

Vec3 wind_from_direction(double from_rad) {
  return {std::cos(from_rad), std::sin(from_rad), 0.0};
}

Vec3 wind_toward_direction(double from_rad) { return -wind_from_direction(from_rad); }

Vec3 true_wind_velocity_mps(const TrueWind& wind) {
  return wind_toward_direction(wind.from_rad) * wind.speed_mps;
}

TrueWind true_wind_from_knots(double speed_knots, double from_deg) {
  TrueWind wind;
  wind.speed_mps = knots_to_mps(speed_knots);
  wind.from_rad = deg_to_rad(from_deg);
  return wind;
}

}  // namespace marine
