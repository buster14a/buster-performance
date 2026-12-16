# Wavefront Zen 5 Single-Thread Cold & Batch Throughput Redesign (#4961)

Measurement record for branch `wf-zen5-throughput` (commit `5c9d1387d5e293ac1a5db68ce69e1464a5ff9c3d`) compared against `origin/main` (`a0d290fd6dba691b4aece654f75bde1c0e206014`, which includes `#5209`, `#5210`, `#5211`).

## Host & Toolchain Provenance

- **Host:** `benchpress` — AMD Ryzen 7 9700X 8-Core Processor (L1d 48 KiB, L1i 32 KiB, L2 1 MiB, L3 32 MiB)
- **Kernel:** `Linux benchpress 6.18.50-2-lts #1 SMP PREEMPT_DYNAMIC` (`x86_64`), THP `[always]`, defrag `[madvise]`
- **CPU pinning:** CPU 2 (SMT sibling CPU 10 offline), every measurement run under `~/buster-fast-bench/exclusive.sh`
- **Host compiler:** `clang version 23.1.4` (`-O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror`)
- **Link flags (`buster-wf-cc`):** `-static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start`, linked with `tools/wavefront/wf_pad.c` compiled with `-DWF_PAD_BYTES={0,1040,2096}` first.

Full binary SHA-256 hashes and `nm -S` symbol addresses across all three placements are recorded in [provenance_and_nm.txt](provenance_and_nm.txt).

## Cold Single-Thread Paired Sweep (`buster-wf-cc`, 3 Placements, `reps=7`, CPU 2)

Every cell below is the paired per-round median ratio (`cand / base`) from `wf_bench --cpu 2 --reps 7 --pair` across all seven corpora and three code placements (`WF_PAD_BYTES=0, 1040, 2096`). **21/21 cells win.**

