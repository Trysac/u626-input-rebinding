#include "trysac/input_rebinding/profile.hpp"

#include <cmath>
#include <iomanip>
#include <limits>
#include <locale>
#include <map>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "trysac/input_rebinding/chord.hpp"
#include "trysac/input_rebinding/input.hpp"
#include "trysac/input_rebinding/input_map.hpp"
#include "trysac/input_rebinding/key.hpp"

namespace trysac::input_rebinding {

namespace {

bool parse_int_strict(const std::string& text, int& out) {
  try {
    size_t pos = 0;
    const int value = std::stoi(text, &pos);
    if (pos != text.size()) {
      return false;
    }
    out = value;
    return true;
  } catch (...) {
    return false;
  }
}

bool parse_float_strict(const std::string& text, float& out) {
  // The classic locale keeps profiles readable whatever locale the program sets.
  std::istringstream stream(text);
  stream.imbue(std::locale::classic());
  float value = 0.0F;
  if (!(stream >> std::noskipws >> value) || stream.peek() != std::istringstream::traits_type::eof() ||
      !std::isfinite(value)) {
    return false;
  }
  out = value;
  return true;
}

constexpr std::string_view kHexDigits = "0123456789ABCDEF";

/// Writes the characters that have a meaning in a profile line as %XX.
std::string encode_action(const std::string& action) {
  std::string result;
  for (const char c : action) {
    const auto byte = static_cast<unsigned char>(c);
    if (byte < 0x20U || c == '%' || c == '=' || c == '#') {
      result += '%';
      result += kHexDigits.at(byte / 16U);
      result += kHexDigits.at(byte % 16U);
    } else {
      result += c;
    }
  }
  // An action named like the header would be read as the header.
  return result == "version" ? "%76ersion" : result;
}

std::optional<std::string> decode_action(const std::string& text) {
  std::string result;
  for (size_t i = 0; i < text.size(); ++i) {
    if (text.at(i) != '%') {
      result += text.at(i);
      continue;
    }
    if (i + 2 >= text.size()) {
      return std::nullopt;
    }
    const size_t high = kHexDigits.find(text.at(i + 1));
    const size_t low = kHexDigits.find(text.at(i + 2));
    if (high == std::string_view::npos || low == std::string_view::npos) {
      return std::nullopt;
    }
    result += static_cast<char>((high * 16U) + low);
    i += 2;
  }
  return result;
}

std::string input_to_string(const Input& input) {
  switch (input.type) {
    case InputType::Key:
      return "key:" + to_string(static_cast<Key>(input.code));
    case InputType::Button:
      return "button:" + std::to_string(input.code);
    case InputType::Axis:
      return "axis:" + std::to_string(input.code);
  }
  return "";
}

std::optional<Input> string_to_input(const std::string& text) {
  if (text.starts_with("key:")) {
    const auto key_opt = key_from_string(text.substr(4));
    if (key_opt) {
      return Input::make_key(*key_opt);
    }
    return std::nullopt;
  }
  if (text.starts_with("button:")) {
    int code = 0;
    if (!parse_int_strict(text.substr(7), code)) {
      return std::nullopt;
    }
    return Input::make_button(code);
  }
  if (text.starts_with("axis:")) {
    int code = 0;
    if (!parse_int_strict(text.substr(5), code)) {
      return std::nullopt;
    }
    return Input::make_axis(code);
  }
  return std::nullopt;
}

std::string chord_to_string(const Chord& chord) {
  std::string result = "chord:";
  for (size_t i = 0; i < chord.keys.size(); ++i) {
    if (i > 0) {
      result += '+';
    }
    result += to_string(chord.keys.at(i));
  }
  return result;
}

std::optional<Chord> string_to_chord(const std::string& text) {
  if (!text.starts_with("chord:")) {
    return std::nullopt;
  }
  const std::string keys_str = text.substr(6);
  if (keys_str.empty()) {
    return std::nullopt;
  }
  std::vector<Key> keys;
  size_t start = 0;
  while (start <= keys_str.size()) {
    const size_t plus = keys_str.find('+', start);
    const std::string key_s =
        (plus == std::string::npos) ? keys_str.substr(start) : keys_str.substr(start, plus - start);
    const auto key = key_from_string(key_s);
    if (!key) {
      return std::nullopt;
    }
    keys.push_back(*key);
    if (plus == std::string::npos) {
      break;
    }
    start = plus + 1;
  }
  if (keys.empty()) {
    return std::nullopt;
  }
  Chord chord;
  chord.keys = std::move(keys);
  return chord;
}

std::string axis_config_to_string(const std::string& action, const AxisBindingConfig& config) {
  std::ostringstream oss;
  oss.imbue(std::locale::classic());
  oss << std::setprecision(std::numeric_limits<float>::max_digits10);
  oss << encode_action(action) << "=axis:pos=" << to_string(config.positive_key)
      << " neg=" << to_string(config.negative_key);
  if (config.stick_input) {
    oss << " stick=" << input_to_string(*config.stick_input);
  }
  oss << " deadzone=" << config.deadzone << " invert=" << (config.invert ? 1 : 0)
      << " sensitivity=" << config.sensitivity;
  return oss.str();
}

bool parse_axis_config(const std::string& value, AxisBindingConfig& out) {
  // Format: axis:pos=KeyA neg=KeyB [stick=input] deadzone=... invert=... sensitivity=...
  std::istringstream iss(value);
  std::string token;
  bool has_positive = false;
  bool has_negative = false;
  while (iss >> token) {
    const auto eq = token.find('=');
    if (eq == std::string::npos) {
      return false;
    }
    const std::string key = token.substr(0, eq);
    const std::string val = token.substr(eq + 1);
    if (key == "pos") {
      const auto k = key_from_string(val);
      if (!k) {
        return false;
      }
      out.positive_key = *k;
      has_positive = true;
    } else if (key == "neg") {
      const auto k = key_from_string(val);
      if (!k) {
        return false;
      }
      out.negative_key = *k;
      has_negative = true;
    } else if (key == "stick") {
      const auto inp = string_to_input(val);
      if (!inp) {
        return false;
      }
      out.stick_input = *inp;
    } else if (key == "deadzone") {
      float v = 0.0F;
      if (!parse_float_strict(val, v)) {
        return false;
      }
      if (v < 0.0F || v >= 1.0F) {
        return false;
      }
      out.deadzone = v;
    } else if (key == "invert") {
      int v = 0;
      if (!parse_int_strict(val, v)) {
        return false;
      }
      if (v != 0 && v != 1) {
        return false;
      }
      out.invert = v != 0;
    } else if (key == "sensitivity") {
      float v = 0.0F;
      if (!parse_float_strict(val, v)) {
        return false;
      }
      out.sensitivity = v;
    } else {
      return false;
    }
  }
  return has_positive && has_negative;
}

bool parse_action_extras(const std::vector<std::string>& tokens, size_t start, float& hold, bool& toggle) {
  for (size_t i = start; i < tokens.size(); ++i) {
    const std::string& token = tokens.at(i);
    const auto eq = token.find('=');
    if (eq == std::string::npos) {
      return false;
    }
    const std::string key = token.substr(0, eq);
    const std::string val = token.substr(eq + 1);
    if (key == "hold") {
      float v = 0.0F;
      if (!parse_float_strict(val, v)) {
        return false;
      }
      if (v < 0.0F) {
        return false;
      }
      hold = v;
    } else if (key == "toggle") {
      int v = 0;
      if (!parse_int_strict(val, v)) {
        return false;
      }
      if (v != 0 && v != 1) {
        return false;
      }
      toggle = v != 0;
    } else {
      return false;
    }
  }
  return true;
}

}  // namespace

Profile save_profile(const InputMap& map) {
  std::ostringstream oss;
  oss.imbue(std::locale::classic());
  oss << std::setprecision(std::numeric_limits<float>::max_digits10);
  oss << "version=1\n";
  // Save all actions from all contexts, topmost first. We collect the effective binding per action by traversing
  // contexts from top to bottom.
  std::map<std::string, InputMap::ActionBinding> effective;
  for (const auto& ctx : map.contexts_) {
    for (const auto& [action, binding] : ctx.action_bindings) {
      if (!effective.contains(action)) {
        effective[action] = binding;
      }
    }
  }
  for (const auto& [action, binding] : effective) {
    oss << encode_action(action) << "=";
    if (binding.type == InputMap::ActionBinding::Type::Single) {
      oss << input_to_string(binding.single_input);
    } else {
      oss << chord_to_string(binding.chord);
    }
    oss << " hold=" << binding.hold_seconds << " toggle=" << (binding.toggle ? 1 : 0) << "\n";
  }
  // Save axis bindings.
  const std::map<std::string, AxisBindingConfig> axes(map.axis_bindings_.begin(), map.axis_bindings_.end());
  for (const auto& [action, config] : axes) {
    oss << axis_config_to_string(action, config) << "\n";
  }
  return oss.str();
}

void load_profile(InputMap& map, const Profile& text, std::vector<int>* bad_lines) {
  std::istringstream iss(text);
  std::string line;
  int line_number = 0;
  while (std::getline(iss, line)) {
    ++line_number;
    if (line.ends_with('\r')) {
      line.pop_back();
    }
    if (line.empty() || line.front() == '#') {
      continue;
    }
    if (line.starts_with("version=")) {
      int version = 0;
      if ((!parse_int_strict(line.substr(8), version) || version < 1) && bad_lines != nullptr) {
        bad_lines->push_back(line_number);
      }
      continue;
    }
    const auto eq = line.find('=');
    if (eq == std::string::npos) {
      if (bad_lines != nullptr) {
        bad_lines->push_back(line_number);
      }
      continue;
    }
    const auto decoded = decode_action(line.substr(0, eq));
    if (!decoded) {
      if (bad_lines != nullptr) {
        bad_lines->push_back(line_number);
      }
      continue;
    }
    const std::string& action = *decoded;
    const std::string value = line.substr(eq + 1);
    if (value.starts_with("axis:")) {
      AxisBindingConfig config;
      if (!parse_axis_config(value.substr(5), config)) {
        if (bad_lines != nullptr) {
          bad_lines->push_back(line_number);
        }
        continue;
      }
      map.axis(action, config);
      continue;
    }

    std::istringstream vss(value);
    std::vector<std::string> tokens;
    std::string token;
    while (vss >> token) {
      tokens.push_back(token);
    }
    if (tokens.empty()) {
      if (bad_lines != nullptr) {
        bad_lines->push_back(line_number);
      }
      continue;
    }
    const std::string& first = tokens.front();
    if (first.starts_with("key:") || first.starts_with("button:")) {
      const auto input = string_to_input(first);
      float hold = 0.0F;
      bool toggle = false;
      if (!input || !parse_action_extras(tokens, 1, hold, toggle)) {
        if (bad_lines != nullptr) {
          bad_lines->push_back(line_number);
        }
        continue;
      }
      map.bind(action, *input, Conflict::Replace);
      map.set_hold_seconds(action, hold);
      map.set_toggle(action, toggle);
    } else if (first.starts_with("chord:")) {
      const auto chord = string_to_chord(first);
      float hold = 0.0F;
      bool toggle = false;
      if (!chord || !parse_action_extras(tokens, 1, hold, toggle)) {
        if (bad_lines != nullptr) {
          bad_lines->push_back(line_number);
        }
        continue;
      }
      map.bind(action, *chord, Conflict::Replace);
      map.set_hold_seconds(action, hold);
      map.set_toggle(action, toggle);
    } else {
      if (bad_lines != nullptr) {
        bad_lines->push_back(line_number);
      }
    }
  }
}

}  // namespace trysac::input_rebinding
