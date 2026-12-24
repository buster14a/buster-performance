# Each loop's blocks together in B2's order (buster#6298), 2026-12-24

`buster-wf-opt`'s B2 numbered places in a reverse post-order that puts a loop's body behind everything after the loop. buster#6306 keeps the blocks of a loop
together for register allocation and leaves the code's layout as it was. Ryzen 7 9700X, every run under `exclusive.sh`.

## Result

- **Loops in a row take 2% to 4% fewer cycles.** 16 loops execute 15% fewer instructions and 99% fewer loads, 40 loops 29% and over 99%.
- **speedtest1, `radbin` and Lua's five scripts stay within 1%** in the median of three placements.
- **Compile time is within the gate:** 0.9957 to 1.0007 by corpus, 1.0025 at the slowest single placement.
- **The code's layout must not follow.** The first version laid the code out in the new order as well. Lua's `calls` then took 2.8% to 5.2% more cycles at every
  placement, with 10% more mispredicted branches: a loop that turns no time was jumped over where it used to fall through.
- **The container misled.** On its Intel CPU the loops in a row ran 2.0 to 2.3 times as fast without the spills.

User cycles over `main`'s, median of three placements (`tables-run.txt` has each placement, instructions, mispredictions and loads):

| | Layout changed too | **Allocation only (buster#6306)** |
| --- | ---: | ---: |
| speedtest1 | 0.999 | **1.002** |
| `radbin --rdi` | 1.000 | **0.995** |
| Lua `arithmetic` | 0.995 | **0.997** |
| Lua `calls` | 1.038 | **1.007** |
| Lua `closures` | 1.013 | **1.010** |
| Lua `strings` | 0.994 | **1.004** |
| Lua `tables` | 0.999 | **0.998** |
| 1 loop | 1.024 | **1.000** |
| 4 loops in a row | 0.987 | **0.995** |
| 16 loops in a row | 0.971 | **0.958** |
| 40 loops in a row | 0.984 | **0.977** |

## Method

- **Run time:** base `b1cd5177b`. The version that changes the layout is `7473570f2`, the other one a build that writes the same objects as buster#6306 at `251315b1a` (compared for `sqlite3.c` and Lua's
  `lvm.c`, `ldo.c`, `lgc.c` and `ltable.c`). `scripts/build.sh` compiles the programs and links them with 0, 32 and 48 bytes in front of the code. `scripts/hold3.sh` runs six arms, two copies
  of each build, in rotated order on CPU 2: a warm-up and 10 rounds. All arms print the same.
- **Noise:** two copies of one binary differ by up to 6% on `radbin`, 2% on Lua and 1% on speedtest1, more in two cells of the first version. A single cell within that says nothing.
- **`results/first/`** has the first version alone against `main` at 0 and 16 bytes, 12 rounds. It has `-O0` beside the loops, which take 0.96 to 1.06 of `main`'s cycles there, but 0.78 for one loop at 16 bytes.
- **Compile time:** `wf_bench --sweep` with `BUSTER_SWEEP_DRIVER=buster-wf-opt`, `e08cd309f` over `46b3f952b` (`sweep-final.txt`), and the first version, `2d6d73398` over `b1cd5177b` (`sweep-first-version.txt`).
- **`results/mispredictions.txt`** has `perf record -e branch-misses:u` of `calls.lua`, the first version against `main`: the places differ, in `luaD_precall` and `luaV_execute`, but the sample is too coarse to name one branch.
