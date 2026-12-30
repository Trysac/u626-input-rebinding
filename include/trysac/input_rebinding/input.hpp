/// @file
/// @brief Generic input identifier and event.
#pragma once

#include <cstdint>

#include "trysac/input_rebinding/key.hpp"

namespace trysac::input_rebinding {

/// @brief Type of an input source.
enum class InputType : std::uint8_t {
  Key,     ///< A keyboard key.
  Button,  ///< A button on a gamepad or mouse.
  Axis,    ///< An analog axis (stick, trigger, etc.).
};

/// @brief Identifies a concrete input source (key, button, axis).
struct Input {
  InputType type = InputType::Key;  ///< The kind of input.
  int code = 0;                     ///< For Key: the enum value; for Button: button index; for Axis: axis index.

  /// @brief Creates a key input.
  /// @param key The key.
  /// @return The key input.
  static Input make_key(Key key) { return Input{.type = InputType::Key, .code = static_cast<int>(key)}; }

  /// @brief Creates a button input.
  /// @param button The button index.
  /// @return The button input.
  static Input make_button(int button) { return Input{.type = InputType::Button, .code = button}; }

  /// @brief Creates an axis input.
  /// @param axis The axis index.
  /// @return The axis input.
  static Input make_axis(int axis) { return Input{.type = InputType::Axis, .code = axis}; }

  /// @brief Equality comparison.
  /// @param other The other input to compare against.
  /// @return True if both type and code are equal.
  bool operator==(const Input& other) const { return type == other.type && code == other.code; }

  /// @brief Inequality comparison.
  /// @param other The other input to compare against.
  /// @return True if the inputs differ.
  bool operator!=(const Input& other) const { return !(*this == other); }
};

/// @brief A single input event within a frame.
struct InputEvent {
  Input input;         ///< The input source that changed.
  float value = 0.0F;  ///< For keys/buttons: 1.0 = pressed, 0.0 = released. For axes: current position in [-1, 1].
};

}  // namespace trysac::input_rebinding
