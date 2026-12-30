/// @file
/// @brief Configuration for an analog axis action.
#pragma once

#include <optional>

#include "trysac/input_rebinding/input.hpp"
#include "trysac/input_rebinding/key.hpp"

namespace trysac::input_rebinding {

/// @brief Describes how an axis action is composed from keys and an analog stick.
struct AxisBindingConfig {
  Key positive_key = Key::Unknown;   ///< Key that contributes +1.0 while held.
  Key negative_key = Key::Unknown;   ///< Key that contributes -1.0 while held.
  std::optional<Input> stick_input;  ///< Optional analog stick input (usually Input::make_axis(n)).
  float deadzone = 0.2F;             ///< Dead zone threshold in [0,1).
  bool invert = false;               ///< If true, the final value is negated.
  float sensitivity = 1.0F;          ///< Multiplier applied after dead zone.

  /// @brief Equality comparison.
  /// @param other The other configuration to compare against.
  /// @return True if all fields are equal.
  bool operator==(const AxisBindingConfig& other) const = default;
};

/// @brief Short name for AxisBindingConfig.
using AxisBinding = AxisBindingConfig;

}  // namespace trysac::input_rebinding
