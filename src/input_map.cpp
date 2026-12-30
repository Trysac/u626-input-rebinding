#include "trysac/input_rebinding/input_map.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <ranges>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace trysac::input_rebinding {

namespace detail {
std::size_t InputHash::operator()(const Input& input) const noexcept {
  return (static_cast<std::size_t>(input.type) * 1000003U) + std::hash<int>()(input.code);
}
}  // namespace detail

namespace {
bool contains_all(const std::vector<Input>& outer, const std::vector<Input>& inner) {
  return std::ranges::all_of(inner,
                             [&outer](const Input& input) { return std::ranges::find(outer, input) != outer.end(); });
}
}  // namespace

InputMap::InputMap() {
  contexts_.push_back(Context{.name = "default", .action_bindings = {}, .input_to_bindings = {}});
}

InputMap::~InputMap() = default;

InputMap::InputMap(InputMap&&) noexcept = default;
InputMap& InputMap::operator=(InputMap&&) noexcept = default;

void InputMap::ensure_action_exists(const std::string& action) {
  if (!logical_states_.contains(action)) {
    logical_states_[action] = false;
    hold_timers_[action] = 0.0F;
    prev_conditions_[action] = false;
    pressed_this_frame_[action] = false;
    released_this_frame_[action] = false;
  }
}

bool InputMap::is_input_held(const Input& input) const {
  if (input.type == InputType::Axis) {
    return false;  // axes are not 'held'
  }
  return held_inputs_.contains(input);
}

std::vector<Input> InputMap::binding_inputs(const ActionBinding& binding) {
  std::vector<Input> inputs;
  if (binding.type == ActionBinding::Type::Single) {
    inputs.push_back(binding.single_input);
  } else {
    for (const Key k : binding.chord.keys) {
      inputs.push_back(Input::make_key(k));
    }
  }
  return inputs;
}

bool InputMap::evaluate_binding(const ActionBinding& binding, size_t context_index) const {
  // Check if any input is owned by a higher context.
  for (const Input& inp : binding_inputs(binding)) {
    for (size_t i = 0; i < context_index; ++i) {
      if (contexts_.at(i).input_to_bindings.contains(inp)) {
        return false;  // hidden by higher context
      }
    }
  }
  const std::vector<Input> own = binding_inputs(binding);
  const auto held = [this](const Input& input) { return is_input_held(input); };
  if (own.empty() || !std::ranges::all_of(own, held)) {
    return false;
  }
  // A fully held chord in the same context that needs these inputs and more wins over this binding.
  return std::ranges::none_of(contexts_.at(context_index).action_bindings, [&](const auto& entry) {
    const std::vector<Input> wider = binding_inputs(entry.second);
    return contains_all(wider, own) && !contains_all(own, wider) && std::ranges::all_of(wider, held);
  });
}

void InputMap::add_binding_to_context(size_t context_index, const ActionBinding& binding) {
  Context& ctx = contexts_.at(context_index);
  ctx.action_bindings[binding.action] = binding;
  for (const Input& inp : binding_inputs(binding)) {
    ctx.input_to_bindings[inp].push_back(binding.action);
  }
}

void InputMap::remove_binding_from_context(size_t context_index, const std::string& action) {
  Context& ctx = contexts_.at(context_index);
  const auto it = ctx.action_bindings.find(action);
  if (it == ctx.action_bindings.end()) {
    return;
  }
  const ActionBinding binding = it->second;
  for (const Input& inp : binding_inputs(binding)) {
    const auto vec_it = ctx.input_to_bindings.find(inp);
    if (vec_it != ctx.input_to_bindings.end()) {
      auto& vec = vec_it->second;
      vec.erase(std::ranges::remove(vec, action).begin(), vec.end());
      if (vec.empty()) {
        ctx.input_to_bindings.erase(vec_it);
      }
    }
  }
  ctx.action_bindings.erase(it);
}

