# polargraph-grbl: flashed build 20221230

**Polargraph project:** [TSP art tool](https://github.com/LosPiotros/tsp-art-tool) · [grbl firmware](https://github.com/LosPiotros/polargraph-grbl) · [Raspberry Pi side](https://github.com/LosPiotros/polargraph-pi)

This branch is the grbl-polargraph 0.9j-polar build **running on the Uno now**, kept as the backup.
The new build and the full feature list are on [`main`](https://github.com/LosPiotros/polargraph-grbl/tree/main).

- Live `$$`: `$28=645`, `$29=174.4`, `$100/$101=80`, `$3=0`.
- This build's defaults are old (157.5 steps/mm, `$3=3`, `$29=160`): **never `$RST=$` without a `$$` backup**.
- It assumes the pen is at home after every reset or CNCjs connect.
