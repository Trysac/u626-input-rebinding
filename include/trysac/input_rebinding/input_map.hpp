/// @file
/// @brief Maps inputs to game actions with contexts, chords, rebinding and profiles.
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "trysac/input_rebinding/axis_binding.hpp"
#include "trysac/input_rebinding/chord.hpp"
#include "trysac/input_rebinding/conflict.hpp"
#include "trysac/input_rebinding/input.hpp"
#include "trysac/input_rebinding/key.hpp"

namespace trysac::input_rebinding {

namespace detail {
/// @brief Hash functor for Input.
struct InputHash {
  /// @brief Computes a hash value for an input.
  /// @param input The input to hash.
  /// @return The hash value.
  std::size_t operator()(const Input& input) const noexcept;
};
}  // namespace detail

/// @brief Manages input bindings, action states, contexts and rebinding.
class InputMap {
 public:
  /// @brief Constructs a map with a single default context.
  InputMap();
  /// @brief Destroys the map.
  ~InputMap();

  /// @brief Copy constructor (deleted).
  InputMap(const InputMap&) = delete;
  /// @brief Copy assignment operator (deleted).
  InputMap& operator=(const InputMap&) = delete;
  /// @brief Move constructor.
  /// @param other The map to move from.
  InputMap(InputMap&& other) noexcept;
  /// @brief Move assignment operator.
  /// @param other The map to move from.
  /// @return This map.
  InputMap& operator=(InputMap&& other) noexcept;

  /// @brief Binds an action to a single key in the current top context.
  /// @param action The action name.
  /// @param key The key to bind.
  /// @param conflict Conflict resolution policy.
  /// @return If Conflict::Reject and a conflict occurs, returns the name of the conflicting action; otherwise
  /// std::nullopt.
  std::optional<std::string> bind(const std::string& action, Key key, Conflict conflict = Conflict::Reject);

  /// @brief Binds an action to a chord in the current top context.
  /// @param action The action name.
  /// @param chord The chord to bind.
  /// @param conflict Conflict resolution policy.
  /// @return If Conflict::Reject and a conflict occurs, returns the name of the conflicting action; otherwise
  /// std::nullopt.
  std::optional<std::string> bind(const std::string& action, const Chord& chord, Conflict conflict = Conflict::Reject);

  /// @brief Binds an action to a generic input in the current top context.
  /// Accepts keys and buttons. An analog axis cannot trigger an action: use axis() for it.
  /// @param action The action name.
  /// @param input The input to bind.
  /// @param conflict Conflict resolution policy.
  /// @return If Conflict::Reject and a conflict occurs, returns the name of the conflicting action; otherwise
  /// std::nullopt.
  /// @throws std::invalid_argument If the input is an analog axis.
  std::optional<std::string> bind(const std::string& action, const Input& input, Conflict conflict = Conflict::Reject);

  /// @brief Changes the key of an action. Same as bind(); hold and toggle settings are kept.
  /// @param action The action name.
  /// @param key The new key.
  /// @param conflict Conflict resolution policy.
  /// @return The action that already uses the key when Conflict::Reject refuses the change.
  std::optional<std::string> rebind(const std::string& action, Key key, Conflict conflict);

  /// @brief Changes the chord of an action. Same as bind(); hold and toggle settings are kept.
  /// @param action The action name.
  /// @param chord The new chord.
  /// @param conflict Conflict resolution policy.
  /// @return The action that already uses the chord when Conflict::Reject refuses the change.
  std::optional<std::string> rebind(const std::string& action, const Chord& chord, Conflict conflict);

  /// @brief Changes the input of an action. Same as bind(); hold and toggle settings are kept.
  /// @param action The action name.
  /// @param input The new key or button.
  /// @param conflict Conflict resolution policy.
  /// @return The action that already uses the input when Conflict::Reject refuses the change.
  /// @throws std::invalid_argument If the input is an analog axis.
  std::optional<std::string> rebind(const std::string& action, const Input& input, Conflict conflict);

  /// @brief Binds an action to an analog axis composed of keys and a stick.
  /// Axis bindings are global and not affected by contexts. A dead zone outside [0, 1) becomes 0 and a
  /// sensitivity that is not finite becomes 1.
  /// @param action The action name.
  /// @param config The configuration of the axis.
  void axis(const std::string& action, const AxisBindingConfig& config);

  /// @brief Returns the current axis value for an axis action (after calling update()).
  /// @param action The action name.
  /// @return The value in [-1, 1], or 0.0 if the action is not an axis.
  [[nodiscard]] float axis(const std::string& action) const;

  /// @brief Same as the one-argument axis().
  /// @param action The action name.
  /// @return The value in [-1, 1], or 0.0 if the action is not an axis.
  [[nodiscard]] float axis_value(const std::string& action) const;

