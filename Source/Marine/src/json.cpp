#include "marine/json.hpp"

#include <cctype>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace marine {
namespace {

class Parser {
 public:
  explicit Parser(std::string text) : text_(std::move(text)) {}

  JsonValue parse() {
    skip();
    JsonValue value = parse_value();
    skip();
    if (i_ != text_.size()) {
      throw std::runtime_error("trailing JSON content");
    }
    return value;
  }

 private:
  std::string text_;
  std::size_t i_ = 0;

  void skip() {
    while (i_ < text_.size() && std::isspace(static_cast<unsigned char>(text_[i_]))) {
      ++i_;
    }
  }

  char peek() const {
    if (i_ >= text_.size()) {
      throw std::runtime_error("unexpected end of JSON");
    }
    return text_[i_];
  }

  char get() {
    const char c = peek();
    ++i_;
    return c;
  }

  void expect(char c) {
    if (get() != c) {
      throw std::runtime_error(std::string("expected '") + c + "'");
    }
  }

  JsonValue parse_value() {
    skip();
    const char c = peek();
    if (c == '{') {
      return parse_object();
    }
    if (c == '[') {
      return parse_array();
    }
    if (c == '"') {
      return JsonValue{parse_string()};
    }
    if (c == 't' || c == 'f') {
      return JsonValue{parse_bool()};
    }
    if (c == 'n') {
      parse_null();
      return JsonValue{nullptr};
    }
    return JsonValue{parse_number()};
  }

  JsonValue parse_object() {
    expect('{');
    JsonObject object;
    skip();
    if (peek() == '}') {
      get();
      return JsonValue{object};
    }
    while (true) {
      skip();
      const std::string key = parse_string();
      skip();
      expect(':');
      object.emplace(key, parse_value());
      skip();
      const char c = get();
      if (c == '}') {
        break;
      }
      if (c != ',') {
        throw std::runtime_error("expected ',' or '}'");
      }
    }
    return JsonValue{object};
  }

  JsonValue parse_array() {
    expect('[');
    JsonArray array;
    skip();
    if (peek() == ']') {
      get();
      return JsonValue{array};
    }
    while (true) {
      array.push_back(parse_value());
      skip();
      const char c = get();
      if (c == ']') {
        break;
      }
      if (c != ',') {
        throw std::runtime_error("expected ',' or ']'");
      }
    }
    return JsonValue{array};
  }

  std::string parse_string() {
    expect('"');
    std::string out;
    while (true) {
      const char c = get();
      if (c == '"') {
        break;
      }
      if (c == '\\') {
        const char e = get();
        switch (e) {
          case '"':
          case '\\':
          case '/':
            out.push_back(e);
            break;
          case 'n':
            out.push_back('\n');
            break;
          case 't':
            out.push_back('\t');
            break;
          default:
            throw std::runtime_error("unsupported JSON escape");
        }
      } else {
        out.push_back(c);
      }
    }
    return out;
  }

  bool parse_bool() {
    if (text_.compare(i_, 4, "true") == 0) {
      i_ += 4;
      return true;
    }
    if (text_.compare(i_, 5, "false") == 0) {
      i_ += 5;
      return false;
    }
    throw std::runtime_error("invalid JSON boolean");
  }

  void parse_null() {
    if (text_.compare(i_, 4, "null") != 0) {
      throw std::runtime_error("invalid JSON null");
    }
    i_ += 4;
  }

  double parse_number() {
    const std::size_t start = i_;
    if (peek() == '-') {
      get();
    }
    if (!std::isdigit(static_cast<unsigned char>(peek()))) {
      throw std::runtime_error("invalid JSON number");
    }
    while (i_ < text_.size() && std::isdigit(static_cast<unsigned char>(text_[i_]))) {
      ++i_;
    }
    if (i_ < text_.size() && text_[i_] == '.') {
      ++i_;
      if (i_ >= text_.size() || !std::isdigit(static_cast<unsigned char>(text_[i_]))) {
        throw std::runtime_error("invalid JSON fraction");
      }
      while (i_ < text_.size() && std::isdigit(static_cast<unsigned char>(text_[i_]))) {
        ++i_;
      }
    }
    if (i_ < text_.size() && (text_[i_] == 'e' || text_[i_] == 'E')) {
      ++i_;
      if (i_ < text_.size() && (text_[i_] == '+' || text_[i_] == '-')) {
        ++i_;
      }
      if (i_ >= text_.size() || !std::isdigit(static_cast<unsigned char>(text_[i_]))) {
        throw std::runtime_error("invalid JSON exponent");
      }
      while (i_ < text_.size() && std::isdigit(static_cast<unsigned char>(text_[i_]))) {
        ++i_;
      }
    }
    return std::stod(text_.substr(start, i_ - start));
  }
};

std::string read_file(const std::string& path) {
  std::ifstream in(path);
  if (!in) {
    throw std::runtime_error("failed to open " + path);
  }
  std::ostringstream ss;
  ss << in.rdbuf();
  return ss.str();
}

}  // namespace

JsonValue parse_json(const std::string& text) { return Parser(text).parse(); }

JsonValue parse_json_file(const std::string& path) { return parse_json(read_file(path)); }

const JsonValue& require_field(const JsonObject& object, std::string_view key) {
  const auto it = object.find(std::string(key));
  if (it == object.end()) {
    throw std::runtime_error("missing JSON field: " + std::string(key));
  }
  return it->second;
}

double require_number(const JsonObject& object, std::string_view key) {
  const JsonValue& value = require_field(object, key);
  if (!value.is_number()) {
    throw std::runtime_error("JSON field is not a number: " + std::string(key));
  }
  return value.as_number();
}

std::string require_string(const JsonObject& object, std::string_view key) {
  const JsonValue& value = require_field(object, key);
  if (!value.is_string()) {
    throw std::runtime_error("JSON field is not a string: " + std::string(key));
  }
  return value.as_string();
}

bool require_bool(const JsonObject& object, std::string_view key) {
  const JsonValue& value = require_field(object, key);
  if (!value.is_bool()) {
    throw std::runtime_error("JSON field is not a bool: " + std::string(key));
  }
  return value.as_bool();
}

}  // namespace marine