| Corpus | `p0` ratio | `p1040` ratio | `p2096` ratio | 3-pad mean | `p0` base → cand (ms) | Minor faults (b → c) | Max RSS KiB (b → c) |
|---|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3.c` | `0.9797` | `0.9770` | `0.9709` | **`0.9759` (-2.41%)** | `8.465 → 8.363` | `755 → 214` (-72%) | `21300 → 23372` |
| `shell.c` | `0.9386` | `0.9405` | `0.9295` | **`0.9362` (-6.38%)** | `3.379 → 3.224` | `649 → 194` (-70%) | `12052 → 12424` |
| `raddbg_main.c` | `0.9807` | `0.9715` | `0.9780` | **`0.9767` (-2.33%)** | `35.115 → 34.569` | `4570 → 1312` (-71%) | `78356 → 89844` |
| `radbin_main.c` | `0.9231` | `0.9108` | `0.9118` | **`0.9152` (-8.48%)** | `10.751 → 9.942` | `1902 → 383` (-80%) | `31468 → 33924` |
| `lnk.c` | `0.9247` | `0.9145` | `0.9233` | **`0.9208` (-7.92%)** | `13.326 → 12.483` | `1995 → 404` (-80%) | `33112 → 35256` |
| `lua` (33u batch) | `0.8997` | `0.8871` | `0.8895` | **`0.8921` (-10.79%)** | `8.947 → 8.032` | `823 → 430` (-48%) | `10060 → 19292` |
| `musl` (1,336u batch) | `0.8974` | `0.8925` | `0.8886` | **`0.8928` (-10.72%)** | `28.092 → 25.180` | `1256 → 683` (-46%) | `22116 → 32640` |

Raw receipts: [cold_p0.txt](cold_p0.txt), [cold_p1040.txt](cold_p1040.txt), [cold_p2096.txt](cold_p2096.txt).

## Medium Single-Unit Cold (`p0`, `reps=9`, CPU 2)

| Unit | Base med (ms) | Cand med (ms) | Per-round ratio (median) |
|---|---:|---:|---:|
| `lstrlib.c` | `1.026` | `1.017` | `0.9683` |
| `lapi.c` | `0.981` | `0.980` | `1.0016` |
| `lvm.c` | `1.818` | `1.816` | `0.9995` |

## Warm Throughput (`buster-wf --bench-warm 5` / `--bench-batch 3`, CPU 2)

**7/7 corpora win**, with `-0.9%` to `-6.9%` smaller generated `.text`:

| Corpus | Base (ms/iter) | Cand (ms/iter) | Wall delta | Base `.text` (B) | Cand `.text` (B) | `.text` delta |
|---|---:|---:|---:|---:|---:|---:|
| `sqlite3.c` | `7.775` | `7.764` | `-0.14%` | `1,551,400` | `1,537,189` | `-0.92%` |
| `shell.c` | `2.735` | `2.726` | `-0.33%` | `459,514` | `440,753` | `-4.08%` |
| `raddbg_main.c` | `29.661` | `29.470` | `-0.64%` | `5,799,055` | `5,477,636` | `-5.54%` |
| `radbin_main.c` | `8.448` | `8.415` | `-0.39%` | `1,372,047` | `1,284,921` | `-6.35%` |
| `lnk.c` | `10.741` | `10.711` | `-0.28%` | `2,032,990` | `1,892,769` | `-6.90%` |
| `lua` (33u batch) | `7.453` | `7.079` | **`-5.02%`** | `410,114` | `406,580` | `-0.86%` |
| `musl` (1,336u batch) | `24.691` | `21.449` | **`-13.13%`** | `1,216,217` | `1,198,584` | `-1.45%` |

Raw receipt: [warm_and_medium.txt](warm_and_medium.txt).

## Generated-Program Runtime Gate (CPU 2, Paired vs `base`)

| Benchmark | Base med (ms) | Cand med (ms) | Per-round ratio | Output diff |
|---|---:|---:|---:|---|
| SQLite `speedtest1 --size 25 --memdb` (`reps=5`) | `715.493` | `712.563` | **`0.9952` (-0.48%)** | Pass |
| Lua 5.4.8 arithmetic loop (`reps=7`) | `37.408` | `37.276` | **`0.9964` (-0.36%)** | Pass |
| Lua 5.4.8 table loop (`reps=7`) | `2.340` | `2.359` | `1.0111` (+1.11%) | Pass |
| Lua 5.4.8 5 official scripts (`arithmetic`, `calls`, `closures`, `strings`, `tables`) | — | — | — | 5/5 IDENTICAL |

Raw receipt: [runtime_gate.txt](runtime_gate.txt).

## Correctness & Repository Gates

- **`wf_gates`:** **9/9 PASS** (`build`, `self`, `tile`, `ctest` 220/220, `sqlite` sys0+cli14 byte-equal, `lua` 33u x 3 orders x 5 scripts byte-equal, `musl` 1,336/1,336, `rad` 5/5 unity + `raddbg-assets` + 8/8 official RAD tests byte-equal, `san` ASan+UBSan + label check clean). Raw receipt: [wf_gates.txt](wf_gates.txt).
- **Standalone `wf_kernels.c`:** Built cleanly under `-O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror`.
- **No new ungated glibc symbols:** `diff <(nm -u base/wf_cc.o | sort) <(nm -u cand/wf_cc.o | sort)` is empty (identical).
- **Single-return check:** `single_return check` reported `0 functions break the rule`.
- **Full repository build & call graph:** `./build.sh --config Release` (16.1 s) and `./build.sh check-call-graph --config Release` (`0 cycles, 15 allowed, 0 split variables`) PASS.

## Files

- [cold_p0.txt](cold_p0.txt) — Paired cold sweep at `WF_PAD_BYTES=0` (`reps=7`)
- [cold_p1040.txt](cold_p1040.txt) — Paired cold sweep at `WF_PAD_BYTES=1040` (`reps=7`)
- [cold_p2096.txt](cold_p2096.txt) — Paired cold sweep at `WF_PAD_BYTES=2096` (`reps=7`)
- [warm_and_medium.txt](warm_and_medium.txt) — Medium single-unit cold (`reps=9`) + warm single-unit (`--bench-warm 5`) + warm batch (`--bench-batch 3`)
- [runtime_gate.txt](runtime_gate.txt) — Paired SQLite `speedtest1` + Lua 5.4.8 runtime benchmarks and `.text` sizes
- [wf_gates.txt](wf_gates.txt) — Full `wf_gates` PASS receipt
- [provenance_and_nm.txt](provenance_and_nm.txt) — Host/kernel/clang provenance, binary SHA-256 hashes, and `nm -S` hot-symbol addresses for all 3 placements