std::optional<std::string> InputMap::bind_internal(const std::string& action, std::optional<Input> single,
                                                   std::optional<Chord> chord, Conflict conflict) {
  if (contexts_.empty()) {
    return std::nullopt;
  }
  if (single && single->type == InputType::Axis) {
    throw std::invalid_argument("an analog axis cannot trigger an action; use axis()");
  }
  ensure_action_exists(action);
  Context& ctx = contexts_.front();

  // Find existing binding for this action.
  const auto existing_it = ctx.action_bindings.find(action);
  ActionBinding old_binding;
  bool has_old = false;
  if (existing_it != ctx.action_bindings.end()) {
    old_binding = existing_it->second;
    has_old = true;
  }

  // Determine conflict: find any other binding that uses any of the new inputs.
  std::vector<Input> new_inputs;
  if (single) {
    new_inputs.push_back(*single);
  } else if (chord) {
    for (const Key k : chord->keys) {
      new_inputs.push_back(Input::make_key(k));
    }
  }

  std::optional<std::string> conflicting_action;
  bool has_conflict = false;
  for (const auto& [act, bind] : ctx.action_bindings) {
    if (act == action) {
      continue;
    }
    // Bindings that only share some keys may coexist: the one that needs more held keys wins.
    const std::vector<Input> inputs = binding_inputs(bind);
    if (contains_all(inputs, new_inputs) && contains_all(new_inputs, inputs)) {
      conflicting_action = act;
      has_conflict = true;
      break;
    }
  }

  if (has_conflict && conflicting_action.has_value()) {
    const auto& conflicting = *conflicting_action;
    if (conflict == Conflict::Reject) {
      return conflicting;
    }
    if (conflict == Conflict::Replace) {
      // Remove conflicting binding.
      remove_binding_from_context(0, conflicting);
    } else if (conflict == Conflict::Swap) {
      // Capture the conflicting action's own per-action settings before removing it.
      ActionBinding conflicting_binding;
      const auto conflicting_it = ctx.action_bindings.find(conflicting);
      if (conflicting_it != ctx.action_bindings.end()) {
        conflicting_binding = conflicting_it->second;
      }
      // Swap bindings: this action gets new inputs, conflicting action gets old inputs.
      remove_binding_from_context(0, conflicting);
      if (has_old) {
        remove_binding_from_context(0, action);
        ActionBinding swapped;
        swapped.action = conflicting;
        if (old_binding.type == ActionBinding::Type::Single) {
          swapped.type = ActionBinding::Type::Single;
          swapped.single_input = old_binding.single_input;
        } else {
          swapped.type = ActionBinding::Type::Chord;
          swapped.chord = old_binding.chord;
        }
        swapped.hold_seconds = conflicting_binding.hold_seconds;
        swapped.toggle = conflicting_binding.toggle;
        add_binding_to_context(0, swapped);
      }
    }
  }

  // Remove the old binding; this does nothing when Swap already removed it.
  remove_binding_from_context(0, action);

  // Add new binding.
  ActionBinding new_binding;
  new_binding.action = action;
  if (single) {
    new_binding.type = ActionBinding::Type::Single;
    new_binding.single_input = *single;
  } else if (chord) {
    new_binding.type = ActionBinding::Type::Chord;
    new_binding.chord = *chord;
  }
  // Settings stored while the action was unbound apply to this first binding.
  PendingSettings pending;
  if (const auto pending_it = pending_settings_.find(action); pending_it != pending_settings_.end()) {
    pending = pending_it->second;
    pending_settings_.erase(pending_it);
  }
  new_binding.hold_seconds = has_old ? old_binding.hold_seconds : pending.hold_seconds.value_or(0.0F);
  new_binding.toggle = has_old ? old_binding.toggle : pending.toggle.value_or(false);
  add_binding_to_context(0, new_binding);

  return std::nullopt;
}

std::optional<std::string> InputMap::bind(const std::string& action, Key key, Conflict conflict) {
  return bind_internal(action, Input::make_key(key), std::nullopt, conflict);
}

std::optional<std::string> InputMap::bind(const std::string& action, const Chord& chord, Conflict conflict) {
  return bind_internal(action, std::nullopt, chord, conflict);
}

