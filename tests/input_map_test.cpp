#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <limits>
#include <optional>
#include <stdexcept>
#include <vector>

#include "trysac/input_rebinding/axis_binding.hpp"
#include "trysac/input_rebinding/chord.hpp"
#include "trysac/input_rebinding/input.hpp"
#include "trysac/input_rebinding/input_map.hpp"
#include "trysac/input_rebinding/key.hpp"

using namespace trysac::input_rebinding;

namespace {
InputEvent press(Key key) { return InputEvent{.input = Input::make_key(key), .value = 1.0F}; }
InputEvent release(Key key) { return InputEvent{.input = Input::make_key(key), .value = 0.0F}; }
}  // namespace

TEST_CASE("basic press/release", "[input_map]") {
  InputMap map;
  map.bind("jump", Key::Space);
  std::vector<InputEvent> events = {press(Key::Space)};
  map.update(events, 1.0F / 60.0F);
  CHECK(map.pressed("jump"));
  CHECK(map.held("jump"));
  CHECK_FALSE(map.released("jump"));

  events = {release(Key::Space)};
  map.update(events, 1.0F / 60.0F);
  CHECK_FALSE(map.pressed("jump"));
  CHECK_FALSE(map.held("jump"));
  CHECK(map.released("jump"));
}

TEST_CASE("press and release in same frame", "[input_map]") {
  InputMap map;
  map.bind("jump", Key::Space);
  const std::vector<InputEvent> events = {press(Key::Space), release(Key::Space)};
  map.update(events, 1.0F / 60.0F);
  CHECK(map.pressed("jump"));
  CHECK(map.released("jump"));
  CHECK_FALSE(map.held("jump"));
}

TEST_CASE("chord wins over plain binding in same context", "[input_map]") {
  InputMap map;
  map.bind("save_single", Key::S);
  map.bind("save_chord", Chord{Key::Ctrl, Key::S});

  // Press S alone: single binding should activate, chord not.
  std::vector<InputEvent> events = {press(Key::S)};
  map.update(events, 1.0F / 60.0F);
  CHECK(map.pressed("save_single"));
  CHECK_FALSE(map.pressed("save_chord"));

  // Now release S, press Ctrl and S together: chord should activate, single suppressed.
  events = {release(Key::S), press(Key::Ctrl), press(Key::S)};
  map.update(events, 1.0F / 60.0F);
  CHECK_FALSE(map.pressed("save_single"));
  CHECK(map.pressed("save_chord"));
}

TEST_CASE("a pushed context hides lower actions and leaves no key held", "[input_map]") {
  InputMap map;
  map.bind("jump", Key::Space);
  map.update({press(Key::Space)}, 1.0F / 60.0F);
  CHECK(map.held("jump"));

  map.push_context("menu");
  map.bind("menu_action", Key::Space);
  // Now pressing Space should trigger menu_action, not jump.
  map.update({release(Key::Space), press(Key::Space)}, 1.0F / 60.0F);
  CHECK_FALSE(map.pressed("jump"));
  CHECK(map.pressed("menu_action"));
  CHECK(map.held("menu_action"));

  map.pop_context();
  // Space is still physically down: jump is held again, menu_action is not, and no spurious press fires.
  CHECK(map.held("jump"));
  CHECK_FALSE(map.pressed("jump"));
  CHECK_FALSE(map.held("menu_action"));
  // Releasing Space clears the held state.
  map.update({release(Key::Space)}, 1.0F / 60.0F);
  CHECK_FALSE(map.held("jump"));
  // A new press triggers jump again.
  map.update({press(Key::Space)}, 1.0F / 60.0F);
  CHECK(map.pressed("jump"));
}

TEST_CASE("settings set before bind apply to the first binding", "[input_map]") {
  InputMap map;
  map.set_hold_seconds("charge", 0.5F);
  map.set_toggle("stance", true);
  map.bind("charge", Key::A);
  map.bind("stance", Key::B);

  map.update({press(Key::A)}, 0.25F);
  CHECK_FALSE(map.held("charge"));
  map.update({}, 0.25F);
  CHECK(map.held("charge"));

  map.update({press(Key::B)}, 1.0F / 60.0F);
  CHECK(map.held("stance"));
  map.update({release(Key::B)}, 1.0F / 60.0F);
  map.update({press(Key::B)}, 1.0F / 60.0F);
  CHECK_FALSE(map.held("stance"));
}

