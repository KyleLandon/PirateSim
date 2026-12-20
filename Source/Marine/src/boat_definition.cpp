#include "marine/boat_definition.hpp"

#include "marine/json.hpp"

#include <algorithm>
#include <stdexcept>
#include <string_view>

namespace marine {
namespace {

Vec3 read_vec3(const JsonObject& object, std::string_view key) {
  const JsonValue& value = require_field(object, key);
  if (!value.is_object()) {
    throw std::runtime_error("expected object for " + std::string(key));
  }
  const JsonObject& v = value.as_object();
  return {require_number(v, "x"), require_number(v, "y"), require_number(v, "z")};
}

std::vector<std::string> read_string_array(const JsonObject& object, std::string_view key) {
  const JsonValue& value = require_field(object, key);
  if (!value.is_array()) {
    throw std::runtime_error("expected array for " + std::string(key));
  }
  std::vector<std::string> out;
  for (const JsonValue& item : value.as_array()) {
    if (!item.is_string()) {
      throw std::runtime_error("expected string in " + std::string(key));
    }
    out.push_back(item.as_string());
  }
  return out;
}

}  // namespace

BoatDefinition default_gaff_sloop() {
  BoatDefinition boat;
  boat.name = "gaff_sloop";
  boat.provisional = true;
  boat.loa_m = 8.0;
  boat.beam_m = 2.7;
  boat.draft_m = 1.20;
  boat.displacement_kg = 2500.0;
  boat.centre_of_mass_m = {0.10, 0.0, -0.15};
  boat.inertia_kg_m2 = {1800.0, 4200.0, 4500.0};
  boat.mainsail_area_m2 = 18.0;
  boat.jib_area_m2 = 8.0;
  boat.main_coe_m = {-0.40, 0.0, 4.20};
  boat.jib_coe_m = {2.40, 0.0, 3.40};
  boat.rudder_point_m = {-3.60, 0.0, -0.60};
  boat.keel_point_m = {0.20, 0.0, -0.90};
  boat.air_density_kg_m3 = 1.225;
  boat.water_density_kg_m3 = 1025.0;
  boat.estimated_fields = {"draft_m",
                           "displacement_kg",
                           "centre_of_mass_m",
                           "inertia_kg_m2",
                           "mainsail_area_m2",
                           "jib_area_m2",
                           "main_coe_m",
                           "jib_coe_m",
                           "rudder_point_m",
                           "keel_point_m"};
  return boat;
}

BoatDefinition load_boat_definition(const std::string& path) {
  const JsonValue root = parse_json_file(path);
  if (!root.is_object()) {
    throw std::runtime_error("boat definition must be a JSON object");
  }
  const JsonObject& object = root.as_object();
  BoatDefinition boat;
  boat.name = require_string(object, "name");
  boat.provisional = require_bool(object, "provisional");
  boat.loa_m = require_number(object, "loa_m");
  boat.beam_m = require_number(object, "beam_m");
  boat.draft_m = require_number(object, "draft_m");
  boat.displacement_kg = require_number(object, "displacement_kg");
  boat.centre_of_mass_m = read_vec3(object, "centre_of_mass_m");
  boat.inertia_kg_m2 = read_vec3(object, "inertia_kg_m2");
  boat.mainsail_area_m2 = require_number(object, "mainsail_area_m2");
  boat.jib_area_m2 = require_number(object, "jib_area_m2");
  boat.main_coe_m = read_vec3(object, "main_coe_m");
  boat.jib_coe_m = read_vec3(object, "jib_coe_m");
  boat.rudder_point_m = read_vec3(object, "rudder_point_m");
  boat.keel_point_m = read_vec3(object, "keel_point_m");
  boat.air_density_kg_m3 = require_number(object, "air_density_kg_m3");
  boat.water_density_kg_m3 = require_number(object, "water_density_kg_m3");
  boat.estimated_fields = read_string_array(object, "estimated_fields");
  return boat;
}

bool field_is_estimated(const BoatDefinition& boat, const std::string& field) {
  return std::find(boat.estimated_fields.begin(), boat.estimated_fields.end(), field) !=
         boat.estimated_fields.end();
}

}  // namespace marine
