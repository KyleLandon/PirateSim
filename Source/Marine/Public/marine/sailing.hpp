#pragma once

#include "marine/api.hpp"
#include "marine/quat.hpp"
#include "marine/vec3.hpp"
#include "marine/waves.hpp"
#include "marine/wind.hpp"

#include <vector>

namespace marine {

// A lifting surface: sail, keel strip or rudder blade.
struct Foil {
  double area_m2 = 0.0;
  double aspect_ratio = 2.0;
  double lift_slope_per_rad = 3.0;
  double stall_rad = 0.35;
  double max_plate_drag = 1.2;
  double profile_drag = 0.02;
};

// Every number that changes how the boat feels lives here.
struct BoatDefinition {
  // Hull. Length and beam are design values; the rest are estimates.
  double length_m = 8.0;
  double beam_m = 2.7;
  double mass_kg = 2500.0;
  double deck_height_m = 0.85;  // top of the watertight hull above the waterline
  Vec3 centre_of_mass_m{0.0, 0.0, -0.15};

  // Includes a rough allowance for water dragged along with the hull.
  Vec3 inertia_kg_m2{5200.0, 12000.0, 12000.0};
  double heave_mass_factor = 2.0;

  // Resistance.
  double friction_drag = 35.0;      // N per (m/s)^2
  double wave_drag_fraction = 0.03; // share of weight at hull speed
  double heave_damping = 1300.0;    // N s/m per m^2 of immersed waterplane
  double windage_m2 = 4.0;

  // Appendages. The keel is split along the hull so it also resists spinning.
  Foil keel{3.2, 1.0, 2.2, 0.38, 1.2, 0.012};
  double keel_fore_m = 2.9;
  double keel_aft_m = -2.1;
  double keel_depth_m = -0.65;
  Foil rudder{0.42, 1.6, 2.8, 0.45, 1.2, 0.015};
  Vec3 rudder_point_m{-3.6, 0.0, -0.6};
  double max_rudder_rad = 0.61;

  // Crew rowing with long oars, only useful when nearly stopped.
  double sweeps_torque_nm = 900.0;
  double sweeps_max_speed_mps = 0.8;

  // Rig.
  Foil main{18.0, 2.2, 3.6, 0.38, 1.25, 0.06};
  Vec3 main_effort_m{-1.0, 0.0, 4.2};
  Foil jib{8.0, 2.6, 3.6, 0.36, 1.2, 0.05};
  Vec3 jib_effort_m{2.4, 0.0, 3.4};
  double jib_backed_rad = 0.7;
  double sheet_tight_rad = 0.12;
  double sheet_eased_rad = 1.45;
  double boom_rate_rad_s = 1.6;

  double air_density = 1.225;
  double water_density = 1025.0;
};

struct Controls {
  double helm = 0.0;
  double sheet = 0.5;
  double sail_set = 1.0;  // 0 furled, 1 fully set
};

struct BoatState {
  Vec3 position_m;       // centre of mass, world
  Quat rotation;
  Vec3 velocity_mps;     // world
  Vec3 omega_rad_s;      // world rotation vector
  double boom_rad = 0.0; // boom end, positive to starboard
  double jib_rad = 0.0;  // same sign rule as the boom
  double rudder = 0.0;   // follows helm, -1..+1
};

struct Telemetry {
  double speed_mps = 0.0;            // through the water, along the bow
  double leeway_mps = 0.0;           // positive to starboard
  double apparent_wind_mps = 0.0;
  double apparent_from_rad = 0.0;    // relative to bow, positive to starboard
  double sail_angle_of_attack_rad = 0.0;
  double best_sheet = 0.5;
  double drive_n = 0.0;
  bool luffing = false;
};

MARINE_API double heading_rad(const BoatState& state);
MARINE_API double pitch_rad(const BoatState& state);  // positive bow up
MARINE_API double heel_rad(const BoatState& state);   // positive starboard rail down

class MARINE_API SailingBoat {
 public:
  explicit SailingBoat(const BoatDefinition& boat_definition = BoatDefinition());

  // Advance one fixed step. Keep dt at kStepSeconds.
  void step(double dt, const Controls& controls, const TrueWind& wind, const WaveDefinition& waves);

  // Places the boat floating level on calm water.
  void reset(double x_m, double y_m, double heading);

  const BoatDefinition& definition() const { return definition_; }
  const Telemetry& telemetry() const { return telemetry_; }

  BoatState state;

  static constexpr double kStepSeconds = 1.0 / 120.0;

 private:
  struct Column {
    Vec3 bottom_m;
    double area_m2;
    double height_m;
  };

  BoatDefinition definition_;
  Telemetry telemetry_;
  std::vector<Column> columns_;
};

}  // namespace marine
