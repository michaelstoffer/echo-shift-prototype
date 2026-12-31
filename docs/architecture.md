# Architecture (draft)

## Engine

Unreal Engine 5.8.4. Upgrades happen on their own branch, not alongside feature work.

## Principles

- C++ for core systems, Blueprint for tuning, UI hookups, and level dressing.
- Small components over deep inheritance.
- Data assets for tunable values.
- Single-player first. Keep gameplay state server-authoritative in shape so co-op stays possible.

## Module

`EchoShift` is the primary game module.

## Planned systems

- `UGrabComponent`: physics handle based grab, carry, and throw.
- `UValuableComponent`: weight, fragility, and value.
- `UDamageTrackerComponent`: tracks impacts and reduces value.
- `AExtractionZone`: banks carried value.
- `UImpactNoiseComponent`: turns physics hits into noise events, with a minimum threshold and a cooldown.
- `UEchoSubsystem`: world subsystem that schedules echoes, then reports each one to AI hearing and to audio and visual feedback.
- `AGuardCharacter` and its AI controller: patrol, investigate, search, return. Hearing uses Unreal's AI Perception.
- `UAlarmSubsystem`: tracks overall alarm state.

## Echo flow

Physics hit -> `UImpactNoiseComponent` -> `UEchoSubsystem` (delay) -> AI hearing event at the impact point -> guard investigates.

Loudness and reach calculations are plain functions with no world dependency, so they can be unit tested.

## Third-person carry

- Aim traces start from the camera, then reach is checked from the character, so players cannot grab through walls behind them.
- Held objects ignore the camera's collision probe, so carrying something large does not make the camera jump.

## Physics notes

Chaos physics is not deterministic across platforms, so the design must not depend on deterministic simulation.

## Testing

Unreal automation tests for value calculation, damage thresholds, echo loudness and reach, noise cooldown, and extraction banking. Physics feel is playtested manually.
