# polargraph-grbl

grbl-polargraph 0.9j-polar for a DIY polargraph: Arduino Uno + CNC Shield v3, TMC2209 drivers at 1/16 microstepping.

- `master`: the build flashed on the Uno now (build 20221230). Copied from the local backup folder, which stays untouched.
- `build-20261206`: the new build, **not flashed yet**. See `CHANGES-20261206.md` and `FLASH-CHECKLIST.md` there before flashing.

Build/flash: open `grbl/examples/grblUpload/grblUpload.ino` in the Arduino IDE with the `grbl` folder installed as a library.

Machine notes: never `$RST=$` without a `$$` backup; never enable `$22` (no limit switches).
