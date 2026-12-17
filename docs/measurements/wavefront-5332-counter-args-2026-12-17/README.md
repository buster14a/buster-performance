# Wavefront #5332: `__COUNTER__` in macro arguments, main vs head

[buster14a/buster#5342](https://github.com/buster14a/buster/pull/5342) (part of
[#5332](https://github.com/buster14a/buster/issues/5332)). Ryzen 7 9700X (`benchpress`), 2026-12-17, every build and run
under `exclusive.sh`, one grant each. Compiler: the 9700X job's clang 23.1.4 (`7a941dfb`).

- **base:** `main` at `bbaa943bf05dca3a8f22c621fcd3e82b39dbc44d`.
- **head:** base plus `head.patch` (the PR's commit).

Builds (`bench.sh`): `buster-wf-cc` built with `-O3 -march=znver5 -fno-strict-aliasing`, linked `-static` with the
two `--wrap` flags and `-e wf_cc_start` after `tools/wavefront/wf_pad.c` at `WF_PAD_BYTES` 64, 1040 and 2112;
`buster-wf` built with `-O3 -g -march=znver5`. The SHA-256 of every binary is in `binaries.sha256`.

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
