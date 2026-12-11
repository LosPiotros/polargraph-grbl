# Flash and test checklist: grbl-polar-20261206

Source: `repos\polargraph-grbl\grbl` (branch `main`; change list [`CHANGES-20261206.md`](CHANGES-20261206.md) next to this file).
Old firmware to go back to: `%USERPROFILE%\grbl` (build 20221230). Keep it untouched.
Labels: [CNCjs] = type in the CNCjs console, [PC] = on this PC, [Hand] = at the machine.

## 1. Before (old firmware still on the Uno)

- [ ] [CNCjs] `$$` and check it matches `PROJECT_STATE.md` section 2. pi-helper has also saved it in `\\polargraph\gcode\backup\grbl-settings\`.
- [ ] [CNCjs] `$#` and write down G54 (now `322.500, 174.395`).
- [ ] [CNCjs] `$N` and write down both startup lines. The new build skips (with an error) any startup line that contains X, Y, Z, G28 or G30. If one does, check it before flashing.
- [ ] [Hand] Park the pen exactly at home (machine 322.5, 174.4). The new firmware assumes home on its first start.
- [ ] [CNCjs] Close the port (Disconnect). Nothing may hold the serial port during the upload.

## 2. Flash (Arduino IDE on the PC)

- [ ] [Hand] Move the Uno's USB cable from the Pi to the PC. Leave the 12 V motor supply off.
- [ ] [PC] Keep a `.hex` of the old build first: with the old `grbl` library still in place, open grblUpload, Sketch > Export compiled binary, and keep the `.hex` from the sketch folder as `grbl-20221230.hex`.
- [ ] [PC] Move the old `Documents\Arduino\libraries\grbl` folder OUT of the libraries folder (for example to the Desktop as `grbl-20221230.old`). A second folder with `grbl.h` inside, even renamed, can make the IDE build the wrong one.
- [ ] [PC] COPY (never move) `repos\polargraph-grbl\grbl` to `Documents\Arduino\libraries\grbl` (the folder must be named `grbl`, with `grbl.h` directly inside). Restart the IDE.
- [ ] [PC] File > Examples > grbl > grblUpload. Tools > Board > Arduino Uno; Tools > Port > the Uno's COM port.
- [ ] [PC] Verify (check mark). Expect about 30,600 bytes of 32,256 program storage and "Global variables use about 1,390 bytes". The IDE's "Low memory available" warning is expected. If program storage is more than 32,256, stop and send the message.
- [ ] [PC] Sketch > Export compiled binary, and keep that `.hex` as `grbl-20261206.hex` next to the old one.
- [ ] [PC] Upload (arrow). Wait for "Done uploading".
- [ ] [Hand] Move the USB cable back to the Pi.

## 3. First checks (new firmware)

- [ ] [Hand] Turn the 12 V supply on. Check the pen is still exactly on the home mark (re-park it if the gondola slipped while the motors were off).
- [ ] [CNCjs] Connect. The start line should say `Grbl 0.9j`, then `[Position restored after power-off: up to 2 mm off. Exact: park at home, $H]` (the first start ran on the PC, and moving the cable is a power-off). (`[Position lost ...]` + ALARM instead is also fine: those EEPROM bytes were not blank.) Then send `$H` with the pen at home: answers `[Home set]`, nothing moves. If it says `[Settings look wrong ...]`, stop and note it.
- [ ] [CNCjs] `$I`: build `20261206`, `[RAM never used: N bytes]`, serial counters all 0, `[Drawn: pen 0.000 m ...]`.
- [ ] [CNCjs] `$$`: same values as before, but `$5` and `$20`-`$27` are gone. Do NOT run `$RST=$`; it is not needed.
- [ ] [CNCjs] `$#`: G54 still `322.500, 174.395`.
- [ ] [CNCjs] `$L`: about `L:336.9 R:336.9 mm`. [Hand] Measure each belt with a tape from the top of its pulley to the gondola attachment point. More than 2 mm off: note it, `$28` or `$29` may need a fix.
- [ ] [CNCjs] Jog 20 mm right and back, 20 mm down and back. Directions must be right (X+ = right, Y+ = down).
- [ ] [CNCjs] Overrides buttons in the Grbl widget: they appear. Set feed to 90% (−10%) and check the % changes. (Above 100% barely changes anything at F1200: speed is capped by `$110/$111`.) Press Stop: the feed goes back to 100%.
- [ ] [Phone] Type `G5` in CNCjs: an ntfy "Polargraph error" push arrives.
- [ ] [CNCjs] Wait 2 s after the last jog, then Disconnect and reconnect without moving: `[Position restored, not assumed home]`. (Reconnecting sooner correctly gives the "Position lost" ALARM: the position is saved only after about 1 s idle.)
- [ ] [Hand] Connect test: pen on paper at home, Disconnect and Connect CNCjs 10 times. No new marks may appear. If you have a multimeter: Uno pin D8 (stepper enable) to GND should stay near 0 V during each reset; if it goes to 5 V the motors let go during resets (fix: 10 kΩ from D8 to GND).
- [ ] [Hand] Power-off test: pen on paper, jog to X10 Y10 (work), make a small tick (G1 2 mm down and back), wait 2 s. Turn 12 V and USB off, then on. Connect: the "after power-off" message. `G0 X10 Y10`, lower onto the tick: note how far off it is. Then `G0 X0 Y0` and check the pen is on the home mark. More than 1 mm off: note it.

