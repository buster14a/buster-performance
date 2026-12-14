# Tier 1: #3895's unowned edge traffic and spills, priced on the 9700X (2026-12-01)

[buster#3895](https://github.com/buster14a/buster/issues/3895) lists seven Tier 1 sites of executed moves, stores and
reloads, carried over from #2553 and #3824. Its done-when asks, for each site, for its own issue, or a measurement on
the 9700X that removes it or shows it isn't worth removing. Base: main `33996a14`.

No compiler change is measured here. Lua's 33 units are compiled by main's `--tier1 -S`, edited at the sites, and
assembled by GNU `as`. Each site is then either:

- **amplified**: every instruction of it that the callgrind tags name is repeated in place, so it runs four times;
- **removed**: four removals, by hand.

Both kinds of variant run against main's code on the 9700X.

**Result:** no removal makes Lua measurably faster once layout is randomized:

- `match`'s entry, −6.8 M instructions;
- `luaV_finishset`'s swap, −3.9 M;
- `rehash`'s loop spills, −5.9 M;
- `OP_IDIVK`'s spill pair in `luaV_execute`, −7.0 M;
- all four together, −23.6 M.

Repeating a site's traffic four times costs at most about 0.4% of the script that runs it, except `rehash`'s: its
loop's stores saturate when quadrupled.

## 1. The sites on main (callgrind)

Method: `scripts/cloud/measure.sh` (#2553's), with #1189's `gap.c` and tags. The tags patch is #3872's record's,
without its experiment bits (`scripts/cloud/kinds-main-33996a14.patch`). The inputs are #2553's, and the flags are
`--tier1 -fno-asynchronous-unwind-tables`. Main's counts equal #3872's head's: speedtest1 2,214.65 M, Lua's five scripts
3,974.18 M.

| site | tags (M) | what it is |
| --- | --- | --- |
| `match` | e 7.47, h 3.41, t 2.18, u 0.99 | See below. |
| `luaV_execute` | u 11.79, e 3.83 | Handlers' spills (below); `e` is `OP_CALL`'s `mov %rbx,%rbp` into `startfunc` (2.41 M) and the entry's `mov %rsi,%rbp` (1.36 M). |
| `str_gsub` | e 0.23, h 1.61, t 1.61, U 0.57, u 1.95 | Register pressure: its loop carries about ten values, with the inlined `add_s` loop's, for six callee-saved registers. |
| `rehash` | u 2.36, S 2.36, L 1.18 | `numusearray`'s counting loop spills two outer values and reloads its bound each iteration, with five saved registers unused there (#3813). |
| `luaD_precall` | e 3.98 | One `mov %rsi,%rbx` a call: `func` crosses the C paths' calls and two rare ones on the Lua path. |
| `luaV_finishset` | e 2.60, h 1.30, x 2.60 | The loop's header phis `t` and `slot` follow the cold latch's registers (`tm`). The body before the header, which every call runs, has them the other way round, so the hot path swaps them through r11. |
| `codeAllEqualityTerms` (speedtest1) | S 75.7 K, of which #3761's 13.1 K | Spill stores. |

**`match`.** The entry block computes two jump tables' addresses, recipes hoisted out of the loop.

- Neither has a reader in its defining range; their reads are inside the loop.
- The first takes rbx at the entry and r12 in the loop. Every call moves it (`h`, 3.41 M).
- The second is computed into rbp, which `p` overwrites unread (3.41 M `lea`s, tagged `n`).
- The `e` moves are `s` and `p`, from rsi and rdx into callee-saved registers. They are needed: both live across calls.

**`luaV_execute`'s spills.** The largest pair is `OP_IDIVK`'s (`luaV_idiv` inlined), 3.49 M stores and 3.49 M reloads
of `ra`'s offset. It is evicted from r12 for the dividend, although r10 is never used in `luaV_execute`.

- The dividend lives across the division-by-zero path's call to `luaG_runerror`, so it may take only callee-saved
  registers.
- That call never returns (`l_noret`, `__attribute__((noreturn))`), but `ir_lower.c` doesn't end a path after a
  `noreturn` call. The checker knows such calls (`CHECK_INPUT_FUNCTION_NORETURN`) only for its warnings.
- Wrapping `lvm.c`'s statement-level calls of Lua's `l_noret` functions as `{ call; __builtin_unreachable(); }`
  (`cloud/noreturn/`) takes `luaV_execute` from 2,031.17 M to 2,024.69 M: u 11.79 → 8.37 M, S 25.48 → 22.05 M. That is
  this pair, and almost nothing else.
- The rest are handlers whose calls need more callee-saved registers than there are: they store `pc` or `ra` around
  the call. The largest single store, `startfunc`'s `cl` (6.37 M), rests in its slot by design (#2592's record).

## 2. Method

**Assembly.** main's `--tier1 -S`, assembled by GNU `as` (clang's assembler doesn't take the `{load}` prefixes), gives
main's instructions exactly in all 33 units. Only RIP-relative displacements differ: `as` resolves the local ones that
buster leaves as relocations. Lua linked from them passes the five scripts, and its callgrind counts per function equal
the tags' (`callgrind/assembly/`).

**Variants** (`assembly/*.diff`; callgrind confirms each adds or removes exactly the intended instructions):

| variant | edit | instructions |
| --- | --- | --- |
| `amp4` | the six Lua sites' tagged instructions ×4: `match` e h t u, `luaV_execute` u e, `str_gsub` all edge tags, `rehash` u S L, `luaD_precall` e, `luaV_finishset` h x | +148.3 M |
| `ampx`, `ampm`, `ampg`, `ampr` | `luaV_execute`, `match`, `str_gsub`, `rehash` alone ×4 | +46.9, +42.1, +17.9, +17.7 M |
| `amppf` | `luaD_precall` and `luaV_finishset` ×4 | +23.7 M |
| `ampp` | `luaD_precall` alone ×4 | +11.9 M |
| `ppnop` | `ampp`'s bytes as 3-byte NOPs: the same addresses, the moves not repeated | |
| `rmm` | `match`: the first table into r12 at the entry, the second table's `lea` and both moves gone | −6.8 M |
| `rmp` | `rmm`, with 13 bytes of NOPs at the end of `match`'s never-run error block, so its other code keeps base's addresses | −6.8 M |
| `rmf` | `luaV_finishset`: the header takes `t` and `slot` where the body has them; the cold latch swaps instead | −3.9 M |
| `rmr` | `rehash`: the loop's temporaries and bound in rbx, rbp, r12 and r11, saved and unused there | −5.9 M |
| `rmx` | `OP_IDIVK`: the dividend in r10; `ra`'s store and reload gone | −7.0 M |
| `rmxp` | `rmx`, with 24 bytes of NOPs after the handler's closing `jmp`, so every other handler keeps base's addresses | −7.0 M |
| `rmall` | `rmm`, `rmf`, `rmr` and `rmx` together | −23.6 M |
| `rmallp` | `rmp`, `rmf`, `rmr` and `rmxp` together | −23.6 M |

`amplify.py` checks that every repeated instruction is idempotent: a `mov` whose destination isn't among its sources.
A repeated reload adds no latency. So amplification prices the traffic's throughput, not a reload's place on a
dependency chain; the removals measure both.

**Runs** (`scripts/9700x/`, #3824's scripts for Lua alone):

- Each campaign links every revision in Lua's 33 link orders and checks each executable's five outputs against clang's.
- Each run is pinned to CPU 2 and counted by `perf stat`: cycles, instructions, L1 instruction-cache misses and branch
  misses. Revisions rotate within each cell; there are 5 rounds after a warm-up, and each hold of the lock is about two
  minutes.
- `analyze.c` takes 100 ln(variant / base) of each order's medians, with the orders as samples. `counters.py` does the
  same for the miss counters.
- Run to run within a cell, cycles vary by a median 0.52%.

The campaigns' layouts:

- **run1** (base, `amp4`, `rm` = `rmm` + `rmf`) and **sites** (one variant per site): functions aligned as buster
  emits them.
- **padded**, **idiv** and **idiv2**: in each order, every function is moved by 0 to 63 bytes of NOPs after its
  alignment, the same for every revision (`pad.py`; order 0 has none). A variant's shift of a whole function then lands
  at a random alignment across orders, not at one fixed offset. A shift inside a function keeps its distances, so its
  own controls (`rmp`, `rmxp`, `ppnop`) are still needed.

## 3. Results

Cycles, 100 ln(variant / base), mean over 33 orders with its 95% t interval. Bold where the interval excludes zero.

### run1: all six sites amplified, two removed (2,475 runs)

| | instructions | total | calls | tables | strings | arithmetic | closures |
| --- | --- | --- | --- | --- | --- | --- | --- |
| `amp4` | +3.24% | **+0.77 (+0.32..+1.22)** | **−0.91** | **+2.19** | +0.83 | **+0.64** | +0.42 |
| `rm` | −0.24% | −0.21 (−0.48..+0.06) | +0.01 | +0.17 | **−0.92 (−1.60..−0.23)** | −0.09 | −0.05 |

`calls` got faster with more instructions, so `amp4`'s per-script numbers are partly layout. `rm`'s `strings` gain
came with 14.8% (±14.2) fewer L1i misses there. `strings` is the only script with any (0.6 M a run). That count is
perf's generic `L1-icache-load-misses`, which #3894's record found swings ±10% between rounds on Zen 5, so it is
indicative only. That record uses `ic_cache_fill_l2` and `ic_tag_hit_miss.instruction_cache_miss`.

### sites: one variant per site (7,425 runs)

| | total | calls | tables | strings | arithmetic | closures |
| --- | --- | --- | --- | --- | --- | --- |
| `ampx` | +0.10 | −1.03 | +0.19 | +0.04 | +0.35 (−0.08..+0.79) | +0.38 |
| `ampm` | +0.15 | −0.01 | −0.04 | −0.09 (−1.24..+1.07) | +0.21 | +0.50 |
| `ampg` | +0.12 | +0.21 | +0.46 | **+0.30 (+0.02..+0.58)** | −0.09 | −0.21 |
| `ampr` | **+0.20** | −0.34 | **+1.68 (+1.28..+2.08)** | −0.11 | −0.06 | −0.20 |
| `amppf` | **−0.51** | **−4.15 (−4.75..−3.54), faster at 33/33** | +0.30 | **−1.10** | −0.04 | +0.53 |
| `rmm` | −0.09 | −0.47 | +0.01 | **−0.90 (−1.81..−0.00)** | +0.07 | +0.56 |
| `rmp` | −0.00 | −0.29 | +0.03 | −0.17 (−0.45..+0.11) | −0.02 | +0.22 |
| `rmf` | +0.02 | −0.27 | −0.03 | −0.59 | −0.13 | +0.72 (−0.49..+1.93) |

`rmm` repeats `rm`'s `strings` gain, but `rmp`, the same removal with `match`'s other code at base's addresses, doesn't.
The gain was the shift, not the two instructions.

### padded: per-function offsets randomized (7,425 runs)

| | total | calls | tables | strings | arithmetic | closures |
| --- | --- | --- | --- | --- | --- | --- |
| `ampx` | +0.16 | −0.44 | +0.25 | +0.01 | **+0.35 (+0.06..+0.65)** | +0.34 |
| `ampg` | −0.05 | −0.25 | +0.20 | **+0.38 (+0.07..+0.69)** | +0.09 | −0.57 |
| `ampr` | **+0.31** | −0.22 | **+1.82 (+1.40..+2.24)** | +0.30 | +0.02 | −0.38 |
| `amppf` | **−0.47** | **−3.77 (−4.51..−3.04), faster at 31/33** | +0.46 | −0.17 | −0.23 | −0.24 |
| `rmm` | +0.01 | −0.14 | +0.29 | +0.16 (−0.55..+0.86) | +0.14 | −0.33 |
| `rmp` | +0.05 | +0.23 | −0.11 | −0.07 (−0.31..+0.17) | +0.18 | +0.07 |
| `rmf` | +0.04 | +0.09 | +0.29 (−0.25..+0.82) | +0.14 | −0.07 | −0.18 (−0.78..+0.43) |
| `rmr` | −0.10 | −0.26 | −0.26 (−0.69..+0.16) | −0.02 | +0.04 | −0.09 |

Branch misses, and L1i misses by the generic event above, don't move outside their intervals in any of these
(`padded/counters.txt`).

### idiv and idiv2: `OP_IDIVK`, all removals, and `luaD_precall`'s control (4,125 and 3,300 runs), padded

| | instructions | total | calls | tables | strings | arithmetic | closures |
| --- | --- | --- | --- | --- | --- | --- | --- |
| `ampp` | +0.27% | **−0.51** | **−3.81 (−4.89..−2.72)** | −0.20 | +0.07 | −0.03 | −0.22 |
| `ppnop` | (NOPs) | **−0.55** | **−4.12 (−5.13..−3.12)** | **−0.57** | −0.01 | +0.10 | +0.02 |
| `rmx` (idiv) | −0.16% | +0.35 | **−0.93** | +0.34 | −0.33 | **+1.82 (+1.38..+2.26)** | **+0.57** |
| `rmx` (idiv2) | −0.16% | **+0.39** | **−0.60** | +0.93 | −0.13 | **+1.76 (+1.32..+2.20)** | +0.05 |
| `rmxp` | −0.16% | **+0.37** | −0.20 | **+0.49** | −0.03 | **+2.12 (+1.62..+2.61), slower at 32/33** | −0.15 |
| `rmall` | −0.53% | +0.25 (−0.18..+0.69) | −0.47 | −0.47 | −0.25 | **+1.73** | +0.61 |
| `rmallp` | −0.53% | +0.09 (−0.17..+0.36) | **−0.61** | +0.17 | **−0.47** | **+1.93** | −0.27 |

- **`luaD_precall`.** Its move ×4 and the same 9 bytes as NOPs make `calls` equally faster, so the moves cost nothing
  there. What moves `calls` by 4% is where `luaD_precall`'s code after its entry falls relative to its other code. It
  is the same with every function's start randomized.
- **`OP_IDIVK`'s spill pair.** Taking out its store and two reloads makes `arithmetic` 2% slower, at 32 of 33 orders.
  `rmxp` keeps every other handler at base's addresses, so the shift elsewhere doesn't explain it.
  `perf stat` on `arithmetic` (`idiv2/perf-stat-arithmetic.txt`, orders 0, 5 and 11, three runs each) puts it in the
  front end:
  - dispatch slots left empty by the front end (`de_no_dispatch_per_slot.no_ops_from_frontend`) rise from 34–42 M to
    44–59 M, about 2 M cycles at 8 slots a cycle, which is the cycles' rise;
  - back-end stalls rise less, and store-to-load conflicts and branch mispredictions don't move.

  Without the 24 bytes, the handler's branches (`je`, `je`, `ja`, `jge`, `jmp` within about 130 bytes) sit closer
  together.

## 4. Each site

- **`match`'s entry recipes, 14.0 M: not worth removing.**
  - 6.8 M of it is `s` and `p`'s moves into callee-saved registers, which their calls need.
  - Removing the rest that the entry wastes (6.8 M) gains nothing once layout is controlled: `rmp` −0.17 (−0.45..+0.11)
    and −0.07 (−0.31..+0.17); `rmm` padded +0.16 (−0.55..+0.86). The first campaign's −0.92% was the code's shift.
  - Its traffic ×4 costs `strings` nothing measurable (`ampm` −0.09).
- **`luaV_execute`'s edge reloads, 11.8 M, and `OP_CALL`'s path into `startfunc`, 2.4 M: not worth removing.**
  - ×4, these cost `arithmetic` +0.35% (+0.06..+0.65) and Lua +0.16% (−0.15..+0.47).
  - The largest spill pair, `OP_IDIVK`'s (7.0 M, from a `noreturn` call that doesn't end its path), is slower without
    it (above).
- **`str_gsub`, 6.0 M: not worth removing.** ×4 costs `strings` +0.38% (+0.07..+0.69) and +0.30% (+0.02..+0.58), so its
  traffic once is about 0.1% of `strings`.
- **`rehash`'s two spilled loop values, 5.90 M: not worth removing.**
  - Removed by hand (`rmr`): `tables` −0.26% (−0.69..+0.16). #3813's rule removed it too: `tables` −0.44% (−1.05..+0.17),
    for +15.2% `--tier1` compile instructions.
  - ×4 costs `tables` +1.8%: quadrupled, the loop stores eight values an iteration, which likely saturates its stores;
    at 1× it stores two, and their removal gains nothing measurable.
- **`luaD_precall`'s phi moves, 4.0 M: not worth removing.** It is one move a call, and ×4 costs nothing that NOPs of the
  same bytes don't. `luaD_precall`'s code position moves `calls` by 4%; that is a layout question, not this site's.
- **`luaV_finishset`'s swap through r11, 3.9 M: not worth removing.** Removed by hand (`rmf`): `tables` +0.29%
  (−0.25..+0.82), `closures` −0.18% (−0.78..+0.43).
- **`codeAllEqualityTerms`' 13.1 K spill stores (speedtest1): not worth removing.**
  - They are 0.0006% of speedtest1's instructions. Even at several cycles each, they are under 0.01% of its 712 M
    cycles.
  - The 9700X resolves speedtest1 to about ±0.25% over 32 paddings (#3872's record: se 0.12). That is 25 times the
    whole cost.
- **All four removals together** (`rmallp`, −23.6 M, −0.53% of Lua's instructions): Lua +0.09% (−0.17..+0.36). That is
  `arithmetic`'s +1.93% from `OP_IDIVK` against small gains elsewhere.

**Why:** at this size, a site's executed moves, stores and reloads cost Zen 5 less than where the code around them
falls:

- Zen 5 eliminates register moves at rename, and these stack stores and reloads ran alongside the work.
- Inserting or removing a few bytes inside a function moves Lua's scripts by 1–4% at every link order, even with
  every function's start randomized.
- Removing traffic can pack a handler's branches closer and starve the front end.

Any rule for these sites needs the 9700X, with a control that keeps the layout, before it counts as a gain.

Follow-ups: #3907 (the layout effects), #3910 (`noreturn` calls ending their path), and the layout method on #2039.

## Files

The inputs are #2553's: Lua 5.4.8 (MIT license, Copyright © 1994–2025 Lua.org, PUC-Rio) with its hash seed fixed, and
SQLite 3.53.2's amalgamation with `speedtest1.c`. `assembly/` and `cloud/noreturn/` hold buster's output for Lua's
sources and a few edited lines of `lvm.c`; Lua's license applies to that material.

- `callgrind/main/`: the tag counts on main (`*.tsv.gz`, #1189's `gap.c`), and `lua.dis.gz`, the binary they index.
- `callgrind/assembly/`: each variant's callgrind totals (`totals.txt`) and per-function counts (`functions.txt.gz`).
- `assembly/`:
  - `base-s.tar.xz`: main's `--tier1 -S` output for Lua's 33 units;
  - `*.diff`: each variant's edits to it.
- `cloud/noreturn/`: the `noreturn` experiment's `lvm.c` edit and its tag counts.
- `scripts/cloud/`:
  - `measure.sh`: the tag counts;
  - `kinds-main-33996a14.patch`: #1189's tags on main, from #3872's record's patch without its experiment bits, plus
    `BUSTER_TIER1_DUMP_USES` for the allocation dump;
  - `amplify.py`, `remove.py`, `edit_at.py`: the variants;
  - `pad.py`: the per-function offsets;
  - `fshow.py`: one function's code with its counts;
  - `split.py`: splits an allocation dump by function;
  - `counters.py`: the miss counters' table.
- `scripts/9700x/`: the campaign: `setup.sh`, `link.sh`, `time.sh`, `round.sh`, `chain.sh`, `analyze.c`, and run1's
  `common.sh`.
- `9700x/run1/`, `sites/`, `padded/`, `idiv/`, `idiv2/`: each campaign's `common.sh` (its workspace, revisions and
  holds), runs, checks, analyses (`analysis-REV.txt`, `counters.txt`) and checksums.
