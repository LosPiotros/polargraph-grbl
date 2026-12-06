# Flash and test checklist: grbl-polar-20261206

Source: `firmware\grbl-polar-20261206\grbl` (change list `CHANGES-20261206.md` next to it).
Old firmware to go back to: `%USERPROFILE%\grbl` (build 20221230). Keep it untouched.
Labels: [CNCjs] = type in the CNCjs console, [PC] = on this PC, [Hand] = at the machine.

## 1. Before (old firmware still on the Uno)

- [ ] [CNCjs] `$$` and check it matches `PROJECT_STATE.md` section 2. pi-helper has also saved it in `\\polargraph\gcode\backup\grbl-settings\`.
- [ ] [CNCjs] `$#` and write down G54 (now `322.500, 174.395`).
- [ ] [Hand] Park the pen exactly at home (machine 322.5, 174.4). The new firmware assumes home on its first start.
- [ ] [CNCjs] Close the port (Disconnect). Nothing may hold the serial port during the upload.

## 2. Flash (Arduino IDE on the PC)

- [ ] [Hand] Move the Uno's USB cable from the Pi to the PC. Leave the 12 V motor supply off.
- [ ] [PC] In `Documents\Arduino\libraries\`, rename the old `grbl` folder to `grbl-20221230.old` (outside the libraries folder is safer: move it to the Desktop). Only one `grbl` library may exist.
- [ ] [PC] Copy `firmware\grbl-polar-20261206\grbl` to `Documents\Arduino\libraries\grbl` (the folder must be named `grbl`, with `grbl.h` directly inside). Restart the IDE.
- [ ] [PC] File > Examples > grbl > grblUpload. Tools > Board > Arduino Uno; Tools > Port > the Uno's COM port.
- [ ] [PC] Verify (check mark). Expect about 30,312 bytes of 32,256 program storage. If it says more than 32,256, stop and send the message.
- [ ] [PC] Upload (arrow). Wait for "Done uploading".
- [ ] [Hand] Move the USB cable back to the Pi. Turn the 12 V supply on.

## 3. First checks (new firmware)

- [ ] [CNCjs] Connect. The start line should say `Grbl 0.9j` and, on the first start, the pen is taken as home. If it says `['$H'|'$X' to unlock]`, the pen must be at home: send `$H`.
- [ ] [CNCjs] `$I`: build `20261206`, `[RAM never used: N bytes]` (want 32 or more), serial counters all 0, `[Drawn: pen 0.000 m ...]`.
- [ ] [CNCjs] `$$`: same values as before, but `$5` and `$20`-`$27` are gone. Do NOT run `$RST=$`; it is not needed.
- [ ] [CNCjs] `$#`: G54 still `322.500, 174.395`.
- [ ] [CNCjs] `$H` with the pen at home: answers `[Home set]`, nothing moves.
- [ ] [CNCjs] `$L`: about `L:336.9 R:336.9 mm`. [Hand] Measure each belt with a tape from the top of its pulley to the gondola attachment point. More than 2 mm off: note it, `$28` or `$29` may need a fix.
- [ ] [CNCjs] Jog 20 mm right and back, 20 mm down and back. Directions must be right (X+ = right, Y+ = down).
- [ ] [CNCjs] Overrides buttons in the Grbl widget: they appear, and the feed % changes.
- [ ] [Phone] Type `G5` in CNCjs: an ntfy "Polargraph error" push arrives.
- [ ] [CNCjs] Disconnect and reconnect without moving: `[Position restored, not assumed home]`.

## 4. Calibration and first plot

- [ ] [Hand] Measure `$29` with a ruler: pulley-centre line down to the pen tip, pen at home. Write it down; note it if it is not 174.4 ± 1.
- [ ] [CNCjs] Run the Test square macro (100 mm square + one diagonal, from home). Measure 4 sides and both diagonals (diagonal should be 141.4 mm).
- [ ] Small A5 plot from the TSP tool, drawing kept in the middle, Follow the plotter on. Note the estimate and compare with `pi-plots` afterwards.
- [ ] [CNCjs] After the plot: `$I` serial counters still 0? If not, note which counter (noise = power, overrun = firmware, buffer full = sender).

## 5. Optional: try `$11` = 0.02 (faster corners)

- [ ] After a good plot, [CNCjs] `$11=0.02`, then plot the same file again.
- [ ] Compare time (`pi-plots`) and how sharp the dots/corners look.
- [ ] Better or same: keep it, and note it (the TSP tool's estimate and `PROJECT_STATE.md` follow). Worse: [CNCjs] `$11=0.010`.

## Going back to the old firmware

- Same steps as section 2 with `%USERPROFILE%\grbl` as the library. Pen at home first; the old firmware assumes home on every start and has no `$H`.
- Check `$$` and `$#` afterwards. Never `$RST=$` on the old firmware (its defaults are 157.5 steps/mm, `$3=3`, `$29=160`).