std::optional<std::string> InputMap::bind(const std::string& action, const Input& input, Conflict conflict) {
  if (input.type == InputType::Key) {
    return bind(action, static_cast<Key>(input.code), conflict);
  }
  return bind_internal(action, input, std::nullopt, conflict);
}

std::optional<std::string> InputMap::rebind(const std::string& action, Key key, Conflict conflict) {
  return bind(action, key, conflict);
}

std::optional<std::string> InputMap::rebind(const std::string& action, const Chord& chord, Conflict conflict) {
  return bind(action, chord, conflict);
}

std::optional<std::string> InputMap::rebind(const std::string& action, const Input& input, Conflict conflict) {
  return bind(action, input, conflict);
}

void InputMap::axis(const std::string& action, const AxisBindingConfig& config) {
  AxisBindingConfig checked = config;
  if (!std::isfinite(checked.deadzone) || checked.deadzone < 0.0F || checked.deadzone >= 1.0F) {
    checked.deadzone = 0.0F;
  }
  if (!std::isfinite(checked.sensitivity)) {
    checked.sensitivity = 1.0F;
  }
  axis_bindings_[action] = checked;
  axis_values_[action] = 0.0F;
  ensure_action_exists(action);  // so pressed/held queries work (though axis actions don't use them)
}

float InputMap::axis(const std::string& action) const { return axis_value(action); }

float InputMap::axis_value(const std::string& action) const {
  const auto it = axis_values_.find(action);
  return (it != axis_values_.end()) ? it->second : 0.0F;
}

void InputMap::push_context(const std::string& name) {
  Context ctx;
  ctx.name = name;
  contexts_.insert(contexts_.begin(), std::move(ctx));
}

void InputMap::pop_context() {
  if (contexts_.size() <= 1) {
    return;
  }
  contexts_.erase(contexts_.begin());
  // held_inputs_ and input_values_ are physical state: keep them so a key that is still down stays held.
  for (auto& entry : hold_timers_) {
    entry.second = 0.0F;
  }
  for (auto& entry : logical_states_) {
    entry.second = false;
  }
  for (auto& entry : prev_conditions_) {
    entry.second = false;
  }
  for (auto& entry : pressed_this_frame_) {
    entry.second = false;
  }
  for (auto& entry : released_this_frame_) {
    entry.second = false;
  }
  // Re-derive every still-bound action from the physical state under the remaining stack. A key that is
  // still down reads as held, and the next update reports no spurious press for it.
  std::unordered_set<std::string> seen;
  for (size_t i = 0; i < contexts_.size(); ++i) {
    for (const auto& [action, binding] : contexts_.at(i).action_bindings) {
      if (!seen.insert(action).second) {
        continue;
      }
      ensure_action_exists(action);
      const bool cond = evaluate_binding(binding, i);
      prev_conditions_[action] = cond;
      if (!binding.toggle && binding.hold_seconds <= 0.0F) {
        logical_states_[action] = cond;
      }
    }
  }
}

void InputMap::set_hold_seconds(const std::string& action, float seconds) {
  ensure_action_exists(action);
  seconds = std::isfinite(seconds) ? std::max(seconds, 0.0F) : 0.0F;
  // Update hold_seconds for all bindings of this action? The property is per action, but stored in binding.
  // We'll update in topmost context where action is bound.
  for (auto& ctx : contexts_) {
    const auto it = ctx.action_bindings.find(action);
    if (it != ctx.action_bindings.end()) {
      it->second.hold_seconds = seconds;
      return;
    }
  }
  // Not bound yet: keep the value and apply it on the next bind() of this action.
  pending_settings_[action].hold_seconds = seconds;
}

void InputMap::set_toggle(const std::string& action, bool toggle) {
  ensure_action_exists(action);
  for (auto& ctx : contexts_) {
    const auto it = ctx.action_bindings.find(action);
    if (it != ctx.action_bindings.end()) {
      it->second.toggle = toggle;
      return;
    }
  }
  // Not bound yet: keep the value and apply it on the next bind() of this action.
  pending_settings_[action].toggle = toggle;
}

void InputMap::begin_capture(const std::string& action, const std::vector<Input>& reserved) {
  capturing_ = true;
  capturing_action_ = action;
  reserved_inputs_.clear();
  for (const Input& inp : reserved) {
    reserved_inputs_.insert(inp);
  }
}

