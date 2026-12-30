#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <locale>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

#include "trysac/input_rebinding/chord.hpp"
#include "trysac/input_rebinding/input_map.hpp"
#include "trysac/input_rebinding/key.hpp"
#include "trysac/input_rebinding/profile.hpp"

using namespace trysac::input_rebinding;

TEST_CASE("save and load profile round trip", "[profile]") {
  InputMap map;
  map.bind("jump", Key::Space);
  map.set_hold_seconds("jump", 0.5F);
  map.bind("save", Chord{Key::Ctrl, Key::S});
  map.set_toggle("save", true);
  map.axis("move_x", AxisBindingConfig{
                         .positive_key = Key::D,
                         .negative_key = Key::A,
                         .stick_input = Input::make_axis(0),
                         .deadzone = 0.123456789F,
                         .invert = false,
                         .sensitivity = 1.337F,
                     });

  const std::string text = save_profile(map);
  REQUIRE(text.find("version=1") != std::string::npos);

  InputMap loaded;
  std::vector<int> bad_lines;
  load_profile(loaded, text, &bad_lines);
  REQUIRE(bad_lines.empty());
  CHECK(loaded == map);
}

TEST_CASE("save_profile writes one binding per line", "[profile]") {
  InputMap map;
  map.bind("jump", Key::Space);
  map.bind("save", Chord{Key::Ctrl, Key::S});
  map.axis("move_x", AxisBindingConfig{
                         .positive_key = Key::D,
                         .negative_key = Key::A,
                         .stick_input = Input::make_axis(0),
                         .deadzone = 0.1F,
                         .invert = false,
                         .sensitivity = 1.0F,
                     });

  const std::string text = save_profile(map);
  std::vector<std::string> lines;
  std::istringstream stream(text);
  for (std::string line; std::getline(stream, line);) {
    if (!line.empty()) {
      lines.push_back(line);
    }
  }
  REQUIRE(lines.size() == 4);
  CHECK(lines.at(0) == "version=1");
  int jump_lines = 0;
  int save_lines = 0;
  int move_lines = 0;
  for (const auto& line : lines) {
    jump_lines += std::string_view{line}.starts_with("jump=") ? 1 : 0;
    save_lines += std::string_view{line}.starts_with("save=") ? 1 : 0;
    move_lines += std::string_view{line}.starts_with("move_x=") ? 1 : 0;
  }
  CHECK(jump_lines == 1);
  CHECK(save_lines == 1);
  CHECK(move_lines == 1);
}

TEST_CASE("load profile reports bad lines and keeps unknown actions", "[profile]") {
  const std::string text =
      "version=1\n"
      "jump=key:Space\n"
      "badline_no_equals\n"
      "fire=key:UnknownKey\n"
      "move=axis:pos=D neg=A deadzone=0.2\n";
  InputMap map;
  std::vector<int> bad_lines;
  load_profile(map, text, &bad_lines);
  REQUIRE(bad_lines.size() == 2);
  CHECK(bad_lines.at(0) == 3);  // line 3 (1-based)
  CHECK(bad_lines.at(1) == 4);  // line 4
  // actions jump and move should exist.
  CHECK_FALSE(map.held("jump"));  // not pressed, but bound
  // Verify binding: press Space should trigger jump.
  map.update({InputEvent{.input = Input::make_key(Key::Space), .value = 1.0F}}, 1.0F / 60.0F);
  CHECK(map.pressed("jump"));
}

TEST_CASE("load profile rejects non-finite and malformed numbers", "[profile]") {
  const std::string text =
      "version=1\n"
      "a=axis:pos=D neg=A deadzone=nan\n"
      "b=axis:pos=D neg=A deadzone=1.5\n"
      "c=key:Space hold=0.1xyz\n"
      "d=button:12abc\n"
      "e=key:Space hold=nan\n"
      "f=axis:pos=D neg=A sensitivity=inf\n"
      "g=key:Space\n";
  InputMap map;
  std::vector<int> bad_lines;
  load_profile(map, text, &bad_lines);
  const std::vector<int> expected = {2, 3, 4, 5, 6, 7};
  CHECK(bad_lines == expected);
}

TEST_CASE("action names with special characters survive a profile", "[profile]") {
  InputMap original;
  original.bind("version", Key::A);
  original.bind("#menu=100%\n", Key::B);
  InputMap loaded;
  std::vector<int> bad_lines;
  load_profile(loaded, save_profile(original), &bad_lines);
  CHECK(bad_lines.empty());
  CHECK(loaded == original);

  load_profile(loaded, "a%=key:C\na%zz=key:C\nversion=x\n", &bad_lines);
  CHECK(bad_lines == std::vector<int>{1, 2, 3});
}

TEST_CASE("profiles do not depend on the global locale", "[profile]") {
  struct CommaDecimal : std::numpunct<char> {
   protected:
    [[nodiscard]] char do_decimal_point() const override { return ','; }
  };
  InputMap original;
  original.bind("use", Key::E);
  original.set_hold_seconds("use", 0.5F);
  const std::locale previous = std::locale::global(std::locale(std::locale::classic(), new CommaDecimal));
  const Profile text = save_profile(original);
  InputMap loaded;
  load_profile(loaded, text);
  std::locale::global(previous);
  CHECK(text == "version=1\nuse=key:E hold=0.5 toggle=0\n");
  CHECK(loaded == original);
}

TEST_CASE("profiles with Windows line endings load", "[profile]") {
  InputMap map;
  std::vector<int> bad_lines;
  load_profile(map, "version=1\r\n\r\njump=key:Space\r\n", &bad_lines);
  CHECK(bad_lines.empty());
}
