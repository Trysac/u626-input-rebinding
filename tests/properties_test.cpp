#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/generators/catch_generators_adapters.hpp>
#include <catch2/generators/catch_generators_random.hpp>
#include <cstdint>
#include <string>
#include <vector>

#include "trysac/input_rebinding/chord.hpp"
#include "trysac/input_rebinding/input_map.hpp"
#include "trysac/input_rebinding/key.hpp"
#include "trysac/input_rebinding/profile.hpp"

using namespace trysac::input_rebinding;

TEST_CASE("profile_round_trip", "[properties]") {
  const int seed = GENERATE(take(20, random(1, 1000000)));
  auto state = static_cast<std::uint32_t>(seed);
  const auto next = [&state] {
    state = ((state * 1103515245U) + 12345U) & 0x7FFFFFFFU;
    return state;
  };
  const auto random_key = [&next] {
    const int first = static_cast<int>(Key::A);
    const int last = static_cast<int>(Key::Z);
    return static_cast<Key>(first + static_cast<int>(next() % static_cast<std::uint32_t>(last - first + 1)));
  };

  InputMap original;
  for (int i = 0; i < 10; ++i) {
    const std::string action = "action_" + std::to_string(i);
    if (i % 3 == 0) {
      original.bind(action, random_key(), Conflict::Replace);
      if (next() % 2 == 0) {
        original.set_hold_seconds(action, static_cast<float>(next() % 100) / 100.0F);
      }
      original.set_toggle(action, (next() % 2) == 0);
    } else if (i % 3 == 1) {
      original.bind(action, Chord{random_key(), random_key()}, Conflict::Replace);
      if (next() % 2 == 0) {
        original.set_hold_seconds(action, static_cast<float>(next() % 100) / 100.0F);
      }
      original.set_toggle(action, (next() % 2) == 0);
    } else {
      AxisBindingConfig cfg;
      cfg.positive_key = random_key();
      cfg.negative_key = random_key();
      if (next() % 2 == 0) {
        cfg.stick_input = Input::make_axis(static_cast<int>(next() % 4));
      }
      cfg.deadzone = static_cast<float>(next() % 90) / 100.0F;
      cfg.invert = (next() % 2) == 0;
      cfg.sensitivity = 0.25F + (static_cast<float>(next() % 200) / 100.0F);
      original.axis(action, cfg);
    }
  }

  const std::string text = save_profile(original);
  InputMap loaded;
  std::vector<int> bad_lines;
  load_profile(loaded, text, &bad_lines);
  REQUIRE(bad_lines.empty());
  CHECK(loaded == original);
}
