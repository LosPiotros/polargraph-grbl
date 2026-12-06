# polargraph-grbl

**Polargraph project:** [TSP art tool](https://github.com/LosPiotros/tsp-art-tool) · **grbl firmware** · [Raspberry Pi side](https://github.com/LosPiotros/polargraph-pi)

grbl-polargraph 0.9j-polar for a hanging V-plotter: Arduino Uno + CNC Shield v3, TMC2209 drivers at 1/16 microstepping, driven by CNCjs on a Raspberry Pi.

| Branch / tag | Build | State |
|---|---|---|
| `main` | **20261206** | new build, tested in an AVR simulator, **not flashed yet** |
| `flashed-build` · tag `flashed-20221230` | 20221230 | the build running on the Uno now |

Flash: 30,312 of 32,256 bytes · static RAM: 1,556 bytes. Full change list with reasons: [CHANGES-20261206.md](CHANGES-20261206.md) · code diff: [changes-20261206.diff](changes-20261206.diff).

## What it does

**Polar motion**
- Converts X/Y G-code to two belt lengths in firmware, with pulley wrap and gondola offset; lines are split into 2 mm pieces so they stay straight.
- Limits speed and acceleration per motor, so neither motor is overdriven.
- Drawing area: X 60 mm from each pulley (follows `$28`), Y 80–500 mm, minus a **belt-tension zone** where one belt would go slack or carry too much (error:33). Turn off with `POLAR_TENSION_CHECK 0`.

**Safety**
- Defaults match the machine, so `$RST=$` or a wiped EEPROM gives the right `$$` (80 steps/mm, `$3=0`, `$29=174.4`).
- Refuses `$28`, `$29`, `$100`, `$101` values that would break the maths, and asks for a re-home after changing them.
- **Position saved across resets and power-off.** After a reset or power cut mid-move, the Uno starts locked in ALARM until `$H` or `$X`.
- **Serial check:** a damaged or lost byte makes grbl refuse that line instead of drawing it wrong; counters in `$I`.
- A line over 79 characters gets one `error: Line overflow`, and none of it runs.
- Start-up lines (`$N0`/`$N1`) can't contain moves.
- Ignores stray `@` (door) bytes and the unwired Abort/Hold/Resume pins, so motor noise can't pause or reset a plot.
- Warns once if free RAM falls under 32 bytes.

**From CNCjs**
- Feed override 10–200 % (the Overrides buttons in the Grbl widget).
- `$H` button = "pen is at home now" (no movement).

**Pen**
- Pen odometer: metres drawn per pen and in total, saved in EEPROM.
- Servo support for a future pen lift: S = 0–180°, moves in small steps so the gondola doesn't swing. No signal until the first `M3`/`M5`.

**Removed to save flash:** G2/G3 arcs, G38 probing, limit switches (`$5`, `$20`–`$27`). One line in `config.h` brings each back.

## Commands

| Command | Does |
|---|---|
| `$H` | Pen is at home now: sets the position, clears the alarm, never moves |
| `$X` | Unlock without changing the position |
| `$L` | Belt lengths, e.g. `[Belts L:469.125 R:356.975 mm]` (336.9 mm each at home) |
| `$I` | Build info, serial error counters, unused RAM, pen odometer |
| `$P` | New pen: resets the pen odometer |

## Flashing

1. Back up the current settings: send `$$` in CNCjs and save the output.
2. Follow [FLASH-CHECKLIST.md](FLASH-CHECKLIST.md) step by step.
3. Arduino IDE: copy the `grbl` folder into your Arduino `libraries` folder, open *File › Examples › grbl › grblUpload*, select Arduino Uno and upload.

Never enable `$22` (there are no limit switches).