TEST_CASE("rebind with conflict policies", "[input_map]") {
  InputMap map;
  map.bind("jump", Key::Space);

  // Reject conflict: try to bind "fire" to Space, should return "jump" and not change.
  const auto conflict = map.bind("fire", Key::Space, Conflict::Reject);
  REQUIRE(conflict.has_value());
  CHECK(conflict.value_or("") == "jump");
  // jump should still be bound to Space.
  map.update({press(Key::Space)}, 1.0F / 60.0F);
  CHECK(map.pressed("jump"));
  CHECK_FALSE(map.pressed("fire"));

  // Replace: bind fire to Space with Replace, jump should be unbound.
  map.bind("fire", Key::Space, Conflict::Replace);
  map.update({release(Key::Space), press(Key::Space)}, 1.0F / 60.0F);
  CHECK(map.pressed("fire"));
  CHECK_FALSE(map.pressed("jump"));

  // Swap: bind jump to Space again with Swap, should exchange with fire (fire currently on Space, jump unbound).
  // First, let's set up clear state: rebind fire to Ctrl.
  map.bind("fire", Key::Ctrl, Conflict::Replace);
  // Now jump unbound, fire on Ctrl.
  // Swap jump to Ctrl: jump should get Ctrl, fire should get jump's old input (none? Actually jump had none, so fire
  // loses binding).
  map.bind("jump", Key::Ctrl, Conflict::Swap);
  map.update({release(Key::Space), press(Key::Ctrl)}, 1.0F / 60.0F);
  CHECK(map.pressed("jump"));
  CHECK_FALSE(map.pressed("fire"));
}

TEST_CASE("capture next input and reservation", "[input_map]") {
  InputMap map;
  map.begin_capture("action", {Input::make_key(Key::Escape)});
  CHECK(map.is_capturing());

  // A reserved input (Escape) should cancel capture without binding.
  map.update({press(Key::Escape)}, 1.0F / 60.0F);
  CHECK_FALSE(map.is_capturing());
  CHECK_FALSE(map.pressed("action"));

  // Start again, this time press a valid key.
  map.begin_capture("action", {Input::make_key(Key::Escape)});
  map.update({press(Key::A)}, 1.0F / 60.0F);
  CHECK_FALSE(map.is_capturing());
  // The action should now be bound to A.
  map.update({release(Key::A), press(Key::A)}, 1.0F / 60.0F);
  CHECK(map.pressed("action"));
}

TEST_CASE("hold duration and toggle", "[input_map]") {
  InputMap map;
  map.bind("hold_action", Key::H);
  map.set_hold_seconds("hold_action", 0.5F);

  // First frame with press, dt = 0.25, should not trigger held yet.
  map.update({press(Key::H)}, 0.25F);
  CHECK_FALSE(map.pressed("hold_action"));
  CHECK_FALSE(map.held("hold_action"));

  // Second frame with press, dt = 0.25, total 0.5, should trigger.
  map.update({press(Key::H)}, 0.25F);
  CHECK(map.pressed("hold_action"));
  CHECK(map.held("hold_action"));

  // Toggle: bind another action.
  map.bind("toggle_action", Key::T);
  map.set_toggle("toggle_action", true);
  // First press toggles on.
  map.update({press(Key::T)}, 1.0F / 60.0F);
  CHECK(map.pressed("toggle_action"));
  CHECK(map.held("toggle_action"));
  // Release, state should remain held (toggle).
  map.update({release(Key::T)}, 1.0F / 60.0F);
  CHECK_FALSE(map.pressed("toggle_action"));
  CHECK(map.held("toggle_action"));
  // Second press toggles off, released should be true.
  map.update({press(Key::T), release(Key::T)}, 1.0F / 60.0F);
  CHECK_FALSE(map.pressed("toggle_action"));
  CHECK(map.released("toggle_action"));
  CHECK_FALSE(map.held("toggle_action"));
}

