# Game design (draft)

## Pillars

- Physics is the fun. Objects have weight, momentum, and fragility.
- Sound is both the threat and the tool. Noise gives you away, and it can also move guards where you want them.
- Readable in 30 seconds for players aged 10 and up.
- Short runs of 10 to 15 minutes.
- Funny failure, not punishing failure.

## Core loop

1. Enter a location.
2. Find valuables.
3. Grab, carry, and throw them while avoiding alarms and guards.
4. Reach the extraction zone before time runs out.
5. Bank the value, pick an upgrade, repeat.

## Signature mechanic: the echo

1. An object hits something hard enough to make noise. Loudness comes from impact strength and the object's material.
2. After a short delay, the sound rings out again from the point of impact, with a visible pulse showing its reach.
3. Guards inside the reach walk to that point, search briefly, then return to patrol. They investigate the location, not the player.

The delay is what makes it playable. It gives the player a moment to run after a mistake, or to get into position after a deliberate throw. "Echo Shift" is the act of shifting guards with an echo.

Starting values, all to be tuned in playtests:

| Value | Start |
|---|---|
| Echo delay | 1.5 s |
| Reach, quiet to loud | 4 m to 20 m |
| Guard search time | 4 s |
| Repeat-noise cooldown per object | 0.5 s |

Rules:

- The pulse must be readable without audio, so the game works for deaf and hard-of-hearing players.
- Carrying an object quietly is always possible. Noise comes from drops, throws, and collisions.
- Being caught costs value or time. It does not end the run on the first mistake.

## Camera

Third person, over the shoulder. The camera must keep the held object, the player, and nearby guards readable, including when a large object is carried.

## Scope cap for the prototype

- One game mode, single-player.
- One environment.
- About 5 valuable types, 2 hazard types, 1 pressure system.
- Playable build in about 6 weeks.

## Out of scope for now

- Multiplayer.
- Story and cinematics.
- Custom physics engine.

## Open questions

- Tone: cartoon comedy, stealth tension, or a mix?
- Do walls block or shorten an echo, or does reach ignore them at first?
- What exactly happens when a guard catches the player?
