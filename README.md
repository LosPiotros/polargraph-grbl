# polargraph-grbl

**Polargraph project:** [TSP art tool](https://github.com/LosPiotros/tsp-art-tool) · **grbl firmware** (this repo) · [Raspberry Pi side](https://github.com/LosPiotros/polargraph-pi)

grbl 0.9j for a hanging V-plotter: Arduino Uno + CNC Shield v3, TMC2209 drivers at 1/16, streamed by CNCjs on a Raspberry Pi.
It turns the drawing's X/Y into two belt lengths, keeps the pen inside the safe area, and remembers where the pen is.

| Branch | Build | State |
|---|---|---|
| `main` | **20261206** | new, **not flashed yet** · [all 34 changes with reasons](docs/CHANGES-20261206.md) · [every line changed](https://github.com/LosPiotros/polargraph-grbl/compare/flashed-20221230...main) |
| `flashed-build` (tag `flashed-20221230`) | 20221230 | **running on the Uno now** · ready-to-flash `.hex` in [Releases](https://github.com/LosPiotros/polargraph-grbl/releases/tag/flashed-20221230) |

Size of `main`, as the Arduino IDE builds it: **30,560 / 32,256 B flash · 1,393 B static RAM**. GitHub builds it on every push and stops if it no longer fits.

## The machine and its drawing area

<p align="center"><img src="docs/img/drawing-area.svg" alt="The two motors at the top, 645 mm apart; the pen hangs at home 174.4 mm below them. The drawing area is a rectangle from 60 mm in from each pulley, machine Y 80 to 500 mm. A thin strip along the top is refused because the belts are too flat, and the lower side corners are refused because the far belt goes slack. Moves there get error:33." width="100%"></p>

Every move is checked before it runs. A point outside the green area gets **`error:33`** and nothing moves.
This picture is drawn from the firmware's own values and formula by [`tools/make_area_svg.py`](tools/make_area_svg.py).

## Where the pen is, after any restart

<p align="center"><img src="docs/img/position-at-start.svg" alt="When the Uno starts: if the pen was standing still, the position is restored and it is ready. After a real power-off it is restored to within 2 mm. If it stopped while moving, or the saved data is damaged, it says Position lost and stays in ALARM until the pen is parked at home and $H is sent." width="100%"></p>

The belt lengths are saved about 1 s after the pen stops. Stock grbl assumes "the pen is at home" after every reset; this build knows better, and **locks rather than guesses**.

## What's different from stock grbl 0.9j

- ✏️ **Motion**: X/Y become two belt lengths in the firmware, with pulley wrap and gondola offset; lines split into 2 mm pieces so they stay straight. Speed and acceleration limited per motor. Feed override 10–200 % from the CNCjs Overrides buttons, back to 100 % on Stop.
- 🧭 **Position that survives**: Belt lengths saved in EEPROM, restored after a reset or power-off. Reset or power cut mid-move, or damaged saved data: ALARM until the pen is parked and `$H` is sent. EEPROM writes are read back; a worn cell switches the restore off.
- 🛡️ **Settings that can't go wrong quietly**: Defaults are this machine (80 steps/mm, `$3=0`, `$28=645`, `$29=174.4`). An extra settings check byte (stock checks only the last byte) and a range check at start-up: ALARM, never silent. Out-of-range `$` values are refused; changing geometry asks for `$H`. Damaged settings keep G54; `$RST=#`/`*` set G54 to home, not 0.
- 📡 **Serial and robustness**: Damaged or lost bytes: that line is refused, not drawn wrong (counters in `$I`). Over-long lines get one error; start-up lines can't move; stray `@` and the unwired pins are ignored. Planner 14 blocks (from 18) for more stack; RAM high-water mark in `$I`.
- 🧷 **Kept for later**: Servo output for a pen lift (S = 0–180°, moves in small steps; silent until the first `M3`/`M5`).
- ✂️ **Removed**: Arcs (G2/G3), probing (G38), limit switches (`$5`, `$20`–`$27`). One line in `config.h` restores each.

## Commands

| Command | What it does |
|---|---|
| `$H` | The pen is at home now: sets the position, clears the alarm, **never moves** |
| `$X` | Unlock without changing the position |
| `$L` | Belt lengths (336.9 mm each at home): measure with a tape to check `$28`/`$29` |
| `$I` | Build, serial error counters, RAM never used, pen odometer |
| `$P` | New pen: reset the pen odometer |

## Messages and what to do

Messages the firmware adds to stock grbl, word for word:

| Message | Means | Do |
|---|---|---|
| `[Position restored, not assumed home]` | Reset with the pen standing still: the saved position is exact | nothing |
| `[Position restored after power-off: up to 2 mm off. Exact: park at home, $H]` | Real power-off: each motor may have jumped up to 2 steps | fine for most plots; for an exact start, park at home and `$H` |
| `[Position lost (reset or power-off while moving): park at home, send $H]` + **ALARM** | It stopped mid-move, or the saved data is damaged | park the pen at home, `$H` |
| `['$H'\|'$X' to unlock]` | Locked (ALARM): refuses every move | `$H` with the pen at home, or `$X` if you are sure of the position |
| `[Home set]` | Answer to `$H` | ready |
| `error:33` | The move would leave the drawing area (see the picture) | move the drawing; nothing was drawn |
| `[Serial error: line refused]` | A line arrived damaged; it was skipped, CNCjs pauses (error:2) | Resume, or Stop if the drawing matters; then check the `$I` counters |
| `[Geometry changed: park at home, send $H]` | `$28`, `$29`, `$100` or `$101` changed | park at home, `$H` |
| `[Settings look wrong: compare $$ with your notes, fix, then $1=255 and $X]` + **ALARM** | The settings check failed at start-up | compare `$$` with your notes, fix, then `$1=255` and `$X` |
| `[EEPROM worn: position not saved. Park at home, send $H]` + **ALARM** | The position can't be saved any more | `$H` after every start (`$H` also tests the EEPROM again) |
| `[EEPROM worn: position restore is off until a $H save works]` | A save did not stick | park at home, `$H` |
| `[Pen distance reset]` | Answer to `$P` | — |
| `[Warning: RAM almost full. Please send $I to author]` | Less than 32 bytes of RAM were ever free | send the `$I` output |

More in [If something goes wrong](docs/FLASH-CHECKLIST.md#if-something-goes-wrong).

## Flash

1. Back up `$$` and `$#`.
2. Follow **[the flash checklist](docs/FLASH-CHECKLIST.md)**: Arduino IDE, copy `grbl` into `libraries`, open *Examples › grbl › grblUpload*, board Arduino Uno, upload.
3. Never enable `$22` (there are no limit switches).

To go back: the build running now is in [Releases](https://github.com/LosPiotros/polargraph-grbl/releases/tag/flashed-20221230) as a `.hex`, and on the `flashed-build` branch.

## What's where

```
polargraph-grbl/
├── grbl/                          the firmware (an Arduino library: keep the folder name "grbl")
│   └── examples/grblUpload/       the sketch you open and upload
├── docs/
│   ├── CHANGES-20261206.md        all 34 changes, with the reason for each
│   ├── FLASH-CHECKLIST.md         flash, test and calibrate, step by step
│   └── img/                       the pictures in this README
├── tools/
│   ├── check_engine_values.py     firmware and TSP art tool describe the same machine?
│   └── make_area_svg.py           redraws the drawing-area picture
└── .github/workflows/build.yml    on every push: build for the Uno, size limits, the engine check
```

## Checks on every push

- **Build:** compiled for the Arduino Uno exactly as the IDE does; it fails above 32,256 B flash or 1,450 B static RAM (the rest of the Uno's 2,048 B is the stack).
- **Same machine as the TSP art tool:** `$28`, `$29`, the drawing area, acceleration and junction deviation must match the engine, and its plot speed must stay at or under `$110`/`$111`. Run it yourself with `python tools/check_engine_values.py`.

## License

grbl is free software under the [GNU General Public License v3](LICENSE); so is this fork.