TEST_CASE("axis binding with deadzone, invert and sensitivity", "[axis]") {
  InputMap map;
  AxisBindingConfig config;
  config.positive_key = Key::D;
  config.negative_key = Key::A;
  config.stick_input = Input::make_axis(0);
  config.deadzone = 0.2F;
  config.sensitivity = 1.0F;
  map.axis("move_x", config);

  // Test with stick input 0.2 (deadzone), should give 0.
  map.update({InputEvent{.input = Input::make_axis(0), .value = 0.2F}}, 1.0F / 60.0F);
  CHECK(map.axis_value("move_x") == 0.0F);

  // 0.6 with deadzone 0.2 should give 0.5.
  map.update({InputEvent{.input = Input::make_axis(0), .value = 0.6F}}, 1.0F / 60.0F);
  CHECK(map.axis_value("move_x") == Catch::Approx(0.5F));

  // 1.0 should give 1.0.
  map.update({InputEvent{.input = Input::make_axis(0), .value = 1.0F}}, 1.0F / 60.0F);
  CHECK(map.axis_value("move_x") == Catch::Approx(1.0F));

  // Invert: set invert true, sensitivity 2.0.
  config.invert = true;
  config.sensitivity = 2.0F;
  map.axis("move_x", config);
  // Stick 0.6, deadzone 0.2 -> 0.5, sensitivity 2 -> 1.0, invert -> -1.0.
  map.update({InputEvent{.input = Input::make_axis(0), .value = 0.6F}}, 1.0F / 60.0F);
  CHECK(map.axis_value("move_x") == Catch::Approx(-1.0F));

  // Key positive: D pressed, should clamp to -1.0 with invert and sensitivity 2.0.
  map.update({press(Key::D)}, 1.0F / 60.0F);
  CHECK(map.axis_value("move_x") <= 1.0F);
  CHECK(map.axis_value("move_x") >= -1.0F);
}

TEST_CASE("hold advances on frames with no events", "[input_map]") {
  InputMap map;
  map.bind("hold_action", Key::H);
  map.set_hold_seconds("hold_action", 0.5F);

  map.update({press(Key::H)}, 0.25F);
  CHECK_FALSE(map.pressed("hold_action"));
  CHECK_FALSE(map.held("hold_action"));

  // Empty event list: the key is still physically held, so the timer must advance.
  map.update({}, 0.25F);
  CHECK(map.pressed("hold_action"));
  CHECK(map.held("hold_action"));
}

TEST_CASE("hold timer advances once per frame with multiple events", "[input_map]") {
  InputMap map;
  map.bind("hold_action", Key::H);
  map.set_hold_seconds("hold_action", 0.5F);

  map.update({press(Key::H)}, 0.2F);
  CHECK_FALSE(map.pressed("hold_action"));

  // Two events in one frame must add dt once, not twice (0.4 total, still below 0.5).
  map.update({press(Key::H), press(Key::X)}, 0.2F);
  CHECK_FALSE(map.pressed("hold_action"));
  CHECK_FALSE(map.held("hold_action"));

  map.update({}, 0.2F);
  CHECK(map.pressed("hold_action"));
  CHECK(map.held("hold_action"));
}

TEST_CASE("same action name in pushed context uses menu binding only", "[input_map]") {
  InputMap map;
  map.bind("jump", Key::Space);
  map.push_context("menu");
  map.bind("jump", Key::Space);

  map.update({press(Key::Space)}, 1.0F / 60.0F);
  CHECK(map.pressed("jump"));
  CHECK(map.held("jump"));

  map.update({release(Key::Space)}, 1.0F / 60.0F);
  CHECK(map.released("jump"));
  CHECK_FALSE(map.held("jump"));
}

