# Tier 1: a call that never returns ends its path (#3910), 2026-12-01

[buster#3910](https://github.com/buster14a/buster/issues/3910), from #3895's record
([tier1-unowned-sites-3895-2026-12-01](../tier1-unowned-sites-3895-2026-12-01/README.md)): in the full pipeline a
call of a function declared `noreturn` didn't end its path, so a value read only after such a call was live across it
and could take only a callee-saved register or a slot (Lua's `luaV_idiv`, inlined into `OP_IDIVK`, kept its dividend
across `luaG_runerror`'s call). Base is main `88a5da41`; the head is branch `claude/great-pasteur-g61obj` (commit
`19c2f85b`, the change alone).

## 1. The change

The C producer marks each call row whose callee's function type is noreturn (GNU's attribute, which clang makes the
type's, or a library function clang makes so, such as `exit` and `abort`) or whose direct callee is declared so
(C11's `_Noreturn`, C23's `[[noreturn]]`), in a new optional column, `Tier0Function.call_noreturn`;
`analyzer_noreturn` doesn't count. `ir_lower` ends such a call's block in an `unreachable` (Tier 1's `ud2`), and the
entries after it start a block of their own, which keeps the call's stack but which no edge reaches. The typed stream
and Tier 0's code don't change.

What it changes in the code (`objects-*.sha256`'s sources, `--tier1 -fno-asynchronous-unwind-tables -S`):

| | base | head |
| --- | --- | --- |
| Lua's 33 units: `ud2` after a call | 0 | 320 (21 in `luaV_execute`) |
| Lua's 33 units: `.text` bytes | 295,052 | 289,410 (-5,642, -1.9%) |
| speedtest1-unity.c: `ud2` after a call | 0 | 2 (its `exit` calls) |
| speedtest1-unity.c: `.text` bytes | 1,545,651 | 1,545,610 (-41) |

SQLite's amalgamation declares no noreturn function; speedtest1's two are its own `exit` calls.

## 2. Callgrind (cloud, `callgrind/`)

`scripts/cloud/measure.sh`: speedtest1 (`--size 5`) and Lua's five scripts, each built by the revision's `--tier1
-fno-asynchronous-unwind-tables`, under callgrind; per function by `fnmap.py` (valgrind reads no symbols of these
executables: its `???:0xADDR` entries, each a called address, mapped by `nm` at the PIE's base 0x108000). All
instructions, the dynamic loader and libc's included:

| program | base | head | head - base |
| --- | --- | --- | --- |
| speedtest1 | 2,364.52 M | 2,364.52 M | +14 |
| Lua `calls` | 480.36 M | 480.36 M | -1,406 |
| Lua `tables` | 886.93 M | 886.98 M | +51,910 (+0.006%) |
| Lua `strings` | 982.05 M | 982.13 M | +80,828 (+0.008%) |
| Lua `arithmetic` | 881.43 M | 874.58 M | -6.85 M (-0.78%) |
| Lua `closures` | 1,225.25 M | 1,222.74 M | -2.50 M (-0.20%) |

By function (`compare.txt`): `arithmetic`'s change is all `luaV_execute` (-6.85 M), whose `OP_IDIVK` handler no longer
stores and reloads `ra`'s offset around `luaV_idiv`'s division (#3895 put that pair at 7.0 M); `closures`' is
`luaM_malloc_` (-1.60 M, -5.6%: its failure path calls `luaD_throw`) and `luaH_newkey` (-0.80 M); `luaV_execute` takes
+0.24 M in `strings` and +0.14 M in `tables`, from its other handlers' allocation. No function of speedtest1's own code
moves: its two `exit` calls are on paths the run never takes.

speedtest1's `--verify` hash and Lua's outputs match clang's (`callgrind/*/st.verify`, `lua.cmp.txt`).

## 3. Run time on the 9700X (`9700x/`)

Method: #3895's (`scripts/9700x/`, its padded campaign): each revision's objects from its `--tier1 -S`, every function
moved by 0 to 63 bytes of NOPs after its alignment by `pad.py` (the same offsets for both revisions in a layout; layout 0
none), assembled by GNU `as` in the cloud (`objects-*.sha256`); Lua linked in its 33 link orders, each with its own
padding, and speedtest1 alone in 32 paddings; every executable checked (Lua's five outputs against clang -O0's,
speedtest1's `--verify` hash: `9700x/checks.txt`, 130 ok). Each run pinned to CPU 2 and counted by `perf stat`; the
revisions alternate, rotated and reversed by layout and script (`round.sh`). `analyze.c` (#3895's) takes 100 ln(head /
base) of each layout's medians, the layouts as samples.

**Lua, 33 orders, 5 rounds (1,650 runs, none failed):**

| | cycles, mean (95% interval) | slower at |
| --- | --- | --- |
| total | +0.05 (-0.30..+0.39) | 19/33 |
| `calls` | -0.55 (-1.26..+0.17) | 11/33 |
| `tables` | -0.26 (-0.97..+0.46) | 14/33 |
| `strings` | +0.02 (-0.85..+0.88) | 15/33 |
| `arithmetic` | **+1.83 (+1.47..+2.19)** | 32/33 |
| `closures` | -0.49 (-1.27..+0.30) | 11/33 |

Instructions -0.20% at every order. Run to run within a cell, cycles vary by a median 0.71%.

`arithmetic`'s +1.83% is the effect #3895's record found removing `OP_IDIVK`'s spill pair by hand (`rmxp`: +2.12%,
slower at 32/33, every other handler at base's addresses), filed as #3907: the head's handler is that edit
(`ra`'s offset stays in r12, the dividend in rsi).

**`arithmetic`'s counters** (`9700x/perfstat/`, `perfstat.sh`: orders 0, 5 and 11, three runs each, alternated, one
hold), in millions:

| order | cycles, base / head | front-end-empty dispatch slots, base / head | op-cache misses, base / head |
| --- | --- | --- | --- |
| 0 | 157.8–158.5 / 159.2–161.8 | 40.4–44.2 / 45.9–55.1 | 24.0–30.0 / 16.0–17.1 |
| 5 | 152.8–153.4 / 159.6–163.4 | 25.2–28.1 / 50.0–60.1 | 24.8–31.1 / 16.7–18.6 |
| 11 | 158.8–162.7 / 160.0–161.1 | 38.1–67.5 / 45.0–52.8 | 28.3–32.8 / 20.9–24.1 |

The head misses the op cache less, yet its front end leaves more dispatch slots empty; ops from the x86 decoders stay
near 1 M either way. This is #3895's `rmxp` reading again, so the cause is where the handler's code falls, not the work.

**speedtest1, 32 paddings, 15 rounds (960 runs, none failed):** cycles -0.03 (-0.24..+0.17), slower at 14/32;
task-clock -0.08 (-0.27..+0.11); instructions the same at every padding. Run to run, cycles vary by a median 0.33%.

**A cold placement, tried and dropped** (`patches/cold-placement.patch`, on the head; `callgrind/cold/`): with blocks
that end in an `unreachable` put after a function's other chains and never taken as a conditional branch's
fall-through (`ir_optimize_layout.c`), `arithmetic` ran 6.98 M more instructions than base (+13.8 M against the head):
without a profile the layout heuristic then makes `OP_IDIVK`'s rare n == -1 arm the fall-through, so the common
division takes an extra `jmp`. Lua's code was 290,012 bytes. Which way a handler's arms fall is #3908's (a profile for
block layout) and #3907's question, so this campaign didn't time it.

## 4. Compile time on the 9700X (`9700x/compile/`)

`scripts/9700x/compile.sh` (#3824's): znver5 Release builds of base and head, built in the cloud with the container's
clang 23.1.6 (`BUSTER_TOOLCHAIN=path`, both alike), their `compiler.link` baked on the 9700X in the hold
(`compile/compilers.sha256`); `measure-compile` against base, `--tier1 --lanes 1`, pinned to CPU 2, one hold. Medians,
head / base:

| unit | instructions | user cycles | wall |
| --- | --- | --- | --- |
| speedtest1-unity.c (21 runs) | 7,058.3 / 7,057.6 M (+0.01%) | 3,080.0 / 3,072.1 M (+0.26%) | 574.62 / 573.04 ms |
| Lua's lvm.c (41 runs) | 290.9 / 290.3 M (+0.19%) | 106.5 / 106.1 M (+0.38%) | 24.05 / 24.01 ms |

The marking costs speedtest1-unity.c 0.6 M instructions; its cycles moved more than that, within the 20 M
build-to-build variation #3824's toggle build measured. lvm.c, whose 21 `luaV_execute` paths and others now end at
their calls, compiles 0.55 M more instructions (its blocks split at each such call).

## 5. Verdict

The change does what #3910 asks: no value is live across a call that never returns, and the fixtures show it. It runs
0.20% fewer instructions on Lua and makes Lua's code 1.9% smaller. Its run time is no better: Lua's total +0.05%
(-0.30..+0.39) and speedtest1's -0.03% (-0.24..+0.17) are noise, and `arithmetic` is 1.83% slower. That slowdown is
#3895's `rmxp` reproduced, `OP_IDIVK`'s handler without its spill pair, a front-end placement effect (#3907): the
counters show more empty dispatch slots with fewer op-cache misses. The rule's compile cost is within the build's
variation.

## Files

- `callgrind/base`, `callgrind/head`: each program's counts by function (`*.byfn.txt.gz`), speedtest1's hash and Lua's
  output checks; `compare.txt`: the totals and the functions that moved by 1,000 instructions or more.
- `objects-*.sha256`: each revision's objects, built by `scripts/cloud/objects.sh` (Lua's 33 units in each of 33
  orders' padding, speedtest1 in each of 32 paddings).
- `scripts/cloud/`: `measure.sh` (callgrind), `fnmap.py` and `compare.sh` (by function), `objects.sh` (the 9700X's
  objects) and `pad.py` (#3895's, unchanged).
- `scripts/9700x/`: the campaign (`setup.sh`, `link.sh`, `time.sh`, `round.sh`, `chain.sh`, `analyze.c` from #3895's
  record, `compile.sh` from #3824's).
- `9700x/`: the campaign's outputs (`analysis.txt`: both programs; `runs/runs.txt.gz`: every run; `checks.txt`,
  `executables.sha256`, `addresses.txt`), `perfstat/` (the counters) and `compile/` (`measure-compile`'s reports).
- `callgrind/cold/`, `patches/cold-placement.patch`, `objects-cold.sha256`, `scripts/9700x/cold.sh` (not run): the
  dropped cold placement.

The inputs are #2553's: Lua 5.4.8 (MIT license, Copyright © 1994–2025 Lua.org, PUC-Rio) with its hash seed fixed, and
SQLite 3.53.2's amalgamation with `speedtest1.c`; nothing of them is copied here.
