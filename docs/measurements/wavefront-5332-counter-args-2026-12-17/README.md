# Wavefront #5332: `__COUNTER__` in macro arguments, main vs head

[buster14a/buster#5342](https://github.com/buster14a/buster/pull/5342) (part of
[#5332](https://github.com/buster14a/buster/issues/5332)). Ryzen 7 9700X (`benchpress`), 2026-12-17, every build and run
under `exclusive.sh`, one grant each. Compiler: the 9700X job's clang 23.1.4 (`7a941dfb`).

Main moved twice while the PR waited, so the comparison was run three times, each against the PR's merge base then:

| round | base (main) | head | directory |
| --- | --- | --- | --- |
| 1 | `bbaa943b` | `b61018e8` | this directory's top level |
| 2 | `d2ca3f78` | `0fe542cf` | `r2/` |
| 3 | `0cbcdf35` | `e85fa002` | `r3/` |
| 4 | `e994f006` | `7e85ece4` | `r4/` |
| 5 | `7ea90a90` | `bf8123ec` | `r5/` |

Round 5 is against the commit the merge queue's candidate was built on, `7ea90a90`, and decides. Round 3 explains
the Lua batch, and round 1 has the follow-ups that explain lvm.c's PP cycles.

## Round 5 (`r5/`): main `7ea90a90` vs head `bf8123ec`

- **wf_gates**, default options: all 9 pass on both arms (`r5/head-gates.log`, `r5/base-gates.log`); objects 2,074 of
  2,077 byte-identical (`wf_cc.o`; the two `rad_radlink` objects differ in `__TIME__` alone).
- **Wall time**, after-itself median at wf_pad 64/1040/2112:

  | input | main (ms) | head (ms) | head / main | spread main, head |
  | --- | --- | --- | --- | --- |
  | `sqlite3.c` | 8.506 / 8.516 / 8.528 | 8.518 / 8.545 / 8.601 | 1.0045 | 0.26%, 0.97% |
  | `raddbg_main.c` | 38.470 / 38.450 / 38.424 | 38.285 / 38.502 / 38.563 | 1.0000 | 0.12%, 0.73% |
  | Lua, 33 units | 7.833 / 7.835 / 7.801 | 7.817 / 7.855 / 7.859 | 1.0027 | 0.44%, 0.54% |
  | musl, 1,336 units | 25.421 / 25.356 / 25.323 | 25.200 / 25.370 / 25.422 | 0.9986 | 0.39%, 0.88% |

  `sqlite3.c` (1.0012, 1.0004, 1.0007, 0.9994 in rounds 1 to 4) and Lua sit inside head's spread, so the counters
  decide them.
- **Counters** (`r5/perf/logs/stages_*`, `stages8_*`, millions): `sqlite3.c` PP instructions 10.276 to 10.283 and
  all stages' cycles 43.355 to 43.282; at six layouts its PP cycles are 5.028-5.306 on main and 5.047-5.053 on head.
  `lvm.c` PP instructions 11.059 to 11.066, six layouts 3.211-3.269 vs 3.236-3.286 (+0.6%). `raddbg_main.c` PP
  instructions 72.451 to 71.871 (-0.8%).

Verdict: no regression beyond code-placement noise.

## Round 4 (`r4/`): main `e994f006` vs head `7e85ece4`

- **wf_gates**, default options (`r4/head-gates.log`, `r4/base-gates.log`): all 9 pass on both arms. Objects:
  2,074 of 2,077 byte-identical (`wf_cc.o`; the two `rad_radlink` objects differ in `__TIME__` alone, 3 bytes).
- **Wall time**, after-itself median at wf_pad 64/1040/2112 (`r4/perf/logs/{sqlite3,raddbg_main,lua33,musl1336}.txt`):

  | input | main (ms) | head (ms) | head / main |
  | --- | --- | --- | --- |
  | `sqlite3.c` | 8.541 / 8.518 / 8.540 | 8.537 / 8.517 / 8.531 | 0.9994 |
  | `raddbg_main.c` | 38.602 / 38.359 / 38.431 | 38.300 / 38.204 / 38.318 | 0.9951 |
  | Lua, 33 units | 7.868 / 7.847 / 7.836 | 7.861 / 7.847 / 7.837 | 0.9997 |
  | musl, 1,336 units | 25.515 / 25.422 / 25.479 | 25.427 / 25.223 / 25.327 | 0.9943 |

- **PP stage** (`r4/perf/logs/stages_*`, millions): `sqlite3.c` cycles 5.060 to 5.055, instructions 10.276 to 10.283;
  `raddbg_main.c` 22.455 to 22.465, 72.451 to 71.871 (-0.8%); `lvm.c` 3.217 to 3.296, 11.059 to 11.066; `lparser.c`
  0.319 to 0.328, 0.735 to 0.736; `vfprintf.c` 0.095 to 0.097, 0.318 to 0.318. At six layouts (`r4/perf/logs/stages8_*`):
  `lvm.c` 3.175-3.292 vs 3.213-3.260 (means 3.229, 3.244: +0.4%), `sqlite3.c` 4.989-5.048 vs 5.011-5.043 (+0.1%).

Verdict: no regression beyond code-placement noise.

## Round 3 (`r3/`): main `0cbcdf35` vs head `e85fa002`

- **wf_gates** (`r3/head-gates3.log`, `r3/base-gates3.log`, `r3/status3`): all 9 gates pass on both arms, run gate
  by gate. `self` ran with `--clang /usr/bin/clang`: main's driver depfile check (#5301) failed on both arms with the
  staged clang (`r3/*-gates-stagedclang.log`), which lists its builtin headers under its own resource directory, and
  `a00a9e09` (#5370) fixed that check. Head `d9da4168` on `a00a9e09` passes all 9 with default options
  (`r3/head4-gates.log`). Objects: 2,074 of 2,077 byte-identical (`wf_cc.o`; the two `rad_radlink` objects differ
  in `__TIME__` alone).
- **Wall time**, after-itself median at wf_pad 64/1040/2112 (`r3/perf/logs/{sqlite3,raddbg_main,lua33,musl1336}.txt`):

  | input | main (ms) | head (ms) | head / main |
  | --- | --- | --- | --- |
  | `sqlite3.c` | 8.547 / 8.536 / 8.561 | 8.569 / 8.540 / 8.553 | 1.0007 |
  | `raddbg_main.c` | 38.451 / 38.491 / 38.571 | 38.491 / 38.359 / 38.413 | 0.9978 |
  | Lua, 33 units | 7.856 / 7.853 / 7.844 | 7.879 / 7.875 / 7.877 | 1.0033 |
  | musl, 1,336 units | 25.277 / 25.512 / 25.351 | 25.382 / 25.333 / 25.457 | 1.0004 |

- **Lua batch** read 1.0033 here (1.0004 in round 1, 1.0002 in round 2), and two repeats in both arm orders read
  1.0042 and 1.0031 (`r3/perf/logs/lua33_r_*.txt`). `wf_pad` moves the hot front end and `.text.unlikely` together,
  so the batch was timed again at six layouts per arm, each arm with an unused cold function of 8, 24 or 40 bytes
  (`coldpad.patch.py`) crossed with wf_pad 64 and 1040 (`r3/luacp.sh`, `r3/luacp2.sh`; `wf_bench --pair` takes 8 arms,
  so the second pair anchors on four base layouts):

  | | main, 6 layouts (ms) | head, 6 layouts (ms) | means |
  | --- | --- | --- | --- |
  | wall, after itself | 7.837 7.863 7.839 7.901 7.839 7.867 | 7.852 7.899 7.848 7.869 7.851 7.875 | 7.858, 7.866 (+0.1%) |
  | `perf stat` cycles:u (M) | 39.516 39.861 39.785 39.776 39.440 39.974 | 40.162 40.292 39.624 39.918 39.872 40.142 | 39.725, 40.002 (+0.7%) |
  | instructions:u (M) | 94.178 at every layout | 94.170 at every layout | -0.01% |

  In the second pair, head's four layouts read 0.1% faster than its four base anchors. Every range overlaps, and
  every difference is smaller than the arms' layout spread (wall 0.8%, cycles 1.4% and 1.7%).
- **PP stage**, `--perf-stages` (millions; `r3/perf/logs/stages_*`): `sqlite3.c` cycles 5.003 to 5.011, instructions
  10.276 to 10.283; `raddbg_main.c` 22.573 to 22.408, 72.451 to 71.871 (-0.8%); `lvm.c` 3.205 to 3.256, 11.059 to
  11.066; `lparser.c` 0.321 to 0.317, 0.735 to 0.736; `vfprintf.c` 0.094 to 0.097, 0.318 to 0.318. At the six layouts
  (`r3/perf/logs/stages8_*`): `lvm.c` 3.194-3.285 vs 3.236-3.303 (+0.9%), `sqlite3.c` 5.013-5.090 vs 4.995-5.021 (-0.5%).

Verdict: no regression beyond code-placement noise.

## Round 2 (`r2/`): main `d2ca3f78` vs head

Wall time, head / main: `sqlite3.c` 1.0004, `raddbg_main.c` 1.0000, Lua 1.0002, musl 1.0025 (spread 0.27%). PP
instructions as in round 3. `wf_gates` passes 9 of 9 on both arms (`r2/head-gates.log`, `r2/base-gates.log`); a
first run failed RAD's T7 on both arms because the script ran with `LINK` set in the environment, which radlink reads
as extra arguments, as MSVC's link.exe does (`r2/*-gates-LINKset.log`). `r2/prof2.sh`: in an unpadded build,
`wf_pp_compile_tmpl_complex_cold` takes 6,607 samples on main and 6,578 on head.

# Round 1: main `bbaa943b` vs head

- **base:** `main` at `bbaa943bf05dca3a8f22c621fcd3e82b39dbc44d`.
- **head:** base plus `head.patch` (the PR's commit).

Builds (`bench.sh`): `buster-wf-cc` built with `-O3 -march=znver5 -fno-strict-aliasing`, linked `-static` with the
two `--wrap` flags and `-e wf_cc_start` after `tools/wavefront/wf_pad.c` at `WF_PAD_BYTES` 64, 1040 and 2112;
`buster-wf` built with `-O3 -g -march=znver5`. The SHA-256 of every binary is in `binaries.sha256` (and `r2/`, `r3/`).

## Correctness

- `wf_gates`, all 9 gates pass on head and on base (`head-gates.log`, `base-gates.log`).
- Of the 2,077 objects the gates keep, 2,074 are byte-identical between base and head. The other three: `wf_cc.o` is
  the compiler itself, and `rad_radlink_c0.o` and `rad_radlink_wf.o` (clang's and wavefront's) differ only in their
  `__TIME__` string (3 bytes).
- `sqlite3.c` and `raddbg_main.c` objects from the timing builds: identical (`bench.out`).

## Wall time: `wf_bench --pair`, after-itself median, 3 placements per arm

`perf/logs/{sqlite3,raddbg_main,lua33,musl1336}.txt`, raw samples in the `.raw` files.

| input | rounds | base p64 / p1040 / p2112 (ms) | head p64 / p1040 / p2112 (ms) | head / base (means) | placement spread base, head |
| --- | --- | --- | --- | --- | --- |
| `sqlite3.c` | 15 | 8.576 / 8.574 / 8.525 | 8.547 / 8.632 / 8.528 | 1.0012 | 0.60%, 1.22% |
| `raddbg_main.c` | 11 | 38.519 / 38.486 / 38.528 | 38.473 / 38.491 / 38.421 | 0.9987 | 0.11%, 0.18% |
| Lua, 33 units, one process | 11 | 7.848 / 7.839 / 7.830 | 7.834 / 7.884 / 7.808 | 1.0004 | 0.23%, 0.97% |
| musl, 1,336 units, one process | 9 | 25.237 / 25.332 / 25.183 | 25.327 / 25.176 / 25.272 | 1.0003 | 0.59%, 0.60% |

Every difference is smaller than the arms' own placement spread.

## PP stage counters: `buster-wf --perf-stages`, per compile, millions

First pass (`perf/logs/stages_*`, one placement, 5 reps):

| unit | PP cycles base, head | PP instructions base, head |
| --- | --- | --- |
| `sqlite3.c` | 5.012, 5.065 | 10.276, 10.283 (+0.07%) |
| `raddbg_main.c` | 22.496, 22.469 | 72.451, 71.871 (**-0.80%**) |
| Lua `lvm.c` | 3.231, 3.267 | 11.059, 11.066 (+0.06%) |
| Lua `lparser.c` | 0.322, 0.325 | 0.735, 0.736 |
| musl `vfprintf.c` | 0.094, 0.094 | 0.318, 0.318 |

`raddbg_main.c` runs fewer PP instructions because an argument is now prescanned once per call, not once per use.

`lvm.c`'s PP cycles read 1 to 2% higher on head with almost the same instructions, so this was followed up:

- **Placements of the binary alone** (`stages3`, `stages4`): at wf_pad 64/1040/2112 and 48/80/1024/1056/2096/2128,
  base read 3.189 to 3.218 and head 3.252 to 3.283. `wf_pad` moves the hot front end and `.text.unlikely` together,
  and head's every front-end function after the cold section sits 16 bytes further on (`wf_pp_expand_stream_cold`
  grew 24 bytes), so these placements kept that one relation fixed in each arm.
- **Which change** (`stages5`, `varA.patch` = the counter restore alone, `varB.patch` = the prescan cache alone):
  A reads as base, B as head. **Not the stack frame** (`stages6`): C (the cache's ranges off the stack) and D (the
  frame's hot fields first) read as B.
- **Where** (`prof.sh`, `perf/logs/prof_lvm_*.txt`, 300 compiles each): the extra samples are in
  `wf_pp_compile_tmpl_complex_cold`, which the PR does not change (same bytes, 0x4088 long), moved from 0x96fe0
  to 0x96ff0; `wf_pp_expand_stream_cold` itself is flat.
- **No-op control** (`stages7`, `varE.patch`: base plus an unused 24-byte cold function, the same instructions as
  base): PP 3.240/3.248/3.238, against base 3.224/3.199/3.242 and head 3.244/3.283/3.267 in the same session.
- **Six layouts per arm** (`stages8`, `coldpad.patch.py` applied to both arms: an unused cold function of 8, 24 or 40
  bytes, crossed with wf_pad 64 and 1040), 7 reps each:

  | unit | base PP cycles, 6 layouts | head PP cycles, 6 layouts | means | spread base, head |
  | --- | --- | --- | --- | --- |
  | `lvm.c` | 3.222 3.232 3.243 3.274 3.213 3.235 | 3.251 3.269 3.240 3.272 3.298 3.296 | 3.237, 3.271 (+1.1%) | 1.9%, 1.8% |
  | `sqlite3.c` | 5.038 5.008 5.019 5.016 5.010 5.027 | 5.025 5.003 5.004 5.052 5.043 5.047 | 5.020, 5.029 (+0.2%) | 0.6%, 1.0% |

With the cold section's placement varied as well, the arms' ranges overlap and the mean difference is smaller than
either arm's spread. PP instructions differ by +0.06% (`lvm.c`), +0.07% (`sqlite3.c`) and -0.80% (`raddbg_main.c`).

## Files

- `bench.sh`: builds, the four `--pair` runs and the first `--perf-stages` pass. `gates.sh`: `wf_gates` on both arms.
- `stages2.sh` to `stages8.sh`, `prof.sh`: the follow-ups above, with their variant patches.
- `perf/logs/`: every run's output; `perf/{base,head}/nm-p*.txt`: the `wf_` symbols of each timing binary.
- `*.out`: each script's exit lines.
