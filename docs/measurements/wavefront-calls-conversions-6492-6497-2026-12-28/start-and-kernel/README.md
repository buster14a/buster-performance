# The slice of buster#6712: what was left over the gate, and why

2026-12-29. The types of a direct call's arguments left the pull request for the next one. Two sweeps of the slice, both drivers, five corpora:

| Directory | Head over base | Result |
| --- | --- | --- |
| `../sweep-slice-cc`, `../sweep-slice-opt` | d4e9d17da over adc22f98f | over the gate in one cell of `buster-cc` (1.0113, shell p2112) and four of `buster-opt` (musl1336 up to 1.0125, shell 1.0103) |
| `../sweep-slice2-cc`, `../sweep-slice2-opt` | b183d75e8 over 372d01a13 | over the gate only on musl1336: 1.0122 (p2640) with `buster-cc`, 1.0176 (p0) and 1.0112 (p2112) with `buster-opt`. The other four corpora are at 1.0094 at most |

`musl1336` with `buster-cc` read 1.0058 to 1.0122 in every placement, on average 1.0085. `wf_bench` compiles its 1,336 files in one process, 80,000
cycles a file. `musl1.sh` counts the instructions of that run under Pin: +0.67% over `main`, more than half of it in `wf_place_pragmas_cold`. Any pragma
token sent the tile through that walk, and 13 files have `#pragma STDC FENV_ACCESS`. Without that: +0.30%.

A process for each file (`k.sh`, `perf stat`, user and kernel apart, eight placements) shows nothing of it: `python3 ks.py kcc.txt 167` gives +0.22% of
user cycles and -0.06% in the kernel for `buster-cc`, and `python3 ks.py kopt.txt` +0.01% and -0.01% for `buster-opt`, whose placement p0 is slower by
1.8% in user time and p1056 and p3168 faster by 1.1%. `tail` in `kcc.txt` is the head with the engine's fields where `main` has them.

Against clang 23.1.4, both drivers: `initconv.py` 24,960 initializers, no difference; `enumconv.py` 832 conversions with enums, 39 pointers to an enum's
integer type of the other sign accepted; `aiconv.py` 1,575 uses of an `always_inline` function's name, none refused that clang accepts.
`chg.py` splits cycle samples by function for functions whose code differs. The scripts take `S`, a scratch directory with the drivers.
