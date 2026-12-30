#include "trysac/input_rebinding/key.hpp"

#include <string>
#include <string_view>
#include <unordered_map>

namespace trysac::input_rebinding {

namespace {

const std::unordered_map<std::string, Key>& key_name_map() {
  static const std::unordered_map<std::string, Key> map = {
      {"Unknown", Key::Unknown},
      {"A", Key::A},
      {"B", Key::B},
      {"C", Key::C},
      {"D", Key::D},
      {"E", Key::E},
      {"F", Key::F},
      {"G", Key::G},
      {"H", Key::H},
      {"I", Key::I},
      {"J", Key::J},
      {"K", Key::K},
      {"L", Key::L},
      {"M", Key::M},
      {"N", Key::N},
      {"O", Key::O},
      {"P", Key::P},
      {"Q", Key::Q},
      {"R", Key::R},
      {"S", Key::S},
      {"T", Key::T},
      {"U", Key::U},
      {"V", Key::V},
      {"W", Key::W},
      {"X", Key::X},
      {"Y", Key::Y},
      {"Z", Key::Z},
      {"Space", Key::Space},
      {"Ctrl", Key::Ctrl},
      {"Shift", Key::Shift},
      {"Alt", Key::Alt},
      {"Escape", Key::Escape},
      {"Up", Key::Up},
      {"Down", Key::Down},
      {"Left", Key::Left},
      {"Right", Key::Right},
      {"Enter", Key::Enter},
      {"Tab", Key::Tab},
      {"Backspace", Key::Backspace},
      {"Delete", Key::Delete},
      {"Home", Key::Home},
      {"End", Key::End},
      {"PageUp", Key::PageUp},
      {"PageDown", Key::PageDown},
      {"F1", Key::F1},
      {"F2", Key::F2},
      {"F3", Key::F3},
      {"F4", Key::F4},
      {"F5", Key::F5},
      {"F6", Key::F6},
      {"F7", Key::F7},
      {"F8", Key::F8},
      {"F9", Key::F9},
      {"F10", Key::F10},
      {"F11", Key::F11},
      {"F12", Key::F12},
  };
  return map;
}

}  // namespace

std::string to_string(Key key) {
  switch (key) {
    case Key::Unknown:
      return "Unknown";
    case Key::A:
      return "A";
    case Key::B:
      return "B";
    case Key::C:
      return "C";
    case Key::D:
      return "D";
    case Key::E:
      return "E";
    case Key::F:
      return "F";
    case Key::G:
      return "G";
    case Key::H:
      return "H";
    case Key::I:
      return "I";
    case Key::J:
      return "J";
    case Key::K:
      return "K";
    case Key::L:
      return "L";
    case Key::M:
      return "M";
    case Key::N:
      return "N";
    case Key::O:
      return "O";
    case Key::P:
      return "P";
    case Key::Q:
      return "Q";
    case Key::R:
      return "R";
    case Key::S:
      return "S";
    case Key::T:
      return "T";
    case Key::U:
      return "U";
    case Key::V:
      return "V";
    case Key::W:
      return "W";
    case Key::X:
      return "X";
    case Key::Y:
      return "Y";
    case Key::Z:
      return "Z";
    case Key::Space:
      return "Space";
    case Key::Ctrl:
      return "Ctrl";
    case Key::Shift:
      return "Shift";
    case Key::Alt:
      return "Alt";
    case Key::Escape:
      return "Escape";
    case Key::Up:
      return "Up";
    case Key::Down:
      return "Down";
    case Key::Left:
      return "Left";
    case Key::Right:
      return "Right";
    case Key::Enter:
      return "Enter";
    case Key::Tab:
      return "Tab";
    case Key::Backspace:
      return "Backspace";
    case Key::Delete:
      return "Delete";
    case Key::Home:
      return "Home";
    case Key::End:
      return "End";
    case Key::PageUp:
      return "PageUp";
    case Key::PageDown:
      return "PageDown";
    case Key::F1:
      return "F1";
    case Key::F2:
      return "F2";
    case Key::F3:
      return "F3";
    case Key::F4:
      return "F4";
    case Key::F5:
      return "F5";
    case Key::F6:
      return "F6";
    case Key::F7:
      return "F7";
    case Key::F8:
      return "F8";
    case Key::F9:
      return "F9";
    case Key::F10:
      return "F10";
    case Key::F11:
      return "F11";
    case Key::F12:
      return "F12";
    case Key::Count:
      break;
  }
  return "Unknown";
}

std::optional<Key> key_from_string(std::string_view text) {
  const auto& map = key_name_map();
  const auto it = map.find(std::string(text));
  if (it == map.end()) {
    return std::nullopt;
  }
  return it->second;
}

}  // namespace trysac::input_rebinding
