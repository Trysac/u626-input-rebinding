# Changelog

All notable changes to this project are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and this project
adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

### Changed

- Chords conflict only when they use the same keys, so Ctrl+S and Ctrl+C can be bound together. The binding that needs more held keys wins.
- The press taken by a capture triggers no action.
- Binding an analog axis to an action throws `std::invalid_argument`.

### Fixed

- `Conflict::Swap` without a conflict no longer keeps the old input reserved.
- Several presses in one frame are all reported, and a release inside a frame restarts the hold time.
- Chord equality ignores key order, and an empty chord never triggers.
- Profiles do not depend on the global locale, keep special characters in action names and accept Windows line endings.

### Added

- `rebind`, the one-argument `axis` and the `AxisBinding` and `Profile` names.
- Added input-rebinding library with contexts, chords, axis bindings, conflict resolution, capture, hold/toggle, and profile save/load.
- Initial project structure from the factory utility template.
