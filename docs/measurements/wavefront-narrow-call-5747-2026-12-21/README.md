# buster#5747 on the 9700X: where #5691's narrow-conversion cost went, and the fix in #5749

[buster#5691](https://github.com/buster14a/buster/pull/5691) made wavefront's callers convert `_Bool`, `char` and `short`
arguments and results. Its record ([wavefront-narrow-call-5691-2026-12-21](../wavefront-narrow-call-5691-2026-12-21/README.md))
measured `sqlite3.c` at +0.87 instructions per body token. [buster#5747](https://github.com/buster14a/buster/issues/5747)
attributes that cost, and [buster#5749](https://github.com/buster14a/buster/pull/5749) removes it. This record holds the
attribution, the census, the gates, the perf counters and the paired runs. It also holds a measurement finding that changes
how the paired runs read: on this host two copies of one binary can differ by up to 1.5%.

Host: benchpress (Ryzen 7 9700X), CPU 2, CI's clang (`efdd1dbd...`), `-O3 -march=znver5`, one `exclusive.sh` grant per
build, gate, `perf stat` and `wf_bench` run. Body tokens: 547,819 for `sqlite3.c` with `-DSQLITE_THREADSAFE=0
-DSQLITE_OMIT_LOAD_EXTENSION`, the B1 record's count.

## 1. Attribution of #5691's cost (`variants.sh`, `variants2.sh`)

Head `f5f0aa3` (#5691's merged head) against `2bca995`, with one part reverted per variant, built at p0. Each figure is
`instructions:u` on `sqlite3.c` (`perf stat -r 10`, ±0.00%); the logs are `variants.log` and `variants2.log`, and each
script holds its reverts as `perl` edits.

| part of #5691 | instructions | per body token |
| --- | --- | --- |
| hot-path narrow-parameter mask read and tested on every call, with the narrowing helpers (`v1a`) | 272,832 | 0.50 |
| single/multi-argument path mask tests (`v1` → `w1`) | 77,006 | 0.14 |
| bind-time narrow mask and stack-parameter rule (`w2` → `w3`) | 55,824 | 0.10 |
| hot-path result test (`v1b`) | 52,884 | 0.10 |
| variadic routing and block-scope prototype parsing (`w1` → `w2`, `v2`, `v3`) | 10,136 | 0.02 |
| warm/full path, interaction, residual | 8,679 | 0.02 |
| total (head − main) | 477,361 | 0.87 |

## 2. Census (`census.patch`, `census-sqlite3.txt`)

Counters added to `f5f0aa3` (the patch), built at `-O1` locally and run on the same `sqlite3.c` (SHA-256 `0a409f16...`).
Indexes in `census-sqlite3.txt`: `site * 8 + kind` for argument conversions, with sites 0 leaf, 1 single computed
argument, 2 multi-argument. Kinds: 0/1 constant kept/converted, 2/3 lvalue same/other type, 4/5 register local same/other
class, 6/7 computed same/other. The other counters: 40/41 narrow results into rax/another register, 42 warm-path narrow
results, 43 warm-path argument conversions, 48 hot direct calls, 49 those with a narrow parameter, 50 those with a narrow
result, 51/52/53 slow-path entries in total, to the variadic leaf path and to the warm path.

12,151 hot direct calls: 551 with a narrow parameter, 183 with a narrow result. About 215 extension mops in all. The
conversions themselves cost a few thousand instructions; the rest is the bookkeeping above.

## 3. The fix's instructions (`run5.log`, `run6.log`, `run7.log`)

Against `main` 6141fb5, `sqlite3.c` at p0, `perf stat -r 10`:

| head | instructions:u | branches:u | per body token |
| --- | --- | --- | --- |
| main 6141fb5 | 102,793,671 | 13,705,186 | |
| ee77555 | 102,534,141 | 13,673,167 | −0.47 |
| f7281ba (volatile lvalues read whole) | 102,541,594 | 13,673,936 | −0.46 |
| b724cfc (narrow functions in `.text.wf_cold_end`) | 102,552,046 | 13,674,007 | −0.44 |

All 9 `wf_gates` pass for ee77555, f7281ba and b724cfc (`gates/` holds b724cfc's logs).

## 4. Two copies of one binary read up to 1.5% apart (`copies.sh`, `copies.log`, `copies-pad.sh`, `copies-p0.log`)

The same bytes in different files give different L1 instruction-cache miss counts and cycles on `sqlite3.c`
(`perf stat -r 20`):

| p48 | L1I misses | cycles |
| --- | --- | --- |
| main, `bin/base` and three fresh copies | 311k, 344k, 297k, 302k | 45.19M, 45.25M, 45.22M, 45.35M |
| head, `bin/head`, `endcold/` (same bytes) and three fresh copies | 525k, 302k, 312k, 317k, 310k | 45.93M, 44.99M, 45.15M, 45.21M, 45.30M |

| p0 | L1I misses | cycles |
| --- | --- | --- |
| main, `bin/base` and three fresh copies | 296k, 344k, 293k, 298k | 44.91M, 45.21M, 44.86M, 44.90M (mean 44.97M) |
| head, `bin/head`, `endcold/` and three fresh copies | 302k, 331k, 319k, 325k, 294k | 45.01M, 45.26M, 45.21M, 45.10M, 45.14M (mean 45.15M) |

`wf_bench --pair` compares one file per arm, and its A/A control runs main's file again, so it cannot see this. `pair6/`
(f7281ba: sqlite3 +1.4% at p0) and `pair7/` (b724cfc: +0.2% to +1.4% by placement) are such single-file comparisons.
`endcold.log`, which led to b724cfc, compared one more copy: its p16/p48 improvement was the file, not the layout. The
change itself keeps the warm code at main's offsets and costs nothing. #5691's own paired ratios came from single files
too.

## 5. Paired runs with file copies (`pair-copies.sh`, `pair8/`)

Head b724cfc against `main` 6141fb5. Four interleaved arms, each a fresh copy: main-a, head-a, main-b, head-b. `wf_bench
--pair`, CPU 2, two runs of each arm per round. musl is main's `9700x.yml` set, 1,268 units without `src/complex`
(`pair-1336.sh` kept the old set, whose `src/complex` main now refuses). Each figure below is the mean of the two head
copies over the mean of the two main copies, from the after-itself medians (`sum4.sh pair8` prints every ratio):

| corpus | p0 | p16 | p32 | p48 | p1040 | mean of placements |
| --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | +0.43% | +0.02% | +0.02% | −0.11% | −1.09% (main-b +2.7%) | −0.15% |
| lua33 | +0.46% | −0.60% | | | +0.05% | −0.03% |
| musl1268 | +0.16% | −0.49% | | | +0.36% | +0.01% |
| ctest220 | +0.29% | −0.06% | | | +0.11% | +0.11% |
| raddbg | +0.06% | −0.23% | | | −0.44% | −0.20% |
| radbin | +0.40% | +0.21% | | | −0.23% | +0.13% |
| lnk | +0.46% | +0.01% | | | −0.21% | +0.08% |

Main's two copies differ by −0.6% to +2.7% (the main-b column). Head is level with main, within that spread, as the mean
of placements. At p0, the production placement, it reads +0.06% to +0.46% (the p0 copy counts above: +0.39% cycles,
with 0.24% fewer instructions). The hot sections' layout is the same at p0 (every hot function at the same address,
`wf_eval_direct_call_hot` 0x43 bytes smaller), so that remainder is the recompiled call body's own code and the warm
functions' sizes and order.

## Files

- `variants.sh`, `variants2.sh`, `variants.log`, `variants2.log`: the attribution (section 1).
- `census.patch`, `census-sqlite3.txt`: the census (section 2).
- `run5.sh` … `run7.sh` and logs, `gates/`, `perf5.log`, `perf6*.log`, `perf7-p*.log`: builds, gates and counters for
  ee77555, f7281ba and b724cfc.
- `endcold.sh`, `endcold.log`, `copies*.sh`, `copies*.log`: placement and file-copy counts (section 4).
- `pair6/`, `pair7/`: single-file paired runs (f7281ba, b724cfc); `pair8/`, `pair8.log`: the file-copy runs (section 5).
- `build.sh`, `gates.sh`, `pair.sh`, `pair-1336.sh`, `pair-copies.sh`, `perf.sh`, `lock.sh`, `sum.sh`, `sum4.sh`: the
  harness as run.
- `meta/binaries.sha256`, `meta/commits.txt`: the measured binaries (not kept) and commits.

---
Agent session: [private session](https://claude.ai/code/session_01TiDLnsTZTo2ZZH498uufqP)
Model: Anthropic / claude-opus-5-5
