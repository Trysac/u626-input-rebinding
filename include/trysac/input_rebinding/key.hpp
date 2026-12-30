/// @file
/// @brief Keyboard key identifiers.
#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace trysac::input_rebinding {

/// @brief Identifiers for keyboard keys supported by the library.
enum class Key : std::uint8_t {
  Unknown = 0,
  A,
  B,
  C,
  D,
  E,
  F,
  G,
  H,
  I,
  J,
  K,
  L,
  M,
  N,
  O,
  P,
  Q,
  R,
  S,
  T,
  U,
  V,
  W,
  X,
  Y,
  Z,
  Space,
  Ctrl,
  Shift,
  Alt,
  Escape,
  Up,
  Down,
  Left,
  Right,
  Enter,
  Tab,
  Backspace,
  Delete,
  Home,
  End,
  PageUp,
  PageDown,
  F1,
  F2,
  F3,
  F4,
  F5,
  F6,
  F7,
  F8,
  F9,
  F10,
  F11,
  F12,
  Count,
};

/// @brief Converts a key to its canonical string representation.
/// @param key The key to convert.
/// @return The string representation, e.g. "Space", "Ctrl", "S".
[[nodiscard]] std::string to_string(Key key);

/// @brief Parses a key from its canonical string representation.
/// @param text The string to parse.
/// @return The parsed key, or `std::nullopt` if the text is not a known key name.
[[nodiscard]] std::optional<Key> key_from_string(std::string_view text);

}  // namespace trysac::input_rebinding