void InputMap::cancel_capture() {
  capturing_ = false;
  capturing_action_.clear();
  reserved_inputs_.clear();
}

bool InputMap::is_capturing() const { return capturing_; }

void InputMap::update(const std::vector<InputEvent>& events, float dt) {
  // Reset per-frame edge flags.
  for (auto& entry : pressed_this_frame_) {
    entry.second = false;
  }
  for (auto& entry : released_this_frame_) {
    entry.second = false;
  }

  // Build the highest-priority context index per action (contexts_ index 0 is topmost).
  std::unordered_map<std::string, size_t> topmost;
  for (size_t i = 0; i < contexts_.size(); ++i) {
    for (const auto& [action, binding] : contexts_.at(i).action_bindings) {
      if (!topmost.contains(action)) {
        topmost[action] = i;
      }
    }
  }

  // Actions that are no longer bound must not keep a stale held state.
  for (auto& [action, logical] : logical_states_) {
    if (!topmost.contains(action)) {
      logical = false;
      hold_timers_[action] = 0.0F;
      prev_conditions_[action] = false;
    }
  }

  const auto effective_condition = [&](const std::string& action) -> bool {
    const auto it = topmost.find(action);
    if (it == topmost.end()) {
      return false;
    }
    const Context& ctx = contexts_.at(it->second);
    const auto bit = ctx.action_bindings.find(action);
    if (bit == ctx.action_bindings.end()) {
      return false;
    }
    return evaluate_binding(bit->second, it->second);
  };

  // Count how often each condition switches on and off, starting from its state in the last frame.
  struct Edges {
    bool condition = false;
    int rises = 0;
    int falls = 0;
  };
  std::unordered_map<std::string, Edges> edges;
  for (const auto& [action, idx] : topmost) {
    ensure_action_exists(action);
    edges[action].condition = prev_conditions_[action];
  }

  const auto sample = [&] {
    for (auto& [action, edge] : edges) {
      const bool condition = effective_condition(action);
      edge.rises += (condition && !edge.condition) ? 1 : 0;
      edge.falls += (!condition && edge.condition) ? 1 : 0;
      edge.condition = condition;
    }
  };

  // First apply all events to the raw input state and handle capture, sampling
  // whether each action's binding condition was satisfied at any point.
  bool pending_capture = false;
  Input captured_input;
  std::string pending_action;
  for (const InputEvent& ev : events) {
    input_values_[ev.input] = ev.value;
    if (ev.input.type == InputType::Key || ev.input.type == InputType::Button) {
      if (ev.value > 0.5F) {
        held_inputs_.insert(ev.input);
      } else {
        held_inputs_.erase(ev.input);
      }
      // Handle capture.
      if (capturing_ && ev.value > 0.5F) {
        if (ev.input == Input::make_key(Key::Escape)) {
          cancel_capture();
        } else if (!reserved_inputs_.contains(ev.input)) {
          pending_capture = true;
          captured_input = ev.input;
          pending_action = capturing_action_;
          cancel_capture();
          // The captured press belongs to the capture: it triggers nothing until it is pressed again.
          held_inputs_.erase(ev.input);
        }
      }
    }
    sample();
  }
  // Final sample: covers frames with no events and the end-of-frame state.
  sample();

  // Evaluate every action exactly once per frame, advancing hold timers by dt.
  const float elapsed = std::isfinite(dt) ? std::max(dt, 0.0F) : 0.0F;
  for (const auto& [action, edge] : edges) {
    const ActionBinding& binding = contexts_.at(topmost.at(action)).action_bindings.at(action);
    bool& logical = logical_states_[action];
    const bool was_logical = logical;
    prev_conditions_[action] = edge.condition;

    if (binding.toggle) {
      // Every press flips the state, also when several presses arrive in one frame.
      logical = was_logical != (edge.rises % 2 == 1);
      pressed_this_frame_[action] = edge.rises > (was_logical ? 1 : 0);
      released_this_frame_[action] = edge.rises > (was_logical ? 0 : 1);
    } else if (binding.hold_seconds > 0.0F) {
      float& timer = hold_timers_[action];
      if (edge.falls > 0 || !edge.condition) {
        timer = 0.0F;
      }
      if (edge.condition) {
        timer += elapsed;
      }
      logical = edge.condition && timer >= binding.hold_seconds;
      pressed_this_frame_[action] = logical && (!was_logical || edge.falls > 0);
      released_this_frame_[action] = was_logical && (!logical || edge.falls > 0);
    } else {
      logical = edge.condition;
      pressed_this_frame_[action] = edge.rises > 0;
      released_this_frame_[action] = edge.falls > 0;
    }
  }

  // Apply the captured binding after evaluation so it takes effect next frame.
  if (pending_capture) {
    bind(pending_action, captured_input, Conflict::Replace);
  }

  // Compute axis values.
  for (const auto& [action, config] : axis_bindings_) {
    axis_values_[action] = compute_axis_value(config);
  }
}

