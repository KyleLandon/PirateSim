#include "marine/axes.hpp"
#include "marine/boat_definition.hpp"
#include "marine/sea_definition.hpp"
#include "marine/units.hpp"
#include "marine/unreal_boundary.hpp"
#include "marine/waves.hpp"
#include "marine/wind.hpp"

#include <cmath>
#include <iostream>
#include <string>
#include <vector>

namespace {

int g_failures = 0;
int g_checks = 0;

void check(bool condition, const std::string& message) {
  ++g_checks;
  if (!condition) {
    ++g_failures;
    std::cerr << "FAIL: " << message << "\n";
  }
}

void check_near(double actual, double expected, double eps, const std::string& message) {
  check(std::fabs(actual - expected) <= eps,
        message + " actual=" + std::to_string(actual) + " expected=" + std::to_string(expected));
}

void check_vec(const marine::Vec3& actual, const marine::Vec3& expected, double eps,
               const std::string& message) {
  check(marine::nearly_equal(actual, expected, eps),
        message + " actual=(" + std::to_string(actual.x) + "," + std::to_string(actual.y) + "," +
            std::to_string(actual.z) + ")");
}

std::string config_path(const std::string& name) {
  return std::string(MARINE_CONFIG_DIR) + "/" + name;
}

}  // namespace

