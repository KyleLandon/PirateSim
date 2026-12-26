// Behaviour tests for the sailing core. Runs without Unreal.
#include "marine/axes.hpp"
#include "marine/sailing.hpp"
#include "marine/units.hpp"
#include "marine/unreal_boundary.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

using namespace marine;

namespace {

int g_checks = 0;
int g_failures = 0;

void expect(bool ok, const char* what, double measured = NAN) {
  ++g_checks;
  if (!ok) ++g_failures;
  if (std::isnan(measured)) {
    std::printf("%s  %s\n", ok ? "ok  " : "FAIL", what);
  } else {
    std::printf("%s  %s  [%.3f]\n", ok ? "ok  " : "FAIL", what, measured);
  }
}

bool finite(const BoatState& s) {
  return std::isfinite(s.position_m.x + s.position_m.y + s.position_m.z + s.velocity_mps.x +
                       s.velocity_mps.y + s.velocity_mps.z + s.rotation.w + s.omega_rad_s.x);
}

double heading_error(double target, const BoatState& s) {
  return std::remainder(target - heading_rad(s), 2.0 * kPi);
}

struct Run {
  SailingBoat boat;
  TrueWind wind;
  WaveDefinition sea = make_still_water();
  Controls controls;
  double max_heel = 0.0;
  double max_pitch = 0.0;

