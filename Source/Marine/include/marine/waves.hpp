#pragma once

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
WaterSample query_water(const WaveDefinition& waves, double world_x_m, double world_y_m);

WaveDefinition make_still_water();

}  // namespace marine
