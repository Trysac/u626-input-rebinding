/// @file
/// @brief Chord of simultaneous keys.
#pragma once

#include <algorithm>
#include <initializer_list>
#include <vector>

#include "trysac/input_rebinding/key.hpp"

namespace trysac::input_rebinding {

/// @brief A chord is a set of keys that must be held simultaneously to trigger an action.
/// The order of keys does not matter.
struct Chord {
  /// @brief The keys that form the chord.
  std::vector<Key> keys;

  /// @brief Constructs an empty chord.
  Chord() = default;

  /// @brief Constructs a chord from an initializer list of keys.
  /// @param ks The keys.
  Chord(std::initializer_list<Key> ks) : keys(ks) {}

  /// @brief Equality comparison.
  /// @param other The other chord to compare against.
  /// @return True if both chords contain the same keys.
  bool operator==(const Chord& other) const { return std::ranges::is_permutation(keys, other.keys); }

  /// @brief Inequality comparison.
  /// @param other The other chord to compare against.
  /// @return True if the chords differ.
  bool operator!=(const Chord& other) const { return !(*this == other); }
};

}  // namespace trysac::input_rebinding
