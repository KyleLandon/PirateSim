#pragma once

#include "marine/vec3.hpp"

#include <string>
#include <vector>

namespace marine {

// Provisional gaff-rigged sloop. Estimated fields are listed by name.
struct BoatDefinition {
  std::string name;
  bool provisional = true;
  double loa_m = 0.0;
  double beam_m = 0.0;
  double draft_m = 0.0;
  double displacement_kg = 0.0;
  Vec3 centre_of_mass_m;
  Vec3 inertia_kg_m2;  // Ixx, Iyy, Izz about CoM, boat axes
  double mainsail_area_m2 = 0.0;
  double jib_area_m2 = 0.0;
  Vec3 main_coe_m;
  Vec3 jib_coe_m;
  Vec3 rudder_point_m;
  Vec3 keel_point_m;
  double air_density_kg_m3 = 0.0;
  double water_density_kg_m3 = 0.0;
  std::vector<std::string> estimated_fields;
};

BoatDefinition default_gaff_sloop();
BoatDefinition load_boat_definition(const std::string& path);
bool field_is_estimated(const BoatDefinition& boat, const std::string& field);

}  // namespace marine
