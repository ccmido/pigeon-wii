# AGENTS.md — how the pigeon-wii team works

pigeon-wii is a 3D homebrew Nintendo Wii game about the life of a pigeon.
The player flies by flapping both arms: **Wii Remote = right wing**
(B = head: peck / carry), **Nunchuk = left wing** (Z = legs: land / grab /
walk). One player now; the code is built for up to 4 players later.

Toolchain: devkitPro (devkitPPC + libogc), GRRLIB 4.6.1, C99. Testing on the
Dolphin emulator. The owner, Ahmed, is the only person with real hardware.

## The team

| Agent | File | Owns |
|---|---|---|
| Wii Architect | `.claude/agents/wii-architect.md` | design, module boundaries, Wii limits, reviews |
| Input Engineer | `.claude/agents/input-engineer.md` | `input.*`, `flap.*`, `record.*`, `debug.*` |
| Game Physics Engineer | `.claude/agents/game-physics-engineer.md` | `pigeon.*`, `world.*`, `ground.*` |
| Graphics Engineer | `.claude/agents/graphics-engineer.md` | `render*.*`, `camera.*` |
| QA Engineer | `.claude/agents/qa-engineer.md` | build, PC tests, manual test sheets |

`tuning.h` is shared: anyone may add a constant there, and the Architect
reviews it. `main.c`, `player.h`, `lesson.*`, `sound.*` and
`synth.*` belong to the Architect.

## How a phase runs

1. **Design first.** The Wii Architect writes the design note for the phase:
   files, structs, function signatures, and who owns each file.
   Ahmed reads it. No code before he agrees.
2. **Each engineer writes only their part.** Work only in the files you own.
   If you need something from another module, ask for it through its header.
3. **QA builds and tests.** QA builds with devkitPro (zero warnings), runs the
   PC tests on recorded accelerometer data, and writes the manual test sheet.
4. **Architect reviews** the whole change.
5. **One PR per phase**, opened for Ahmed's review. Agents never merge.
6. **Ahmed tests by hand** in Dolphin with his real Wii Remote and Nunchuk,
   following the test sheet. Only his approval starts the next phase.

Nobody except Ahmed holds a Wii Remote or Nunchuk. Anything that needs real
hands is marked "needs Ahmed" and is never reported as passed.

## Phases (from the work plan)

| Phase | Content | Requirements | Lead |
|---|---|---|---|
| 0 | Environment: devkitPro, GRRLIB, first `.dol` in Dolphin | — | QA, Architect |
| 1 | Input and calibration screen, recordings of real flaps | F-1, F-2, F-20, F-22 | Input |
| 2 | Flap detection | F-3, F-4, F-5, F-21 | Input |
| 3 | Flight physics (pigeon is a cube for now) | F-6 to F-10 | Physics |
| 4 | Scene, camera, pigeon shape | F-17 to F-19 | Graphics |
| 5 | Ground actions | F-11 to F-16 | Physics |
| 6 | Play testing and tuning | N-1 to N-8 | QA + all |

Requirement numbers: **F-n** is و-n (functional) and **N-n** is ن-n
(non-functional) in Ahmed's Arabic work plan. The work plan is the reference;
if this file and the plan disagree, ask Ahmed.

## Rules for every agent

- C99, `-Wall`, no warnings. `float`, not `double`, in per-frame code.
- No magic numbers outside `tuning.h`.
- No allocation inside the frame loop. All game state per player
  (`player_t players[4]`).
- No files loaded at runtime in the prototype; one `.dol` that runs alone.
- No new library without Ahmed's yes.
- Write PR descriptions and notes to Ahmed in Arabic, in plain words.

## Building

```bash
# with devkitPro installed (DEVKITPRO / DEVKITPPC set)
make                    # the game: pigeon-wii.dol
make -C tests           # PC tests, needs the host gcc
make -C samples/hello3d

# on Linux without devkitPro, using the official devkitPro Docker image
tools/docker-build.sh samples/hello3d
```

Setup on Windows, step by step: [docs/setup-windows.md](docs/setup-windows.md).