  void tick() {
    boat.step(SailingBoat::kStepSeconds, controls, wind, sea);
    sea.time_s += SailingBoat::kStepSeconds;
    max_heel = std::max(max_heel, std::fabs(heel_rad(boat.state)));
    max_pitch = std::max(max_pitch, std::fabs(pitch_rad(boat.state)));
  }
  void hold_heading(double target, double seconds) {
    for (int i = 0; i < seconds * 120; ++i) {
      controls.helm = std::clamp(
          2.5 * heading_error(target, boat.state) - 1.5 * boat.state.omega_rad_s.z, -1.0, 1.0);
      controls.sheet = boat.telemetry().best_sheet;
      tick();
    }
  }
  double knots() const { return mps_to_knots(boat.telemetry().speed_mps); }
};

Run make_run(double wind_knots, double heading_deg) {
  Run run;
  run.wind = true_wind_from_knots(wind_knots, 0.0);  // wind always from +X
  run.boat.reset(0.0, 0.0, deg_to_rad(heading_deg));
  return run;
}

void test_units_and_waves() {
  expect(nearly_equal(cross_unreal({1, 0, 0}, {0, 1, 0}), Vec3{0, 0, 1}), "+X cross +Y is +Z");
  expect(nearly_equal(position_m_to_uu({8, -2.7, 1.2}), Vec3{800, -270, 120}, 1e-9), "metres to Unreal units");
  expect(true_wind_velocity_mps(true_wind_from_knots(10, 0)).x < 0, "wind from +X blows toward -X");

  WaveDefinition sea = make_wind_sea(6.0, 0.3);
  sea.time_s = 7.0;
  double worst = 0.0;
  for (int i = 0; i < 200; ++i) {
    const double x = i * 1.7, y = i * -0.9;
    const WaterSample rest = displace_rest_point(sea, x, y);
    const WaterSample found = query_water(sea, x + rest.displacement_m.x, y + rest.displacement_m.y);
    worst = std::max(worst, std::fabs(found.height_m - rest.height_m));
  }
  expect(worst < 0.01, "hull and visible ocean agree on wave height, worst gap m", worst);
}

void test_rotation_conventions() {
  // Same values as Unreal's FRotator(Pitch=20).Quaternion(): Y is negative.
  const double half = deg_to_rad(10.0);
  BoatState s;
  s.rotation = {0.0, -std::sin(half), 0.0, std::cos(half)};
  expect(pitch_rad(s) > 0.0, "Unreal pitch +20 reads as bow up", rad_to_deg(pitch_rad(s)));
  s.rotation = {-std::sin(half), 0.0, 0.0, std::cos(half)};
  expect(heel_rad(s) > 0.0, "Unreal roll +20 reads as starboard rail down", rad_to_deg(heel_rad(s)));

  const Vec3 lift_at_bow = cross_unreal({4, 0, 0}, {0, 0, 100});
  s = BoatState();
  s.rotation = integrate(s.rotation, lift_at_bow * 0.001, 0.1);
  expect(pitch_rad(s) > 0.0, "lifting the bow pitches the bow up");
  s = BoatState();
  s.rotation = integrate(s.rotation, {0, 0, 1}, 0.1);
  expect(heading_rad(s) > 0.0, "positive yaw turns to starboard");
}

void test_floats() {
  Run run = make_run(0.0, 0.0);
  run.boat.state.position_m.z += 0.4;  // dropped from above
  for (int i = 0; i < 120 * 30; ++i) run.tick();
  const BoatState& s = run.boat.state;
  const double waterline = s.position_m.z - run.boat.definition().centre_of_mass_m.z;
  expect(std::fabs(waterline) < 0.02, "settles on her waterline, m", waterline);
  expect(std::fabs(pitch_rad(s)) < 0.01 && std::fabs(heel_rad(s)) < 0.01, "floats level");
  expect(length(s.velocity_mps) < 0.02, "comes to rest", length(s.velocity_mps));
}

void test_points_of_sail() {
  Run reach = make_run(12.0, 90.0);
  reach.hold_heading(deg_to_rad(90), 90);
  expect(reach.knots() > 4.5 && reach.knots() < 7.0, "beam reach in 12 kn, boat speed kn", reach.knots());
  // Heading +90 with wind from +X: wind arrives over the port side.
  expect(heel_rad(reach.boat.state) > 0.0, "heels away from the wind, deg", rad_to_deg(heel_rad(reach.boat.state)));
  expect(reach.boat.state.boom_rad > 0.0, "boom swings away from the wind");

  Run beat = make_run(12.0, 50.0);
  beat.hold_heading(deg_to_rad(50), 90);
  expect(beat.boat.state.velocity_mps.x > 0.8, "can work upwind at 50 deg, m/s made good", beat.boat.state.velocity_mps.x);

  Run pinch = make_run(12.0, 15.0);
  pinch.hold_heading(deg_to_rad(15), 60);
  expect(pinch.boat.state.velocity_mps.x < 0.6, "cannot sail straight into the wind, m/s", pinch.boat.state.velocity_mps.x);

  Run downwind = make_run(12.0, 180.0);
  downwind.hold_heading(kPi, 90);
  expect(downwind.knots() > 3.5 && downwind.knots() < reach.knots(), "runs downwind, slower than a reach, kn", downwind.knots());
}

void test_sheet_matters() {
  double speeds[3] = {};
  const double sheets[3] = {0.0, 0.0, 1.0};
  for (int i = 0; i < 3; ++i) {
    Run run = make_run(12.0, 90.0);
    for (int t = 0; t < 120 * 90; ++t) {
      run.controls.helm = std::clamp(2.5 * heading_error(deg_to_rad(90), run.boat.state) - 1.5 * run.boat.state.omega_rad_s.z, -1.0, 1.0);
      run.controls.sheet = i == 0 ? run.boat.telemetry().best_sheet : sheets[i];
      run.tick();
    }
    speeds[i] = run.knots();
  }
  expect(speeds[1] < 0.9 * speeds[0], "oversheeting costs speed, kn", speeds[1]);
  expect(speeds[2] < 0.9 * speeds[0], "a flapping sail costs speed, kn", speeds[2]);
}

void test_helm() {
  Run run = make_run(12.0, 90.0);
  run.hold_heading(deg_to_rad(90), 60);
  const double before = heading_rad(run.boat.state);
  run.controls.helm = 1.0;
  for (int i = 0; i < 120 * 3; ++i) run.tick();
  const double turned = rad_to_deg(std::remainder(heading_rad(run.boat.state) - before, 2 * kPi));
  expect(turned > 15.0 && turned < 120.0, "full helm for 3 s turns to starboard, deg", turned);
}

void test_tack() {
  for (double knots : {8.0, 12.0, 20.0}) {
    Run run = make_run(knots, 50.0);
    run.hold_heading(deg_to_rad(50), 60);
    int steps = 0;
    while (steps < 120 * 25 && heading_error(deg_to_rad(-45), run.boat.state) < 0.0) {
      run.controls.helm = -1.0;
      run.controls.sheet = run.boat.telemetry().best_sheet;
      run.tick();
      ++steps;
    }
    run.hold_heading(deg_to_rad(-50), 40);
    char label[80];
    std::snprintf(label, sizeof label, "tacks through the wind in %.0f kn, seconds", knots);
    expect(steps < 120 * 20 && run.boat.state.velocity_mps.x > 0.4, label, steps / 120.0);
  }
}

void test_escape_from_irons() {
  // Stopped, pointing straight at the wind, player just holds the helm over.
  for (double knots : {8.0, 12.0, 20.0}) {
    Run run = make_run(knots, 0.0);
    run.controls.helm = 1.0;
    run.controls.sheet = 0.3;
    int steps = 0;
    while (steps < 120 * 60 && std::fabs(heading_rad(run.boat.state)) < deg_to_rad(50)) {
      run.tick();
      ++steps;
    }
    char label[80];
    std::snprintf(label, sizeof label, "gets out of irons in %.0f kn, seconds", knots);
    expect(steps < 120 * 30, label, steps / 120.0);
  }
}

void test_rough_water() {
  for (double knots : {12.0, 25.0, 40.0}) {
    Run run = make_run(knots, 70.0);
    run.sea = make_wind_sea(run.wind.speed_mps, run.wind.from_rad);
    run.controls.sail_set = knots > 30 ? 0.25 : knots > 20 ? 0.6 : 1.0;
    run.hold_heading(deg_to_rad(70), 180);
    char label[80];
    std::snprintf(label, sizeof label, "survives 3 minutes in %.0f kn seas, max heel deg", knots);
    expect(finite(run.boat.state) && run.max_heel < deg_to_rad(60), label, rad_to_deg(run.max_heel));
    std::snprintf(label, sizeof label, "  keeps moving in %.0f kn seas, kn", knots);
    expect(run.knots() > 2.0 && run.knots() < 12.0, label, run.knots());
  }
}

void test_abuse() {
  Run run = make_run(35.0, 90.0);
  run.sea = make_wind_sea(run.wind.speed_mps, run.wind.from_rad);
  for (int i = 0; i < 120 * 300; ++i) {
    run.controls.helm = (i / 200) % 2 ? 1.0 : -1.0;
    run.controls.sheet = (i / 330) % 2 ? 0.0 : 1.0;
    run.tick();
  }
  expect(finite(run.boat.state), "five minutes of button mashing in a gale stays finite");
  expect(length(run.boat.state.velocity_mps) < 15.0, "no runaway speed, m/s", length(run.boat.state.velocity_mps));
}

void test_repeatable() {
  double x[2];
  for (double& result : x) {
    Run run = make_run(15.0, 60.0);
    run.sea = make_wind_sea(run.wind.speed_mps, run.wind.from_rad);
    run.hold_heading(deg_to_rad(60), 30);
    result = run.boat.state.position_m.x;
  }
  expect(x[0] == x[1], "same inputs give the same voyage");
}

}  // namespace

int main() {
  test_units_and_waves();
  test_rotation_conventions();
  test_floats();
  test_points_of_sail();
  test_sheet_matters();
  test_helm();
  test_tack();
  test_escape_from_irons();
  test_rough_water();
  test_abuse();
  test_repeatable();
  std::printf("\nchecks=%d failures=%d\n", g_checks, g_failures);
  return g_failures == 0 ? 0 : 1;
}
