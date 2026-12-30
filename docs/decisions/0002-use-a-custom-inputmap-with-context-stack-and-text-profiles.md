# Use a custom InputMap with context stack and text profiles

Status: accepted (generated, pending human review)

## Context

The specification requires mapping inputs to actions with contexts, chords, conflict handling, capture, hold/toggle, and profile persistence.

## Decision

Implement a single InputMap class that manages a vector of contexts, with bindings stored per context. Discrete actions use single inputs or chords; analog axes are handled separately without context layering. Profiles are saved as a text format with version line.

## Consequences

The design is simple and covers all requirements. Context hiding is strict: any input owned by a higher context hides lower bindings, even if the higher binding's condition is not met. This matches the specification's statement that higher contexts hide lower actions using the same input.
