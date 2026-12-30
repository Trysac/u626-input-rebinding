/// @file
/// @brief Conflict resolution policy for rebinding.
#pragma once

#include <cstdint>

namespace trysac::input_rebinding {

/// @brief How to handle an input that is already bound to another action.
enum class Conflict : std::uint8_t {
  Reject,   ///< Do not change anything and report the conflicting action.
  Swap,     ///< Exchange the bindings of the two actions.
  Replace,  ///< Remove the old binding and apply the new one.
};

}  // namespace trysac::input_rebinding