int main() {
  using namespace marine;

  check_near(knots_to_mps(1.0), 1852.0 / 3600.0, 1e-12, "1 knot to m/s");
  check_near(mps_to_knots(knots_to_mps(12.0)), 12.0, 1e-12, "12 knot round trip");
  check_near(deg_to_rad(180.0), kPi, 1e-12, "180 deg to rad");
  check_near(rad_to_deg(kPi / 2.0), 90.0, 1e-12, "pi/2 rad to deg");

  const Vec3 x_axis{1.0, 0.0, 0.0};
  const Vec3 y_axis{0.0, 1.0, 0.0};
  check_vec(cross_unreal(x_axis, y_axis), {0.0, 0.0, 1.0}, 0.0, "left-handed +X cross +Y = +Z");

  const Vec3 pos_m{8.0, -2.7, 1.2};
  const Vec3 pos_uu = position_m_to_uu(pos_m);
  check_vec(pos_uu, {800.0, -270.0, 120.0}, 1e-12, "position m to UU keeps axis signs");
  check_vec(position_uu_to_m(pos_uu), pos_m, 1e-12, "position UU round trip");

  const Vec3 vel_mps{3.0, -0.5, 0.25};
  check_vec(velocity_uu_to_mps(velocity_mps_to_uu(vel_mps)), vel_mps, 1e-12, "velocity round trip");
  check_vec(velocity_mps_to_uu(vel_mps), {300.0, -50.0, 25.0}, 1e-12, "velocity m/s to UU/s");

  const Vec3 force_n{10.0, -4.0, 2.0};
  check_vec(force_n_to_uu(force_n), {1000.0, -400.0, 200.0}, 1e-12, "1 N = 100 UU force");
  check_vec(force_uu_to_n(force_n_to_uu(force_n)), force_n, 1e-12, "force round trip");

  const Vec3 torque_nm{1.0, -2.0, 3.0};
  check_vec(torque_nm_to_uu(torque_nm), {10000.0, -20000.0, 30000.0}, 1e-9, "1 N m = 10000 UU torque");
  check_vec(torque_uu_to_nm(torque_nm_to_uu(torque_nm)), torque_nm, 1e-12, "torque round trip");
  check_near(length_m_to_uu(1.0), 100.0, 0.0, "1 m reference is 100 UU");

  const TrueWind from_plus_x = true_wind_from_knots(10.0, 0.0);
  const Vec3 vel_from_plus_x = true_wind_velocity_mps(from_plus_x);
  check(vel_from_plus_x.x < 0.0, "wind from +X blows toward -X");
  check_near(vel_from_plus_x.y, 0.0, 1e-12, "wind from +X has no Y velocity");
  check_near(length(vel_from_plus_x), knots_to_mps(10.0), 1e-12, "10 knot wind speed in m/s");
  check_vec(wind_from_direction(0.0), {1.0, 0.0, 0.0}, 1e-12, "from heading 0 is +X");
  check_vec(wind_toward_direction(0.0), {-1.0, 0.0, 0.0}, 1e-12, "toward heading 0 is -X");

  const TrueWind from_plus_y = true_wind_from_knots(8.0, 90.0);
  const Vec3 vel_from_plus_y = true_wind_velocity_mps(from_plus_y);
  check_near(vel_from_plus_y.x, 0.0, 1e-12, "wind from +Y has no X velocity");
  check(vel_from_plus_y.y < 0.0, "wind from +Y blows toward -Y");

  const WaveDefinition still = make_still_water();
  const WaterSample still_sample = query_water(still, 12.0, -4.0);
  check_near(still_sample.height_m, 0.0, 1e-12, "still water height");
  check_vec(still_sample.normal_world, {0.0, 0.0, 1.0}, 1e-12, "still water normal up");
  check_vec(still_sample.velocity_mps, {}, 1e-12, "still water velocity");

  WaveDefinition sine;
  sine.gravity_mps2 = kGravityMps2;
  sine.time_s = 0.0;
  sine.waves.push_back(WaveComponent{0.5, 8.0, 1.0, 0.0, 0.0, 0.0});
  const WaterSample crest = query_water(sine, 2.0, 0.0);  // lambda/4, sine crest for this phase
  check_near(crest.height_m, 0.5, 1e-9, "Q=0 sine crest at x=lambda/4");
  const WaterSample trough = query_water(sine, 6.0, 0.0);
  check_near(trough.height_m, -0.5, 1e-9, "Q=0 sine trough at x=3 lambda/4");

  WaveDefinition gerstner = sine;
  gerstner.waves[0].steepness = 0.6;
  const double rest_x = 1.25;
  const double k = 2.0 * kPi / 8.0;
  const double theta = k * rest_x;
  const double expected_dx = 0.6 * 0.5 * std::cos(theta);
  const double expected_height = 0.5 * std::sin(theta);
  const double world_x = rest_x + expected_dx;
  const WaterSample g = query_water(gerstner, world_x, 0.0);
  check_near(g.height_m, expected_height, 1e-6,
             "Gerstner query inverts horizontal displacement");
  check_near(g.displacement_m.x, expected_dx, 1e-6, "Gerstner recovered horizontal displacement");
  check(std::fabs(world_x - rest_x) > 1e-3, "steep Gerstner wave actually displaces horizontally");
  check(g.normal_world.z > 0.0, "Gerstner normal points upward");

  WaveDefinition timed = sine;
  timed.time_s = 0.0;
  const WaterSample t0 = query_water(timed, 0.0, 0.0);
  timed.time_s = 0.4;
  const WaterSample t1 = query_water(timed, 0.0, 0.0);
  check(std::fabs(t1.height_m - t0.height_m) > 1e-4, "wave height changes with synchronized time");

  WaveDefinition orbit = gerstner;
  orbit.time_s = 0.0;
  const double orbit_rest_x = 1.25;
  const double orbit_k = 2.0 * kPi / 8.0;
  const double orbit_theta = orbit_k * orbit_rest_x;
  const double orbit_world_x = orbit_rest_x + 0.6 * 0.5 * std::cos(orbit_theta);
  const WaterSample orbit_now = query_water(orbit, orbit_world_x, 0.0);
  const double dt = 1e-4;
  orbit.time_s = dt;
  // Finite-difference the same rest particle, then compare with query_water.
  const double later_theta = orbit_k * orbit_rest_x - std::sqrt(kGravityMps2 * orbit_k) * dt;
  const double later_world_x = orbit_rest_x + 0.6 * 0.5 * std::cos(later_theta);
  const double later_height = 0.5 * std::sin(later_theta);
  const WaterSample orbit_later = query_water(orbit, later_world_x, 0.0);
  check_near(orbit_later.height_m, later_height, 1e-6, "later Gerstner height follows the particle");
  check_near(orbit_now.velocity_mps.x, (later_world_x - orbit_world_x) / dt, 2e-3,
             "Gerstner horizontal velocity matches particle motion");
  check_near(orbit_now.velocity_mps.z, (later_height - expected_height) / dt, 2e-3,
             "Gerstner vertical velocity matches particle motion");
  check(orbit_now.velocity_mps.x * std::sin(orbit_theta) > 0.0 ||
            std::fabs(std::sin(orbit_theta)) < 1e-12,
        "horizontal orbital velocity follows wave propagation at this phase");

  const BoatDefinition defaults = default_gaff_sloop();
  check_near(defaults.loa_m, 8.0, 0.0, "default LOA 8 m");
  check_near(defaults.beam_m, 2.7, 0.0, "default beam 2.7 m");
  check(defaults.provisional, "default boat is provisional");
  check(field_is_estimated(defaults, "displacement_kg"), "displacement marked estimated");
  check(!field_is_estimated(defaults, "loa_m"), "LOA is a design value, not estimated");

  const BoatDefinition loaded = load_boat_definition(config_path("gaff_sloop.json"));
  check(loaded.name == "gaff_sloop", "loaded boat name");
  check_near(loaded.loa_m, 8.0, 0.0, "loaded LOA");
  check_near(loaded.beam_m, 2.7, 0.0, "loaded beam");
  check_near(loaded.displacement_kg, defaults.displacement_kg, 0.0, "loaded displacement matches default");
  check(field_is_estimated(loaded, "mainsail_area_m2"), "loaded sail area marked estimated");
  check_near(length_m_to_uu(loaded.loa_m), 800.0, 0.0, "8 m hull is 800 UU");
  check_near(length_m_to_uu(loaded.beam_m), 270.0, 0.0, "2.7 m beam is 270 UU");

  const SeaDefinition sea = load_sea_definition(config_path("sea_baseline.json"));
  check_near(mps_to_knots(sea.wind.speed_mps), 12.0, 1e-12, "baseline wind 12 knots");
  check_near(sea.wind.from_rad, 0.0, 1e-12, "baseline wind from +X");
  check(sea.waves.waves.size() == 2, "baseline sea has swell plus wind wave");
  const WaterSample sea_sample = query_water(sea.waves, 0.0, 0.0);
  check(std::isfinite(sea_sample.height_m), "CPU sea query returns a finite height");
  std::cout << "measured baseline sea height at origin t=0: " << sea_sample.height_m << " m\n";
  std::cout << "measured baseline wind velocity: (" << true_wind_velocity_mps(sea.wind).x << ", "
            << true_wind_velocity_mps(sea.wind).y << ", " << true_wind_velocity_mps(sea.wind).z
            << ") m/s\n";

  std::cout << "checks=" << g_checks << " failures=" << g_failures << "\n";
  return g_failures == 0 ? 0 : 1;
}
