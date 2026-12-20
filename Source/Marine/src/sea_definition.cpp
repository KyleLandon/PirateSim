#include "marine/sea_definition.hpp"

#include "marine/json.hpp"
#include "marine/units.hpp"

#include <stdexcept>

namespace marine {

SeaDefinition load_sea_definition(const std::string& path) {
  const JsonValue root = parse_json_file(path);
  if (!root.is_object()) {
    throw std::runtime_error("sea definition must be a JSON object");
  }
  const JsonObject& object = root.as_object();
  SeaDefinition sea;
  sea.wind = true_wind_from_knots(require_number(object, "wind_speed_knots"),
                                  require_number(object, "wind_from_deg"));
  sea.waves.gravity_mps2 = require_number(object, "gravity_mps2");
  sea.waves.time_s = 0.0;

  const JsonValue& waves_value = require_field(object, "waves");
  if (!waves_value.is_array()) {
    throw std::runtime_error("waves must be an array");
  }
  for (const JsonValue& item : waves_value.as_array()) {
    if (!item.is_object()) {
      throw std::runtime_error("wave entry must be an object");
    }
    const JsonObject& w = item.as_object();
    WaveComponent component;
    component.amplitude_m = require_number(w, "amplitude_m");
    component.wavelength_m = require_number(w, "wavelength_m");
    component.dir_x = require_number(w, "dir_x");
    component.dir_y = require_number(w, "dir_y");
    component.phase_rad = require_number(w, "phase_rad");
    component.steepness = require_number(w, "steepness");
    sea.waves.waves.push_back(component);
  }
  return sea;
}

}  // namespace marine
