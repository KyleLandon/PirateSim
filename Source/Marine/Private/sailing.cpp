#include "marine/sailing.hpp"

#include "marine/units.hpp"

#include <algorithm>
#include <cmath>

namespace marine {
namespace {

constexpr int kColumnsLong = 14;
constexpr int kColumnsWide = 6;
constexpr int kKeelStrips = 5;

double approach(double value, double target, double max_change) {
  return value + std::clamp(target - value, -max_change, max_change);
}

double lift_coefficient(const Foil& foil, double alpha) {
  // Attached flow near zero, blending to a flat plate past the stall.
  const double attached = foil.lift_slope_per_rad * alpha;
  const double plate = 1.1 * std::sin(2.0 * alpha);
  const double t = std::clamp((std::fabs(alpha) - foil.stall_rad) / 0.25, 0.0, 1.0);
  const double blend = t * t * (3.0 - 2.0 * t);
  const double cap = foil.lift_slope_per_rad * foil.stall_rad;
  return std::clamp(attached, -cap, cap) * (1.0 - blend) + plate * blend;
}

double drag_coefficient(const Foil& foil, double alpha, double lift) {
  const double s = std::sin(alpha);
  return foil.profile_drag + lift * lift / (kPi * foil.aspect_ratio) + foil.max_plate_drag * s * s;
}

// Force on a vertical foil from flow in the body XY plane.
// motion: foil velocity relative to the fluid. chord: unit vector to leading edge.
Vec3 foil_force(const Foil& foil, double density, const Vec3& motion, const Vec3& chord,
                double* out_alpha = nullptr) {
  const Vec3 normal{-chord.y, chord.x, 0.0};
  const double mx = dot(motion, chord);
  const double my = dot(motion, normal);
  const double speed = std::hypot(mx, my);
  if (speed < 1e-6) {
    return {};
  }
  const double alpha = std::atan2(my, std::fabs(mx));
  if (out_alpha != nullptr) {
    *out_alpha = alpha;
  }
  const double cl = lift_coefficient(foil, alpha);
  const double cd = drag_coefficient(foil, alpha, cl);
  const double pressure_area = 0.5 * density * speed * speed * foil.area_m2;
  const double along = mx / speed;
  const double across = my / speed;
  const double side = mx >= 0.0 ? 1.0 : -1.0;
  const double f_chord = pressure_area * (cl * side * across - cd * along);
  const double f_normal = pressure_area * (-cl * side * along - cd * across);
  return chord * f_chord + normal * f_normal;
}

}  // namespace

double heading_rad(const BoatState& state) {
  const Vec3 bow = rotate(state.rotation, {1.0, 0.0, 0.0});
  return std::atan2(bow.y, bow.x);
}

double pitch_rad(const BoatState& state) {
  const Vec3 bow = rotate(state.rotation, {1.0, 0.0, 0.0});
  return std::asin(std::clamp(bow.z, -1.0, 1.0));
}

double heel_rad(const BoatState& state) {
  const Vec3 starboard = rotate(state.rotation, {0.0, 1.0, 0.0});
  const Vec3 up = rotate(state.rotation, {0.0, 0.0, 1.0});
  return std::atan2(-starboard.z, up.z);
}

SailingBoat::SailingBoat(const BoatDefinition& boat_definition) : definition_(boat_definition) {
  // Build a boat-shaped set of water columns, then scale the depth so the hull
  // displaces exactly its own mass at the design waterline.
  const double dx = definition_.length_m / kColumnsLong;
  const double dy = 2.0 / kColumnsWide;
  double unit_volume = 0.0;
  for (int i = 0; i < kColumnsLong; ++i) {
    const double x = -0.5 * definition_.length_m + (i + 0.5) * dx;
    const double u = 2.0 * x / definition_.length_m;
    const double half_beam =
        0.5 * definition_.beam_m * (1.0 - std::pow(std::fabs(u), u > 0.0 ? 2.2 : 4.0));
    for (int j = 0; j < kColumnsWide; ++j) {
      const double v = -1.0 + (j + 0.5) * dy;
      const double shape = (1.0 - 0.85 * u * u) * (1.0 - 0.75 * v * v);
      Column column;
      column.bottom_m = {x, v * half_beam, -shape};
      column.area_m2 = dx * dy * half_beam;
      column.height_m = 0.0;
      unit_volume += column.area_m2 * shape;
      columns_.push_back(column);
    }
  }
  const double depth = definition_.mass_kg / definition_.water_density / unit_volume;
  double moment = 0.0;
  for (Column& column : columns_) {
    column.bottom_m.z *= depth;
    moment += column.area_m2 * -column.bottom_m.z * column.bottom_m.x;
    column.height_m = definition_.deck_height_m - column.bottom_m.z;
  }
  // Ballast goes directly under the centre of buoyancy so the boat floats level.
  definition_.centre_of_mass_m.x = moment * definition_.water_density / definition_.mass_kg;
  reset(0.0, 0.0, 0.0);
}

void SailingBoat::reset(double x_m, double y_m, double heading) {
  state = BoatState();
  state.rotation = from_yaw(heading);
  state.position_m = Vec3{x_m, y_m, 0.0} + rotate(state.rotation, definition_.centre_of_mass_m);
  telemetry_ = Telemetry();
}

void SailingBoat::step(double dt, const Controls& controls, const TrueWind& wind,
                       const WaveDefinition& waves) {
  const BoatDefinition& d = definition_;
  const Quat q = state.rotation;
  const Vec3 v_body = unrotate(q, state.velocity_mps);
  const Vec3 w_body = unrotate(q, state.omega_rad_s);
  const Vec3 up_body = unrotate(q, {0.0, 0.0, 1.0});

  Vec3 force;   // body frame
  Vec3 torque;  // body frame, about the centre of mass
  const auto apply = [&](const Vec3& f, const Vec3& point) {
    force += f;
    torque += cross_unreal(point - d.centre_of_mass_m, f);
  };
  const auto point_velocity = [&](const Vec3& point) {
    return v_body + cross_unreal(w_body, point - d.centre_of_mass_m);
  };
  const auto to_world = [&](const Vec3& point) {
    return state.position_m + rotate(q, point - d.centre_of_mass_m);
  };

  force += up_body * (-d.mass_kg * kGravityMps2);

  // Buoyancy and heave damping, column by column.
  double immersed_area = 0.0;
  double total_area = 0.0;
  for (const Column& column : columns_) {
    total_area += column.area_m2;
    const Vec3 bottom = to_world(column.bottom_m);
    const WaterSample water = query_water(waves, bottom.x, bottom.y);
    const double lean = std::max(0.2, std::fabs(up_body.z));
    const double depth = std::clamp((water.height_m - bottom.z) / lean, 0.0, column.height_m);
    if (depth <= 0.0) {
      continue;
    }
    immersed_area += column.area_m2;
    const Vec3 centre{column.bottom_m.x, column.bottom_m.y, column.bottom_m.z + 0.5 * depth};
    const double lift = d.water_density * kGravityMps2 * column.area_m2 * depth;
    const double rise = dot(point_velocity(centre), up_body) - water.velocity_mps.z;
    const double damping = -d.heave_damping * column.area_m2 * rise;
    apply(up_body * (lift + std::clamp(damping, -2.0 * lift, 2.0 * lift)), centre);
  }
  const double wet = immersed_area / total_area;

  // Water moving past the hull, sampled at the middle of the boat.
  const WaterSample middle = query_water(waves, state.position_m.x, state.position_m.y);
  const Vec3 water_body = unrotate(q, middle.velocity_mps * 0.7);
  const double ahead = v_body.x - water_body.x;

  // Skin friction plus the wall of wave-making drag near hull speed.
  const double froude = std::fabs(ahead) / std::sqrt(kGravityMps2 * d.length_m);
  const double wave_drag =
      d.wave_drag_fraction * d.mass_kg * kGravityMps2 * std::pow(std::min(froude, 0.9) / 0.4, 5.0);
  const double resistance = d.friction_drag * ahead * ahead + wave_drag;
  apply({(ahead > 0.0 ? -resistance : resistance) * wet, 0.0, 0.0}, {0.0, 0.0, -0.25});

  // Keel strips.
  Foil strip = d.keel;
  strip.area_m2 *= wet / kKeelStrips;
  for (int i = 0; i < kKeelStrips; ++i) {
    const double t = (i + 0.5) / kKeelStrips;
    const Vec3 point{d.keel_aft_m + t * (d.keel_fore_m - d.keel_aft_m), 0.0, d.keel_depth_m};
    apply(foil_force(strip, d.water_density, point_velocity(point) - water_body, {1.0, 0.0, 0.0}),
          point);
  }

  // Rudder. Positive helm moves the trailing edge to starboard.
  state.rudder = approach(state.rudder, std::clamp(controls.helm, -1.0, 1.0), 2.5 * dt);
  // Helm means "turn this way", so the helmsman reverses the blade when drifting astern.
  const double blade = state.rudder * d.max_rudder_rad * std::clamp(ahead / 0.3, -1.0, 1.0);
  Foil rudder = d.rudder;
  rudder.area_m2 *= wet;
  apply(foil_force(rudder, d.water_density, point_velocity(d.rudder_point_m) - water_body,
                   {std::cos(blade), -std::sin(blade), 0.0}),
        d.rudder_point_m);

  // Sweeps. Nearly stopped with the helm hard over, the crew rows the bow round.
  const double stalled = 1.0 - std::clamp(std::fabs(ahead) / d.sweeps_max_speed_mps, 0.0, 1.0);
  torque.z += d.sweeps_torque_nm * stalled * state.rudder * std::fabs(state.rudder) * wet;

  // Rig. The boom swings to leeward until the sheet stops it.
  const Vec3 air_body = unrotate(q, true_wind_velocity_mps(wind));
  const Vec3 masthead_air = air_body - v_body;
  const double blows_to = std::atan2(masthead_air.y, -masthead_air.x);  // 0 is straight aft
  // Running dead downwind the breeze can come from either side. Hold the current
  // side until the wind is clearly past the stern, then gybe.
  const bool by_the_lee =
      std::fabs(blows_to) > 2.88 && blows_to * state.boom_rad < 0.0;
  const double lee_angle = by_the_lee ? std::copysign(kPi, state.boom_rad) : blows_to;
  const double head_to_wind = 1.0 - std::clamp((std::fabs(blows_to) - 0.8) / 0.2, 0.0, 1.0);
  const double hard_over = std::clamp((std::fabs(state.rudder) - 0.5) / 0.3, 0.0, 1.0);
  const double assist = head_to_wind * hard_over;
  const double sheeted =
      d.sheet_tight_rad +
      std::clamp(controls.sheet, 0.0, 1.0) * (d.sheet_eased_rad - d.sheet_tight_rad);
  const bool crossed = blows_to * state.rudder > -0.05;  // bow is through the wind
  const double limit = std::max(sheeted, crossed ? assist * d.sheet_eased_rad : 0.0);
  state.boom_rad =
      approach(state.boom_rad, std::clamp(lee_angle, -limit, limit), d.boom_rate_rad_s * dt);

  const Vec3 chord{std::cos(state.boom_rad), -std::sin(state.boom_rad), 0.0};
  const double set = std::clamp(controls.sail_set, 0.0, 1.0);
  double alpha = 0.0;
  Foil main = d.main;
  main.area_m2 *= set;
  const Vec3 main_force =
      foil_force(main, d.air_density, point_velocity(d.main_effort_m) - air_body, chord, &alpha);
  apply(main_force, d.main_effort_m);
  Foil jib = d.jib;
  jib.area_m2 *= set;
  // With the bow near the wind and the helm hard over, the crew lets the jib fly
  // until the bow crosses the wind, then holds it aback so the wind pushes the
  // bow around. This is how a real crew finishes a slow tack or escapes irons.
  const double backed = std::copysign(d.jib_backed_rad, -state.rudder);
  const double handled = crossed ? backed : blows_to;
  const double jib_angle = state.boom_rad * (1.0 - assist) + handled * assist;
  const Vec3 jib_chord{std::cos(jib_angle), -std::sin(jib_angle), 0.0};
  const Vec3 jib_force =
      foil_force(jib, d.air_density, point_velocity(d.jib_effort_m) - air_body, jib_chord);
  state.jib_rad = jib_angle;
  apply(jib_force, d.jib_effort_m);

  const double air_speed = std::hypot(masthead_air.x, masthead_air.y);
  apply(Vec3{masthead_air.x, masthead_air.y, 0.0} *
            (0.5 * d.air_density * d.windage_m2 * air_speed),
        {0.0, 0.0, 1.2});

  // Semi-implicit integration.
  const Vec3 accel = rotate(q, force) / d.mass_kg;
  state.velocity_mps += Vec3{accel.x, accel.y, accel.z / d.heave_mass_factor} * dt;
  const Vec3 momentum{d.inertia_kg_m2.x * w_body.x, d.inertia_kg_m2.y * w_body.y,
                      d.inertia_kg_m2.z * w_body.z};
  const Vec3 net = torque - cross_unreal(w_body, momentum);
  const Vec3 w_next{w_body.x + dt * net.x / d.inertia_kg_m2.x,
                    w_body.y + dt * net.y / d.inertia_kg_m2.y,
                    w_body.z + dt * net.z / d.inertia_kg_m2.z};
  state.omega_rad_s = rotate(q, w_next);
  state.position_m += state.velocity_mps * dt;
  state.rotation = integrate(q, state.omega_rad_s, dt);

  const double best_boom = std::clamp(std::fabs(blows_to) - 0.36, d.sheet_tight_rad, d.sheet_eased_rad);
  telemetry_.speed_mps = ahead;
  telemetry_.leeway_mps = v_body.y - water_body.y;
  telemetry_.apparent_wind_mps = air_speed;
  telemetry_.apparent_from_rad = std::atan2(-masthead_air.y, -masthead_air.x);
  telemetry_.sail_angle_of_attack_rad = std::fabs(alpha);
  telemetry_.best_sheet =
      (best_boom - d.sheet_tight_rad) / (d.sheet_eased_rad - d.sheet_tight_rad);
  telemetry_.drive_n = main_force.x + jib_force.x;
  telemetry_.luffing = std::fabs(alpha) < 0.09;
}

}  // namespace marine