TEST_CASE("swap preserves per-action hold and toggle settings", "[input_map]") {
  InputMap map;
  map.bind("jump", Key::Space);
  map.set_toggle("jump", true);
  map.bind("fire", Key::Ctrl);
  map.set_hold_seconds("fire", 0.3F);

  map.bind("jump", Key::Ctrl, Conflict::Swap);

  // jump keeps toggle=true and now triggers on Ctrl.
  map.update({press(Key::Ctrl)}, 1.0F / 60.0F);
  CHECK(map.pressed("jump"));
  CHECK(map.held("jump"));
  map.update({release(Key::Ctrl)}, 1.0F / 60.0F);
  CHECK(map.held("jump"));  // toggle stays on

  // fire keeps hold=0.3 on Space, so a short hold does not trigger it.
  map.update({press(Key::Space)}, 0.1F);
  CHECK_FALSE(map.pressed("fire"));
  map.update({}, 0.25F);
  CHECK(map.pressed("fire"));
  CHECK(map.held("fire"));
}

TEST_CASE("axis result stays in [-1, 1]", "[axis]") {
  InputMap map;
  AxisBindingConfig config;
  config.positive_key = Key::D;
  config.negative_key = Key::A;
  config.stick_input = Input::make_axis(0);
  config.deadzone = 0.2F;
  config.sensitivity = 2.0F;
  map.axis("move_x", config);
  map.update({InputEvent{.input = Input::make_axis(0), .value = 1.0F}}, 1.0F / 60.0F);
  CHECK(map.axis_value("move_x") <= 1.0F);
  CHECK(map.axis_value("move_x") >= -1.0F);
}

TEST_CASE("every key name parses back to the same key", "[key]") {
  for (auto raw = std::uint8_t{1}; raw < static_cast<std::uint8_t>(Key::Count); ++raw) {
    const auto key = static_cast<Key>(raw);
    const std::string name = to_string(key);
    CHECK_FALSE(name.empty());
    CHECK(name != "Unknown");
    CHECK(key_from_string(name) == key);
  }
}

TEST_CASE("unknown and out-of-range keys name as Unknown", "[key]") {
  CHECK(to_string(Key::Unknown) == "Unknown");
  CHECK(to_string(Key::Count) == "Unknown");
  CHECK_FALSE(key_from_string("NoSuchKey").has_value());
}

TEST_CASE("input factories set type and code", "[input]") {
  const Input key = Input::make_key(Key::A);
  CHECK(key.type == InputType::Key);
  CHECK(key.code == static_cast<int>(Key::A));

  const Input button = Input::make_button(3);
  CHECK(button.type == InputType::Button);
  CHECK(button.code == 3);

  const Input axis = Input::make_axis(2);
  CHECK(axis.type == InputType::Axis);
  CHECK(axis.code == 2);
}

TEST_CASE("chord keeps its keys in declaration order", "[chord]") {
  const Chord chord{Key::Ctrl, Key::Shift, Key::S};
  REQUIRE(chord.keys.size() == 3);
  CHECK(chord.keys.at(0) == Key::Ctrl);
  CHECK(chord.keys.at(1) == Key::Shift);
  CHECK(chord.keys.at(2) == Key::S);
  CHECK(chord != Chord{});
  CHECK(Chord{}.keys.empty());
}

TEST_CASE("chords that share a modifier coexist", "[chord]") {
  InputMap map;
  CHECK_FALSE(map.bind("save", Chord{Key::Ctrl, Key::S}).has_value());
  CHECK_FALSE(map.bind("copy", Chord{Key::Ctrl, Key::C}).has_value());
  CHECK_FALSE(map.bind("save_as", Chord{Key::Ctrl, Key::Shift, Key::S}).has_value());
  CHECK(map.bind("other", Chord{Key::S, Key::Ctrl}) == "save");

  map.update({press(Key::Ctrl), press(Key::C)}, 0.1F);
  CHECK(map.held("copy"));
  CHECK_FALSE(map.held("save"));
  map.update({release(Key::C), press(Key::Shift), press(Key::S)}, 0.1F);
  CHECK(map.held("save_as"));
  CHECK_FALSE(map.held("save"));
}

TEST_CASE("an empty chord never triggers", "[chord]") {
  InputMap map;
  map.bind("nothing", Chord{});
  map.update({}, 0.1F);
  CHECK_FALSE(map.held("nothing"));
}

TEST_CASE("chord equality ignores the order of keys", "[chord]") {
  CHECK(Chord{Key::Ctrl, Key::S} == Chord{Key::S, Key::Ctrl});
  CHECK(Chord{Key::Ctrl, Key::S} != Chord{Key::Ctrl, Key::C});
}