float InputMap::compute_axis_value(const AxisBindingConfig& config) const {
  float value = 0.0F;
  if (config.stick_input) {
    const auto it = input_values_.find(*config.stick_input);
    if (it != input_values_.end() && std::isfinite(it->second)) {
      value += it->second;
    }
  }
  if (is_input_held(Input::make_key(config.positive_key))) {
    value += 1.0F;
  }
  if (is_input_held(Input::make_key(config.negative_key))) {
    value -= 1.0F;
  }
  if (!std::isfinite(value)) {
    return 0.0F;
  }

  float deadzone = config.deadzone;
  if (!std::isfinite(deadzone) || deadzone < 0.0F || deadzone >= 1.0F) {
    deadzone = 0.0F;
  }
  const float abs_val = std::abs(value);
  if (abs_val <= deadzone) {
    value = 0.0F;
  } else {
    value = std::copysign((abs_val - deadzone) / (1.0F - deadzone), value);
  }
  float sensitivity = config.sensitivity;
  if (!std::isfinite(sensitivity)) {
    sensitivity = 1.0F;
  }
  value *= sensitivity;
  if (config.invert) {
    value = -value;
  }
  if (!std::isfinite(value)) {
    return 0.0F;
  }
  return std::clamp(value, -1.0F, 1.0F);
}

bool InputMap::pressed(const std::string& action) const {
  const auto it = pressed_this_frame_.find(action);
  return (it != pressed_this_frame_.end()) ? it->second : false;
}

bool InputMap::held(const std::string& action) const {
  const auto it = logical_states_.find(action);
  return (it != logical_states_.end()) ? it->second : false;
}

bool InputMap::released(const std::string& action) const {
  const auto it = released_this_frame_.find(action);
  return (it != released_this_frame_.end()) ? it->second : false;
}

bool InputMap::operator==(const InputMap& other) const {
  // Compare contexts (bindings and input ownership).
  if (contexts_.size() != other.contexts_.size()) {
    return false;
  }
  for (size_t i = 0; i < contexts_.size(); ++i) {
    const auto& a = contexts_.at(i);
    const auto& b = other.contexts_.at(i);
    if (a.name != b.name) {
      return false;
    }
    if (a.action_bindings.size() != b.action_bindings.size()) {
      return false;
    }
    for (const auto& [action, binding_a] : a.action_bindings) {
      const auto it = b.action_bindings.find(action);
      if (it == b.action_bindings.end()) {
        return false;
      }
      const auto& binding_b = it->second;
      if (binding_a.type != binding_b.type) {
        return false;
      }
      if (binding_a.hold_seconds != binding_b.hold_seconds) {
        return false;
      }
      if (binding_a.toggle != binding_b.toggle) {
        return false;
      }
      if (binding_a.type == ActionBinding::Type::Single) {
        if (binding_a.single_input != binding_b.single_input) {
          return false;
        }
      } else if (binding_a.chord != binding_b.chord) {
        return false;
      }
    }
  }
  // Compare axis bindings.
  return axis_bindings_ == other.axis_bindings_;
}

}  // namespace trysac::input_rebinding
