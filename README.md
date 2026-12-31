# Echo Shift (prototype)

A physics-driven heist game for PC, built with Unreal Engine 5.8.4 and C++. Aimed at players aged 10 to 30.

**Status:** experimental

## Concept

You and a small crew-of-one sneak into a location, grab valuables that have real weight and fragility, and carry them to extraction before time or alarms run out. Every object is physical, so mistakes are funny and expensive.

The hook is sound. Hard impacts ring out again as an echo a moment later, and guards come to investigate where the echo sounded. A dropped vase gives you away, but a thrown one can pull a guard off your route.

## Project goals

- Portfolio piece with a clean, tested C++ codebase.
- Fast, replayable 10 to 15 minute runs.
- Possible release on Steam or a game site if the prototype proves fun.

## Getting started

Requires Windows, Unreal Engine 5.8.4, and Git LFS. Epic recommends [Visual Studio 2026](https://dev.epicgames.com/documentation/unreal-engine/setting-up-visual-studio-development-environment-for-cplusplus-projects-in-unreal-engine?application_version=5.8) with the "Desktop development with C++" and "Game development with C++" workloads.

1. Run `git lfs install`, then clone this repo.
2. Right-click `EchoShift.uproject` and choose **Generate Visual Studio project files**.
3. Open the generated solution and build `Development Editor` for `Win64`.
4. Open `EchoShift.uproject`.

To run the tests, see [tests/README.md](tests/README.md).

## Controls

| Action | Keyboard and mouse | Gamepad |
|---|---|---|
| Move | WASD | Left stick |
| Look | Mouse | Right stick |
| Jump | Space | Bottom face button |
| Sprint (hold) | Left Shift | Left shoulder |
| Grab or drop | E | Left face button |
| Throw (hold to charge, release to throw) | Left mouse button | Right trigger |

Speeds, camera distance, look sensitivity, and grab and throw settings are in `Config/DefaultGame.ini`. Restart the editor after changing them.

To try grabbing, press the backtick key while playing and enter `SpawnTestProps`. It places four crates (2, 20, 45, and 90 kg), a wall, and two red floor markers. The large marker is a throw target 8 m from the small one. The 90 kg crate is too heavy to lift.

## Docs

- [Game design](docs/game-design.md)
- [Architecture](docs/architecture.md)
- [Milestones](docs/milestones.md)
- [Roadmap](ROADMAP.md)
- [Changelog](CHANGELOG.md)
- [Contributing](CONTRIBUTING.md)
- [Security](SECURITY.md)
- [Support](SUPPORT.md)

Engineering standards follow the [Nerrowake playbook](https://github.com/Nerrowake/playbook).
