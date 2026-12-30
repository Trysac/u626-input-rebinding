# Architecture

This library provides input mapping and rebinding for games and other interactive applications.

## Core Concepts

- **Input** identifies a concrete source: a keyboard key, a button, or an analog axis.
- **ActionBinding** associates an action name with either a single input, a chord of keys, or an axis configuration.
- **InputMap** manages a stack of contexts. Bindings are added to the top context; higher contexts hide lower ones for the same inputs.
- **AxisBinding** combines positive/negative keys and an optional analog stick into a composite axis value with deadzone, inversion and sensitivity.
- **Profiles** serialize bindings to a text format (version 1) and can be reloaded, with errors reported by line number.

## Design Decisions

- Contexts are layers: the topmost binding for an input wins, even if the binding is a chord whose other keys are not currently held.
- In one context, the binding that needs the most keys wins among those fully held, so a chord takes precedence over a single binding.
- Edge detection for pressed/released is done incrementally while processing events, allowing both flags to be true if a key is pressed and released in the same frame.
- Hold timing uses the passed `dt` and only triggers after the duration is reached; the timer resets when the input is released.
- Toggle mode flips the logical state on each rising edge of the underlying input condition.
- Capture mode binds the next valid key/button to the action; Escape cancels. The captured press triggers no action.

## Thread Safety

`InputMap` is not thread-safe; it should be used from a single thread, typically the game loop.
