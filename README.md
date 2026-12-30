# input-rebinding

A C++20 library that maps keys, buttons and axes to game actions with contexts, chords, conflict checks and profiles that survive new versions.

## Features

- Bind actions to single keys, chords, or composite axes (keys + analog stick).
- Context stack: higher contexts can hide lower context bindings.
- Conflict resolution when rebinding: reject, swap, or replace.
- Capture mode for user-friendly rebinding with reserved inputs.
- Per-action hold duration and toggle mode for accessibility.
- Save and load bindings as text profiles (version 1).
- Context pop never leaves keys stuck as held.

## Installation

This package is not yet published; install from the repository:

```bash
git clone <repository-url>
cd input-rebinding
cmake -S . -B build -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

## Usage

```cpp
#include <trysac/input_rebinding/input_map.hpp>

using namespace trysac::input_rebinding;

int main() {
    InputMap map;
    map.bind("jump", Key::Space);
    map.axis("move_x", AxisBindingConfig{.positive_key = Key::D,
                                         .negative_key = Key::A,
                                         .stick_input = Input::make_axis(0),
                                         .deadzone = 0.2F,
                                         .invert = false,
                                         .sensitivity = 1.0F,
                                         });

    const std::vector<InputEvent> events = {{InputEvent{.input = Input::make_key(Key::Space), .value = 1.0F,}}};
    map.update(events, 1.0F / 60.0F);

    if (map.pressed("jump")) {
        // jump!
    }
    const float move = map.axis("move_x");
    if (move > 0.0F) {
        // move right
    }
    return 0;
}
```

## How to verify

Run the tests (requires CMake, Ninja, clang, vcpkg):

```bash
cmake -P scripts/configure.cmake
cmake -P scripts/check.cmake
```

The conformance suite was not run: this library has no external conformance suite, so no SHA-256 checksum is pinned.
