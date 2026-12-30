/// @file
/// @brief Save and load input bindings as a text profile.
#pragma once

#include <string>
#include <vector>

namespace trysac::input_rebinding {

class InputMap;

/// @brief The text of a saved profile.
using Profile = std::string;

/// @brief Serializes the current bindings of the map to a text profile.
/// The profile begins with `version=1`, followed by one binding per line.
/// Lines are sorted by action, and special characters in action names are written as %XX.
/// Contexts are not stored: the binding of the highest context is written for each action, so save with only
/// the default context on the stack.
/// @param map The map to save.
/// @return The profile text.
[[nodiscard]] Profile save_profile(const InputMap& map);

/// @brief Loads bindings from a text profile into the map.
/// Bindings go to the top context and replace a binding that uses the same input.
/// Unknown actions from the profile are added to the map.
/// Bad lines (malformed syntax, unknown inputs) are skipped and their line numbers (1-based) are appended to
/// `bad_lines`.
/// @param map The map to modify.
/// @param text The profile text.
/// @param bad_lines Optional output vector for line numbers of bad lines.
void load_profile(InputMap& map, const Profile& text, std::vector<int>* bad_lines = nullptr);

}  // namespace trysac::input_rebinding