## 4. Calibration and first plot

- [ ] [Hand] Measure `$29` with a ruler: pulley-centre line down to the pen tip, pen at home. Write it down; note it if it is not 174.4 ± 1.
- [ ] [CNCjs] Run the Test square macro (100 mm square + one diagonal, from home). Measure 4 sides and both diagonals (diagonal should be 141.4 mm).
- [ ] Small A5 plot from the TSP tool, drawing kept in the middle, Follow the plotter on. The TSP tool does not know the new belt-tension area yet: keep drawings away from the lower side corners and above machine Y 95 in the middle (refused moves show `error:33`). Note the estimate and compare with `pi-plots` afterwards.
- [ ] [CNCjs] After the plot: `$I`. RAM never used should be about 200 bytes or more (static estimate ~265; under 64 is thin); note the number. Serial counters still 0? If not, note which counter (noise = power, overrun = firmware, buffer full = sender).

## 5. Optional tuning (one at a time, after a good plot)

- [ ] `$11` = 0.02 (faster corners): [CNCjs] `$11=0.02`, plot the same file again, compare time (`pi-plots`) and how sharp the dots/corners look. Worse: `$11=0.010`.
- [ ] Acceleration: [CNCjs] `$120=200` and `$121=200`, plot the same file again. Compare time and look for wobble or doubled lines, mostly near the edges. Worse: `$120=100` and `$121=100`.
- [ ] Better or same: keep it, and note it (the TSP tool's estimate and `PROJECT_STATE.md` follow).

## If something goes wrong

- `[Serial error: line refused]`: CNCjs pauses (error:2) and that one line is skipped; the pen may draw a short straight line over the gap. Resume, or Stop if the drawing matters. Then check the `$I` serial counters.
- A job that sits near 100% and never finishes (a lost line end joined two lines): press Stop.
- `[Settings look wrong ...]`: send `$$` and compare with `PROJECT_STATE.md` section 2. Fix any wrong value, then `$1=255` (stores the settings again with a fresh check) and `$X`. If you changed `$28/$29/$100/$101`: park at home, `$H`.
- `[EEPROM worn ...]`: park at home and `$H`; that tests the EEPROM again. If the message comes back, the position cannot be saved: `$H` after every start, and note it.
- A `$` value out of range (for example `$28=3000`, `$100=20`, `$120=0`) is refused with an error; nothing is stored.
- Avoid `$RST=#` and `$RST=*`. On the new build they set G54 back to home (`$28`/2, `$29`) but erase G28/G30 and the startup lines; on the OLD build they set G54 to 0 (it must be `322.5, 174.4`). `$RST=$` on the new build asks for `$H`.

## Going back to the old firmware

- Pen at home first; the old firmware assumes home on every start and has no `$H`.
- Same steps as section 2, with a COPY of `%USERPROFILE%\grbl` as the library (move the new one out of `libraries\` first), or upload `grbl-20221230.hex`. That `.hex` is also on GitHub: Releases › flashed-20221230 (built from the same source).
- Check `$$` and `$#` afterwards. Never `$RST=$` on the old firmware (its defaults are 157.5 steps/mm, `$3=3`, `$29=160`).
- If 20261206 is flashed again later: it restores the position it saved before going back, which is old. Park at home and send `$H` straight after the first connect. If any setting was changed on the old build, it also says `[Settings look wrong ...]`: check `$$`, then `$1=255` and `$X`.
