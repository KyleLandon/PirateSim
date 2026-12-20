#pragma once

#include <map>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace marine {

struct JsonValue;

using JsonObject = std::map<std::string, JsonValue>;
using JsonArray = std::vector<JsonValue>;

struct JsonValue {
  std::variant<std::nullptr_t, bool, double, std::string, JsonArray, JsonObject> data;

  bool is_object() const { return std::holds_alternative<JsonObject>(data); }
  bool is_array() const { return std::holds_alternative<JsonArray>(data); }
  bool is_number() const { return std::holds_alternative<double>(data); }
  bool is_string() const { return std::holds_alternative<std::string>(data); }
  bool is_bool() const { return std::holds_alternative<bool>(data); }

  const JsonObject& as_object() const { return std::get<JsonObject>(data); }
  const JsonArray& as_array() const { return std::get<JsonArray>(data); }
  double as_number() const { return std::get<double>(data); }
  const std::string& as_string() const { return std::get<std::string>(data); }
  bool as_bool() const { return std::get<bool>(data); }
};

JsonValue parse_json(const std::string& text);
JsonValue parse_json_file(const std::string& path);

const JsonValue& require_field(const JsonObject& object, std::string_view key);
double require_number(const JsonObject& object, std::string_view key);
std::string require_string(const JsonObject& object, std::string_view key);
bool require_bool(const JsonObject& object, std::string_view key);

}  // namespace marine
