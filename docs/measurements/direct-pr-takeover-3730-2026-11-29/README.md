# buster#3730 against main on the 9700X (2026-11-29)

[buster#3730](https://github.com/buster14a/buster/pull/3730) (step 3b's first half of
[buster#3703](https://github.com/buster14a/buster/issues/3703)) at `fa916a79b`, its merge of main `acb962e33`, against
that main. The harness and scripts are step 3's and step 3b's
([direct-front-3703-step3-2026-11-28](../direct-front-3703-step3-2026-11-28)): `direct_main.c` around each tree's
`c_direct.c`, znver5, the 9700X job's clang 23.1.4 (`scripts/mk.sh`); `scripts/par.sh r1 3 main head`, each run a
hold of the lock of its own, pinned to CPU 2.

- **Stage:** `sqlite3.c`'s front (preprocess) stage, user mode, 31 compiles a process, medians (`results/r1-stage-*`).
  Every run's object is the same (sha256 `61550269372a...`).
- **Small units:** a process a unit under `perf stat`: musl's 1,355 units, Lua's 35 units ten times, a one-function
  unit 1,000 times (`results/r1-small-*`).

| | main `acb962e33` (3 runs) | #3730 `fa916a79b` (3 runs) | change |
| --- | --- | --- | --- |
| sqlite3.c front, user cycles | 36.997 / 36.902 / 36.976 M | 34.181 / 34.158 / 34.173 M | -7.5% |
| sqlite3.c front, instructions | 122.83 M | 110.83 M | -9.8% |
| musl, user cycles; ms | 2,332 / 2,332 / 2,326 M; 761 / 753 / 752 | 1,741 / 1,741 / 1,743 M; 645 / 643 / 642 | -25%; -15% |
| Lua, user cycles; ms | 2,072 / 2,074 / 2,073 M; 545 / 546 / 545 | 1,770 / 1,767 / 1,768 M; 492 / 487 / 489 | -15%; -10% |
| one function, user cycles; ms | 367 / 365 / 366 M; 212 / 212 / 213 | 300 / 301 / 297 M; 196 / 196 / 194 | -18%; -8% |

Against #3703's step 3b gates (the front before #3715: 32.55 M on `sqlite3.c`; Lua 1,731 M and 474-476 ms): the front
is 1.6 M over and Lua 2% over in cycles, 3% in time; musl and the one-function unit are under theirs.
