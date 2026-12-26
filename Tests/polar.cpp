// Prints steady boat speed against wind angle as CSV.
// Usage: polar [wind_knots ...]
#include "marine/sailing.hpp"
#include "marine/units.hpp"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>

int main(int argc, char** argv) {
  using namespace marine;
  std::vector<double> winds;
  for (int i = 1; i < argc; ++i) winds.push_back(std::atof(argv[i]));
  if (winds.empty()) winds = {8.0, 12.0, 18.0, 25.0};
  std::printf("wind_kn,angle_deg,speed_kn,heel_deg,leeway_deg,vmg_kn,helm\n");
  for (double knots : winds) {
    for (int angle = 30; angle <= 180; angle += 10) {
      SailingBoat boat;
      const TrueWind wind = true_wind_from_knots(knots, 0.0);
      const WaveDefinition calm = make_still_water();
      const double target = deg_to_rad(angle);
      boat.reset(0, 0, target);
      Controls c;
      double speed = 0, heel = 0, lee = 0, vmg = 0, helm = 0;
      const int steps = 120 * 120, window = 120 * 20;
      for (int i = 0; i < steps; ++i) {
        const double err = std::remainder(target - heading_rad(boat.state), 2.0 * kPi);
        c.helm = std::fmax(-1.0, std::fmin(1.0, 2.5 * err - 1.5 * boat.state.omega_rad_s.z));
        c.sheet = boat.telemetry().best_sheet;
        boat.step(SailingBoat::kStepSeconds, c, wind, calm);
        if (i >= steps - window) {
          const Telemetry& t = boat.telemetry();
          speed += t.speed_mps / window;
          heel += std::fabs(heel_rad(boat.state)) / window;
          lee += std::atan2(std::fabs(t.leeway_mps), std::fabs(t.speed_mps)) / window;
          vmg += boat.state.velocity_mps.x / window;
          helm += boat.state.rudder / window;
        }
      }
      std::printf("%.0f,%d,%.2f,%.1f,%.1f,%.2f,%.2f\n", knots, angle, mps_to_knots(speed),
                  rad_to_deg(heel), rad_to_deg(lee), mps_to_knots(vmg), helm);
    }
  }
}
