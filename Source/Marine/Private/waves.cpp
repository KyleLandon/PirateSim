#include "marine/waves.hpp"

#include "marine/units.hpp"

#include <cmath>

namespace marine {
namespace {

struct RestSample {
  double dx = 0.0;
  double dy = 0.0;
  double height = 0.0;
  Vec3 velocity;
  Vec3 tangent_x{1.0, 0.0, 0.0};
  Vec3 tangent_y{0.0, 1.0, 0.0};
};

WaveComponent normalized_component(WaveComponent wave) {
  const double len = std::sqrt(wave.dir_x * wave.dir_x + wave.dir_y * wave.dir_y);
  if (len > 0.0) {
    wave.dir_x /= len;
    wave.dir_y /= len;
  } else {
    wave.dir_x = 1.0;
    wave.dir_y = 0.0;
  }
  if (wave.wavelength_m <= 0.0) {
    wave.wavelength_m = 1.0;
  }
  if (wave.steepness < 0.0) {
    wave.steepness = 0.0;
  }
  return wave;
}

RestSample evaluate_rest(const WaveDefinition& def, double rest_x, double rest_y) {
  RestSample sample;
  for (const WaveComponent& raw : def.waves) {
    const WaveComponent wave = normalized_component(raw);
    const double k = 2.0 * kPi / wave.wavelength_m;
    const double omega = std::sqrt(def.gravity_mps2 * k);
    const double theta =
        k * (wave.dir_x * rest_x + wave.dir_y * rest_y) - omega * def.time_s + wave.phase_rad;
    const double s = std::sin(theta);
    const double c = std::cos(theta);
    const double qa = wave.steepness * wave.amplitude_m;

    sample.dx += qa * wave.dir_x * c;
    sample.dy += qa * wave.dir_y * c;
    sample.height += wave.amplitude_m * s;

    // Lagrangian particle velocity: d/dt of the Gerstner displacement.
    // theta = k*(D·rest) - omega*t + phase, so d(theta)/dt = -omega.
    // d/dt [qa * D * cos(theta)] = +qa * D * omega * sin(theta)
    // d/dt [A * sin(theta)] = -A * omega * cos(theta)
    sample.velocity.x += qa * wave.dir_x * omega * s;
    sample.velocity.y += qa * wave.dir_y * omega * s;
    sample.velocity.z += -wave.amplitude_m * omega * c;

    const double wa = k * wave.amplitude_m;
    sample.tangent_x.x += -wave.steepness * wa * wave.dir_x * wave.dir_x * s;
    sample.tangent_x.y += -wave.steepness * wa * wave.dir_x * wave.dir_y * s;
    sample.tangent_x.z += wa * wave.dir_x * c;
    sample.tangent_y.x += -wave.steepness * wa * wave.dir_y * wave.dir_x * s;
    sample.tangent_y.y += -wave.steepness * wa * wave.dir_y * wave.dir_y * s;
    sample.tangent_y.z += wa * wave.dir_y * c;
  }
  return sample;
}

WaterSample to_water_sample(const RestSample& sample) {
  WaterSample out;
  out.height_m = sample.height;
  out.velocity_mps = sample.velocity;
  out.displacement_m = {sample.dx, sample.dy, sample.height};
  out.normal_world = normalized(cross_unreal(sample.tangent_x, sample.tangent_y));
  if (out.normal_world.z < 0.0) {
    out.normal_world = -out.normal_world;
  }
  if (length(out.normal_world) <= 0.0) {
    out.normal_world = {0.0, 0.0, 1.0};
  }
  return out;
}

}  // namespace

WaveDefinition make_still_water() {
  WaveDefinition def;
  def.gravity_mps2 = kGravityMps2;
  def.time_s = 0.0;
  return def;
}

WaterSample query_water(const WaveDefinition& waves, double world_x_m, double world_y_m) {
  double rest_x = world_x_m;
  double rest_y = world_y_m;
  for (int i = 0; i < 8; ++i) {
    const RestSample sample = evaluate_rest(waves, rest_x, rest_y);
    rest_x = world_x_m - sample.dx;
    rest_y = world_y_m - sample.dy;
  }

  return to_water_sample(evaluate_rest(waves, rest_x, rest_y));
}

WaterSample displace_rest_point(const WaveDefinition& waves, double rest_x_m, double rest_y_m) {
  return to_water_sample(evaluate_rest(waves, rest_x_m, rest_y_m));
}

WaveDefinition make_wind_sea(double wind_speed_mps, double wind_from_rad) {
  // Artistic fit, not a spectrum: about 0.25 m of significant wave height at
  // 6 m/s and 1.4 m at 13 m/s, growing with the square of wind speed.
  struct Shape {
    double share;
    double length_factor;
    double spread_rad;
    double phase_rad;
  };
  constexpr Shape kShapes[] = {
      {0.60, 1.00, 0.10, 0.0},  {0.45, 0.62, -0.35, 1.7}, {0.30, 0.41, 0.50, 3.9},
      {0.18, 0.23, -0.75, 5.1}, {0.10, 0.13, 0.95, 2.4},
  };
  const double speed = std::fmax(0.0, wind_speed_mps);
  const double significant_height = std::fmin(0.0083 * speed * speed, 3.0);
  const double main_length = std::fmin(8.0 + 2.6 * speed, 60.0);
  const double toward = wind_from_rad + kPi;

  WaveDefinition def = make_still_water();
  for (const Shape& shape : kShapes) {
    WaveComponent wave;
    wave.amplitude_m = 0.42 * significant_height * shape.share;
    wave.wavelength_m = main_length * shape.length_factor;
    wave.dir_x = std::cos(toward + shape.spread_rad);
    wave.dir_y = std::sin(toward + shape.spread_rad);
    wave.phase_rad = shape.phase_rad;
    wave.steepness = 0.7;
    def.waves.push_back(wave);
  }
  return def;
}

}  // namespace marine