  /// @brief Pushes a new context on top of the stack.
  /// @param name The context name (informational).
  void push_context(const std::string& name);

  /// @brief Pops the top context. At least one context always remains.
  /// Physical input state is kept: a key still held stays held under the remaining bindings.
  /// Hold timers restart and toggle actions switch off.
  void pop_context();

  /// @brief Sets the required hold duration before an action is considered pressed.
  /// If the action is not bound yet, the value is stored and applied by the next bind() of that action.
  /// @param action The action name.
  /// @param seconds Hold duration in seconds (negative values are clamped to 0).
  void set_hold_seconds(const std::string& action, float seconds);

  /// @brief Sets whether the action should toggle on each press.
  /// If the action is not bound yet, the value is stored and applied by the next bind() of that action.
  /// @param action The action name.
  /// @param toggle True to enable toggle mode.
  void set_toggle(const std::string& action, bool toggle);

  /// @brief Begins capturing the next input press to bind to the given action.
  /// Escape cancels the capture. An input in `reserved` is refused and the capture goes on. Analog axes are
  /// ignored. The captured press triggers no action until the input is pressed again.
  /// @param action The action to rebind.
  /// @param reserved Inputs that are refused during capture.
  void begin_capture(const std::string& action, const std::vector<Input>& reserved = {});

  /// @brief Cancels any ongoing capture.
  void cancel_capture();

  /// @brief Returns true if a capture is in progress.
  /// @return True if capturing.
  [[nodiscard]] bool is_capturing() const;

  /// @brief Processes input events for the current frame and updates action states.
  /// @param events The events that occurred during this frame (order matters).
  /// @param dt The frame duration in seconds (used for hold timing).
  void update(const std::vector<InputEvent>& events, float dt);

  /// @brief Returns true if the action was pressed at some point during the last update.
  /// @param action The action name.
  /// @return True if the action was pressed this frame.
  [[nodiscard]] bool pressed(const std::string& action) const;

  /// @brief Returns true if the action is held at the end of the last update.
  /// @param action The action name.
  /// @return True if the action is held.
  [[nodiscard]] bool held(const std::string& action) const;

  /// @brief Returns true if the action was released at some point during the last update.
  /// @param action The action name.
  /// @return True if the action was released this frame.
  [[nodiscard]] bool released(const std::string& action) const;

  /// @brief Equality comparison (used for profile round-trip tests).
  /// @param other The other map to compare against.
  /// @return True if both maps have equal bindings.
  bool operator==(const InputMap& other) const;

  // Friends for profile serialization.
  friend std::string save_profile(const InputMap& map);
  friend void load_profile(InputMap& map, const std::string& text, std::vector<int>* bad_lines);

 private:
  struct ActionBinding {
    enum class Type : std::uint8_t {
      Single,
      Chord,
    } type = Type::Single;
    std::string action;
    Input single_input;
    Chord chord;
    float hold_seconds = 0.0F;
    bool toggle = false;
  };

  struct Context {
    std::string name;
    std::unordered_map<std::string, ActionBinding> action_bindings;
    std::unordered_map<Input, std::vector<std::string>, detail::InputHash> input_to_bindings;
  };

  std::vector<Context> contexts_;
  std::unordered_map<std::string, AxisBindingConfig> axis_bindings_;
  std::unordered_map<std::string, float> axis_values_;
  std::unordered_map<std::string, bool> logical_states_;
  std::unordered_map<std::string, float> hold_timers_;
  std::unordered_map<std::string, bool> prev_conditions_;
  std::unordered_map<std::string, bool> pressed_this_frame_;
  std::unordered_map<std::string, bool> released_this_frame_;
  std::unordered_map<Input, float, detail::InputHash> input_values_;
  std::unordered_set<Input, detail::InputHash> held_inputs_;

  struct PendingSettings {
    std::optional<float> hold_seconds;
    std::optional<bool> toggle;
  };
  std::unordered_map<std::string, PendingSettings> pending_settings_;

  bool capturing_ = false;
  std::string capturing_action_;
  std::unordered_set<Input, detail::InputHash> reserved_inputs_;

  void ensure_action_exists(const std::string& action);
  [[nodiscard]] bool is_input_held(const Input& input) const;
  [[nodiscard]] static std::vector<Input> binding_inputs(const ActionBinding& binding);
  [[nodiscard]] bool evaluate_binding(const ActionBinding& binding, size_t context_index) const;
  void add_binding_to_context(size_t context_index, const ActionBinding& binding);
  void remove_binding_from_context(size_t context_index, const std::string& action);
  std::optional<std::string> bind_internal(const std::string& action, std::optional<Input> single,
                                           std::optional<Chord> chord, Conflict conflict);
  [[nodiscard]] float compute_axis_value(const AxisBindingConfig& config) const;
};

}  // namespace trysac::input_rebinding