TEST_CASE("rebind with swap and no conflict frees the old input", "[input_map]") {
  InputMap map;
  map.bind("walk", Key::W);
  map.push_context("menu");
  map.bind("accept", Key::W);
  CHECK_FALSE(map.rebind("accept", Key::E, Conflict::Swap).has_value());
  map.update({press(Key::W)}, 0.1F);
  CHECK(map.held("walk"));
}

TEST_CASE("rebind reports, swaps and replaces", "[input_map]") {
  InputMap map;
  map.bind("jump", Key::Space);
  map.bind("fire", Input::make_button(1));
  CHECK(map.rebind("jump", Input::make_button(1), Conflict::Reject) == "fire");
  CHECK_FALSE(map.rebind("jump", Input::make_button(1), Conflict::Swap).has_value());
  map.update({press(Key::Space)}, 0.1F);
  CHECK(map.held("fire"));
  CHECK_FALSE(map.held("jump"));
  CHECK_FALSE(map.rebind("jump", Chord{Key::Space}, Conflict::Replace).has_value());
  map.update({}, 0.1F);
  CHECK(map.held("jump"));
  CHECK_FALSE(map.held("fire"));
}

TEST_CASE("an analog axis cannot trigger an action", "[input_map]") {
  InputMap map;
  CHECK_THROWS_AS(map.bind("jump", Input::make_axis(0)), std::invalid_argument);
}

TEST_CASE("quick presses inside one frame are not lost", "[input_map]") {
  InputMap map;
  map.bind("fire", Key::F);
  map.bind("crouch", Key::C);
  map.set_toggle("crouch", true);
  map.update({press(Key::F), press(Key::C)}, 0.1F);
  CHECK(map.held("crouch"));

  map.update({release(Key::F), press(Key::F), release(Key::C), press(Key::C)}, 0.1F);
  CHECK(map.released("fire"));
  CHECK(map.pressed("fire"));
  CHECK(map.held("fire"));
  CHECK(map.released("crouch"));
  CHECK_FALSE(map.pressed("crouch"));
  CHECK_FALSE(map.held("crouch"));

  map.update({release(Key::C), press(Key::C), release(Key::C), press(Key::C)}, 0.1F);
  CHECK(map.pressed("crouch"));
  CHECK(map.released("crouch"));
  CHECK_FALSE(map.held("crouch"));
}

TEST_CASE("a release inside a frame restarts the hold", "[input_map]") {
  InputMap map;
  map.bind("use", Key::E);
  map.set_hold_seconds("use", 0.5F);
  map.update({press(Key::E)}, 0.4F);
  map.update({release(Key::E), press(Key::E)}, 0.2F);
  CHECK_FALSE(map.held("use"));
  map.update({}, 0.3F);
  CHECK(map.held("use"));
}

TEST_CASE("the captured press triggers nothing", "[input_map]") {
  InputMap map;
  map.bind("jump", Key::Space);
  map.begin_capture("fire", {Input::make_key(Key::Tab)});
  map.update({press(Key::Tab)}, 0.1F);
  CHECK(map.is_capturing());
  map.update({press(Key::Space)}, 0.1F);
  CHECK_FALSE(map.is_capturing());
  CHECK_FALSE(map.pressed("jump"));
  CHECK_FALSE(map.held("fire"));
  map.update({}, 0.1F);
  CHECK_FALSE(map.pressed("fire"));
  map.update({release(Key::Space), press(Key::Space)}, 0.1F);
  CHECK(map.pressed("fire"));
}

TEST_CASE("numbers that are not finite fall back to safe values", "[input_map]") {
  const float nan = std::numeric_limits<float>::quiet_NaN();
  InputMap map;
  map.bind("use", Key::E);
  map.set_hold_seconds("use", nan);
  map.axis("move", AxisBinding{
                       .positive_key = Key::D,
                       .negative_key = Key::A,
                       .stick_input = std::nullopt,
                       .deadzone = nan,
                       .sensitivity = nan,
                   });
  map.update({press(Key::E), press(Key::D)}, nan);
  CHECK(map.held("use"));
  CHECK(map.axis("move") == 1.0F);
}
