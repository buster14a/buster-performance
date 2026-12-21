# Wavefront switch jump tables (buster#5744), 2026-12-21

Question: does dispatching `switch` through a jump table instead of a linear `cmp`/`je` chain
([buster#5744](https://github.com/buster14a/buster/issues/5744)) meet the issue's acceptance on the 9700X, and with
which rule?

## Answer

Partly. With a floor of **48 cases** instead of the issue's 4, acceptance 1 to 3 hold. Acceptance 4's compile-cycle threshold **fails** at the shipping layout under a rule fixed before the rerun (sqlite3.c 1.0072); a layout control shows the cost is the 1,188-byte shift of every warm function, not work: main at the head's addresses reads 1.0106 (below). With the issue's rule (4 cases, span at most 10 times the
values covered) speedtest1 gains as the issue predicted, but radbin loses 1.5% of its user cycles to 12% more
mispredicts, which fails acceptance 3. With 48 cases criteria 1 to 3 hold and compile instructions are flat; compile cycles at the shipping placement exceed 1.003 on sqlite3.c.

Final A/B (`results/final.txt`, `results/out5.tar.xz`): 9 interleaved rounds, one lock hold each, CPU 2, user-mode
counters; `same` is `main`'s binary copied to a second path (the copy control). Ratios are medians over `main`'s.

| acceptance | measured | |
| --- | --- | --- |
| 1. speedtest1 user cycles ≤ 0.88, instructions ≤ 0.80 | **0.851** (1,401.2 → 1,191.9 M), **0.787** (5,589.2 → 4,396.3 M); control 0.9995 | met |
| 2. speedtest1 mispredicts ≤ main + 0.3 M | 3.454 → 3.426 M (−0.03 M) | met |
| 3. Lua and radbin user cycles ≤ 1.005 | Lua 0.991 (its binary is byte-identical to main's: copy noise; control 1.0003), radbin 0.992 (control 0.997), radbin mispredicts 0.992 | met |
| 4. compile cycles of sqlite3.c and raddbg ≤ 1.003; gates; identical outputs | cycles at the shipping placement (pad 0): sqlite3.c **1.0076**, raddbg 1.0014; other placements 0.997–1.000 / 0.997–1.002, against main's own 0.8% / 0.5% placement spread (`results/placements.txt`); instructions 1.0001 / 1.0001; `wf_gates` all pass; speedtest1 hash, Lua's five outputs and radbin's `.rdi` identical | cycles: **fails** under the pre-registered rule (sqlite3.c 1.0072, raddbg 1.0012; see "Pad-0 rerun"); placement, not work; gates and outputs: met |

Rows 1 to 3 are the runtime of programs Wavefront generates, not compiler throughput; only row 4 measures the compiler.
The issue's "abandon if" conditions do not apply on speedtest1 (gains 14.9%, needs ≥ 8%; mispredicts fall); its
compile-cost condition holds on instructions (+0.01%) and on the placement mean, not on the pad-0 sqlite3.c cycle cell.

## The rule: why 48 cases

First A/B with the issue's rule (`results/ab1-issue-rule.md`, 7 rounds): speedtest1 0.857 cycles / 0.780
instructions, Lua 0.983, **radbin 1.016 cycles with 0.982 instructions and +0.84 M (+12.6%) mispredicts**. A radbin
profile (`results/prof/`, `bp/prof.sh`) puts the extra mispredicts in `str8_deserial_read_uleb128` (1.39 → 2.20 M),
a loop with no switch, called from `dw2_read_form_val`, whose `switch(form_kind)` has about 40 values (64-bit
selector) sharing about a dozen labels.

Variants (each a compiler built with a different rule; programs only, 5 rounds per batch; `results/variants-batch*.txt`;
the issue rule and ≥ 16 from batch 1, the rest from batch 2):

| rule | speedtest1 cyc / insns | Lua cyc | radbin cyc | radbin mispredicts |
| --- | --- | --- | --- | --- |
| issue: ≥ 4 cases | 0.858 / 0.780 | 0.982 | 1.013 | 1.110 |
| ≥ 4 cases, 32-bit selectors only | 0.852 / 0.780 | 0.975 | 0.999 | 1.003 |
| ≥ 16 cases | 0.847 / 0.781 | 0.989 | 1.006 | 1.106 |
| ≥ 32 cases | 0.851 / 0.786 | 0.988 | 1.004 | 1.130 |
| ≥ 48 cases | 0.849 / 0.787 | 0.989 | 0.997 | 1.012 |
| ≥ 64 cases | 0.859 / 0.787 | 0.988 | 0.992 | 0.994 |
| ≥ 128 cases | 0.855 / 0.787 | 0.988 | 1.006 | 1.018 |
| 32-bit ≥ 4, or ≥ 64 | 0.854 / 0.780 | 0.976 | 0.997 | 1.015 |

Copy noise is about ±1% on these programs: the ≥ 48, ≥ 64 and ≥ 128 Lua binaries are byte-identical to main's and
read 0.988–0.989, and the ≥ 64 and ≥ 128 speedtest1 binaries are identical to each other (0.859 vs 0.855). So the
control batch (`results/control-batch.txt`, 10 rounds) added `same`:

| arm | speedtest1 cyc / insns | Lua cyc | radbin cyc | radbin mispredicts |
| --- | --- | --- | --- | --- |
| same (control) | 0.9998 / 1.000 | 0.9987 | 0.9967 | 0.999 |
| issue rule | 0.858 / 0.780 | 0.982 | **1.015** | **1.125** |
| ≥ 48 cases | 0.848 / 0.787 | 0.991 | 0.996 | 0.991 |
| 32-bit ≥ 4, or ≥ 64 | 0.854 / 0.780 | 0.979 | 0.995 | 1.002 |

The mispredict counts are the robust signal. Tables for switches of 32 to 47 cases (in radbin, the DWARF form
switch above) cost 11–13% more mispredicts. From 48 cases up they do not, and speedtest1's gain comes from its two
large switches (`sqlite3VdbeExec`, 185 cases; `yy_reduce`, 348). The likely mechanism: in a chain the taken `je`
has an address of its own for each case value, so the global branch history after the dispatch records the value.
The table's single `jmp *%rax` records only the target, the label, which many form values share, so the
data-dependent loops after it (ULEB128 lengths) lose the context that predicted them.

The width-based rule (32-bit selectors from 4 cases, any selector from 64) keeps about 1% on Lua, which comes from
Lua's mid-size 32-bit switches. Its split by selector width has no hardware reason: RAD's form switch happens to be
64-bit. So the change ships the 48-case floor, which holds mispredicts flat on all three programs. Mid-size switches
remain a possible follow-up with a per-switch criterion.

## Compile cost

The density plan first walked every switch's cases (+0.06% instructions on sqlite3.c, `out5`); planning only switches
of 48 cases or more brought it to +0.01% (`results/final.txt`'s `out6` section). Cycles at the shipping placement read
1.005 on sqlite3.c and 0.9995 on raddbg (`out6`), so a placement sweep decided it (`bp/round7.sh`, `bp/queue7.sh`,
`results/placements.txt`, 7 rounds, `BUSTER_WF_HOT_PAD_BYTES` 0/16/32/48/1040, `wf_bench --check-placements` passed
for both arms):

| head / main | p0 | p16 | p32 | p48 | p1040 | main's spread |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| sqlite3.c cycles | 1.0076 | 0.9974 | 1.0004 | 1.0001 | 0.9985 | 1.0080 |
| sqlite3.c instructions | 1.0001 | 1.0001 | 1.0001 | 1.0001 | 1.0001 | 1.0000 |
| raddbg_main.c cycles | 1.0014 | 0.9965 | 0.9999 | 1.0020 | 0.9970 | 1.0051 |
| raddbg_main.c instructions | 1.0001 | 1.0001 | 1.0001 | 1.0001 | 1.0001 | 1.0000 |

The sign does not hold across placements, and the only +0.76% cell is p0, where branch misses read +1.1% against
−0.4% to +0.0% elsewhere. That points at placement rather than work, but it does not meet the 1.003 threshold at the
shipping placement, and no statistic over placements was fixed before the measurement: the row is inconclusive.
(Review: [buster#5773 comment](https://github.com/buster14a/buster/pull/5773#issuecomment-7913041253).)

## Pad-0 rerun (pre-registered) and layout control

The rule was posted before the run ([buster#5773](https://github.com/buster14a/buster/pull/5773#issuecomment-7913104830)):
for each unit, the median `cycles:u` of head over main's, pooled over 15 rounds of 20 compiles per arm (300 each), pass
if ≤ 1.003 for both, inconclusive if the `same` control is off by more than 0.003 (`bp/round8.sh`, `bp/queue8.sh`,
`tool/pad0.py`, `results/pad0-rerun.txt`, `results/out8a.tar.xz` and `out8b.tar.xz`).

| head / main at pad 0 | cycles | control | instructions | branch misses | verdict |
| --- | ---: | ---: | ---: | ---: | --- |
| sqlite3.c | **1.0072** (every round 1.0052–1.0089) | 1.0012 | 1.0001 | 1.0103 | fail |
| raddbg_main.c | 1.0012 | 1.0002 | 1.0001 | 1.0071 | pass |

Verdict: **fail**. The change adds 1,188 bytes of cold code to `.text` ahead of the warm functions, which all move by
that much, and the page-aligned hot sections move one page (same offsets within the page). Main built with
`tools/wavefront/wf_pad.c` linked first puts its functions at the head's addresses (`wf_flush_and_patch_tile` and
`wf_encode_flush` identical) and compiles the same objects. Layout control, 10 rounds of 10 (`bp/round9.sh`,
`bp/queue9.sh`, `results/out9.tar.xz`):

| over main at pad 0 | main + pad 0 | main + pad 1188 (head's layout) | main + pad 4096 | head |
| --- | ---: | ---: | ---: | ---: |
| sqlite3.c cycles | 0.9990 | **1.0106** | 1.0014 | 1.0070 |
| sqlite3.c branch misses | 1.0000 | 1.0115 | 1.0026 | 1.0093 |
| raddbg_main.c cycles | 1.0000 | 1.0050 | 1.0041 | 1.0008 |

At the same addresses the head compiles sqlite3.c about 0.35% faster than main (1.0070 against 1.0106); the shift of
warm code by 1,188 bytes, not the page shift (1.0014), costs main 1.1%.

Decision: the owner accepted this layout cost for buster#5773 on 2026-12-21
([comment](https://github.com/buster14a/buster/pull/5773#issuecomment-7915422553)).

## Method

- **Programs** (`tool/build.sh`): every unit compiled by `buster-wf-cc` as the
  [optimization-families record](../optimization-families-wf-vs-clang-2026-12-21) did: speedtest1 (SQLite 3.53.2
  amalgamation from buster's corpus, `speedtest1.c` sha256 `b5eaf4bb…9675`; `--testset mix1 --size 5`), Lua 5.4.8's
  33 units with `tests/wavefront/lua`'s five scripts, radbin (RAD Debugger `5b0d5f6`, one unit, blake3 assembly by
  clang) converting `raddbg_c0g` with one thread. Linked with clang 23.1.8 `-no-pie` in a cloud container; objects
  built by `-march=native` and `-march=znver5` compilers are identical (checked on sqlite3.o).
- **Runs** (`bp/round*.sh`, `bp/queue*.sh`): each round is one `exclusive.sh` hold of a few seconds, pinned to CPU 2,
  arms in a rotating order, `perf stat -x,` with `cycles:u,instructions:u,branches:u,branch-misses:u,cycles:k`. Each
  round's holds log records the busiest processes and load before and after. Every run's exit status is in
  `status.txt` (all 0). `bp/check.sh` checked outputs once under the lock: speedtest1 `Verification Hash: 1248168
  a7fa3957840af6d608d53fcdd57a125b35385b9d1e813739` for both arms, Lua's five outputs identical, radbin exit 0 with
  `.rdi` sha256 prefix `0008fa3080715f24` for both.
- **Compiles**: `buster-wf-cc` built `-O3 -march=znver5` (static, as the guide's build line) for main and the head,
  10 compiles of `sqlite3.c` and of `raddbg_main.c` (system headers, `pkg-config --cflags freetype2`) per arm per
  round.
- **Aggregation**: `tool/aggregate.py`, `tool/variants.py`, `tool/placements.py` over `results/out*.tar.xz`.

## Revisions and binaries

- `buster14a/buster` main `6141fb54` (base); the change at `21389b97` (programs, `out5`) and `ae2e1b88` (compile cost,
  `out6`, `out7`; objects identical to `21389b97`'s). Variant compilers are the change's tree with the rule edited.
- `results/SHA256SUMS-binaries.txt` lists every program and compiler binary measured.
