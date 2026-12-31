# Architecture (draft)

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
- `UAlarmSubsystem`: tracks noise and alarm state.

## Physics notes

Chaos physics is not deterministic across platforms, so the design must not depend on deterministic simulation.

## Testing

Unreal automation tests for value calculation, damage thresholds, and extraction banking. Physics feel is playtested manually.
