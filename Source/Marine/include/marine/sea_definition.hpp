#pragma once

#include "marine/waves.hpp"
#include "marine/wind.hpp"

#include <string>

namespace marine {

struct SeaDefinition {
  TrueWind wind;
  WaveDefinition waves;
};

SeaDefinition load_sea_definition(const std::string& path);

}  // namespace marine
