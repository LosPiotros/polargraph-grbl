# polargraph-grbl

**Polargraph project:** [TSP art tool](https://github.com/LosPiotros/tsp-art-tool) · **grbl firmware** · [Raspberry Pi side](https://github.com/LosPiotros/polargraph-pi)

grbl 0.9j for a hanging V-plotter: Arduino Uno + CNC Shield v3, TMC2209 at 1/16, streamed by CNCjs on a Raspberry Pi.

| Branch | Build | State |
|---|---|---|
| `main` | **20261206** | new, **not flashed yet** |
| `flashed-build` (tag `flashed-20221230`) | 20221230 | running on the Uno now |

30,558 / 32,256 B flash · 1,392 B static RAM · [all 34 changes with reasons](CHANGES-20261206.md) · [diff](changes-20261206.diff) · [flash checklist](FLASH-CHECKLIST.md)

## Differences from stock grbl 0.9j

**Motion**
- X/Y → two belt lengths in firmware, with pulley wrap and gondola offset; lines split into 2 mm pieces so they stay straight.
- Speed and acceleration limited per motor.
- Drawing area X 60 mm from each pulley, Y 80–500, minus a belt-tension zone (slack or overloaded belt) → `error:33`.
- Feed override 10–200 % from the CNCjs Overrides buttons; back to 100 % on Stop.

**Position that survives**
- Belt lengths saved in EEPROM after ~1 s idle; restored after reset or power-off.
- Reset or power cut mid-move, or any damaged saved data → ALARM until the pen is parked and `$H` is sent.
- After a real power-off: a warning that the drivers may have shifted up to 2 mm.
- EEPROM writes read back; a worn cell switches the restore off.

**Settings that can't go wrong quietly**
- Defaults = this machine (80 steps/mm, `$3=0`, `$28=645`, `$29=174.4`).
- Extra settings check byte (stock checksum only checks the last byte) + range check at start-up → ALARM, never silent.
- Out-of-range `$` values refused when stored; changing geometry asks for `$H`.
- Damaged settings keep G54; `$RST=#`/`*` set G54 to home, not 0.

**Serial and robustness**
- Damaged or lost bytes → that line is refused, not drawn wrong; counters in `$I`.
- Over-long lines get one error; start-up lines can't move; stray `@` and the unwired pins are ignored.
- Planner 14 blocks (from 18) for more stack headroom; RAM high-water mark in `$I`.

**Kept for later:** servo output for a pen lift (S = 0–180°, moves in small steps; silent until the first `M3`/`M5`).

**Removed:** arcs (G2/G3), probing (G38), limit switches (`$5`, `$20`–`$27`). One line in `config.h` restores each.

## Commands

| | |
|---|---|
| `$H` | Pen is at home now: sets the position, clears the alarm, never moves |
| `$X` | Unlock without changing the position |
| `$L` | Belt lengths (336.9 mm each at home) |
| `$I` | Build, serial counters, unused RAM, pen odometer |
| `$P` | New pen: reset the pen odometer |

## Flash

Back up `$$` and `$#`, then follow [FLASH-CHECKLIST.md](FLASH-CHECKLIST.md). Arduino IDE: copy `grbl` into `libraries`, open *Examples › grbl › grblUpload*, board Arduino Uno, upload. Never enable `$22` (no limit switches).
