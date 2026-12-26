#pragma once

#include "marine/api.hpp"
#include "marine/vec3.hpp"

#include <vector>

namespace marine {

// One Gerstner component. Direction is the horizontal propagation ("toward")
// unit vector. Steepness Q is dimensionless; 0 is a sine wave.
struct WaveComponent {
  double amplitude_m = 0.0;
  double wavelength_m = 1.0;
  double dir_x = 1.0;
  double dir_y = 0.0;
  double phase_rad = 0.0;
  double steepness = 0.0;
};

struct WaveDefinition {
  double gravity_mps2 = 9.80665;
  double time_s = 0.0;  // synchronized simulation clock, seconds
  std::vector<WaveComponent> waves;
};

struct WaterSample {
  double height_m = 0.0;
  Vec3 normal_world;
  Vec3 velocity_mps;  // local water velocity, including wave orbital motion
  Vec3 displacement_m;
};

// CPU surface query. Works with no renderer. World XY is metres.
// Accounts for Gerstner horizontal displacement by inverting rest position.
MARINE_API WaterSample query_water(const WaveDefinition& waves, double world_x_m, double world_y_m);

// Where the water particle that rests at (x, y) is now. No inversion, so it is
// much cheaper than query_water. Use it to displace a visual ocean grid.
MARINE_API WaterSample displace_rest_point(const WaveDefinition& waves, double rest_x_m, double rest_y_m);

// Five-component sea scaled to wind strength. Waves travel downwind.
MARINE_API WaveDefinition make_wind_sea(double wind_speed_mps, double wind_from_rad);

MARINE_API WaveDefinition make_still_water();

}  // namespace marine
