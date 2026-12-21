# buster#5691 on the 9700X: what the narrow call-boundary conversions cost

[buster#5691](https://github.com/buster14a/buster/pull/5691) made wavefront's callers convert `_Bool`, `char` and
`short` arguments and results ([#5557](https://github.com/buster14a/buster/issues/5557),
[#5669](https://github.com/buster14a/buster/issues/5669)). It merged on 21 December 2026 at 10:44 UTC as `c6e9b9b`.
That was before its last paired runs got the 9700X lock. This record holds the measurements the PR's session
took: the paired `wf_bench` runs, the `perf stat` counters and the `wf_gates` logs. That session could not reach this
repository, so the parent session copied them here unchanged from `~/buster-fast-bench/5669-claude/` on benchpress.
The blind trial that scored the PR's correctness is in
[wavefront-call-boundary-2026-12-21](../wavefront-call-boundary-2026-12-21/README.md#the-trial).

## Result

The merged head, `f5f0aa3`, against `2bca995`, the `main` it last merged. The figures are head/main after-itself
median ratios, with the A/A control (main again against main) in parentheses ([`pair4/`](pair4/)):

| corpus | p0 | p16 | p32 | p48 | p1040 | mean of placements, net of A/A |
| --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0076 (1.0017) | 1.0012 (1.0012) | 1.0078 (1.0012) | 0.9989 (1.0012) | 1.0024 (1.0010) | +0.23% |
| lua33 | 1.0121 (1.0022) | 1.0070 (1.0020) | | | 0.9957 (1.0013) | +0.31% |
| musl1336 | 1.0071 (0.9997) | 1.0008 (0.9990) | | | 0.9978 (0.9980) | +0.30% |
| ctest220 | 1.0096 (1.0063) | 1.0097 (1.0079) | | | 1.0106 (1.0065) | +0.31% |
| raddbg | 1.0018 (0.9996) | 0.9962 (0.9996) | | | 1.0011 (1.0009) | -0.03% |
| radbin | 1.0053 (1.0031) | 0.9986 (1.0031) | | | 1.0041 (1.0023) | -0.02% |
| lnk | 1.0045 (1.0030) | 0.9995 (1.0040) | | | 1.0051 (1.0037) | -0.05% |

So the batches of small units run about 0.2% to 0.3% slower, and the large RAD units are level. At p0 the head
reads slower than its control on every corpus (sqlite3 +0.6%, lua33 +1.0%, musl +0.7%). Placement moves single
cells by more than the effect, as sqlite3's p32 and p48 show, but the instruction count below does not depend on
placement.

These wall-time ratios have a bias that was found later. Each arm is one file, and the A/A control runs main's file
again. [buster#5749](https://github.com/buster14a/buster/pull/5749) then showed that two fresh copies of one
binary read up to 1.5% apart on this host, with L1 instruction-cache misses up to 70% apart, so the ratios above
carry a per-file error of that size that the control cannot see. The instruction counts do not. #5749 measured its
own change with four interleaved arms of fresh copies (main-a, head-a, main-b, head-b):
[wavefront-narrow-call-5747-2026-12-21](../wavefront-narrow-call-5747-2026-12-21/).

`sqlite3.c` at p0 ([`perf4.log`](perf4.log); `perf stat -r 40` on CPU 2, the arms alternated twice):

| counter | main `2bca995` | head `f5f0aa3` | change | per body token |
| --- | --- | --- | --- | --- |
| instructions:u | 102,724,566 | 103,201,914 | +0.46% | +0.87 |
| branches:u | 13,870,309 | 13,927,296 | +0.41% | +0.10 |
| branch-misses:u | 650,123 / 650,197 | 653,398 / 653,529 | +0.5% | +0.006 |
| cycles:u (mean of four) | 44.85 M | 45.14 M | +0.64% | +0.53 |
| L1-icache-load-misses:u | 284,416 / 283,346 | 290,627 / 289,894 | +2.2% | +0.012 |
| L1-dcache-load-misses:u | 825,684 / 825,589 | 825,432 / 825,144 | 0 | 0 |
| instructions:k | 4.13 M | 4.13 M | 0 | 0 |

The per-token column divides by the about 548 K body tokens that the
[B1 record](../wavefront-opt-b1-5523-2026-12-20/README.md) counts for the same unit and flags. The +0.006 branch misses a
token are worth 0.15 to 0.21 cycles at 25.6 to 35 cycles each, so most of the +0.53 cycles a token are the added
instructions. The PR's session reads them as the `movzx`/`movsx` now emitted and encoded for narrow arguments and
results, plus the calls into the `preserve_most` helpers that emit them (`wf_call_leaf_narrow_cold`,
`wf_call_ret_narrow_pm_cold`). It proposes skipping the conversion for in-range constants and for locals already held
narrow, and narrowing leaf arguments inline. It filed the cost as
[buster#5747](https://github.com/buster14a/buster/issues/5747), which attributes the 0.87 instructions per token to
each part of #5691. Most of them turned out to be bookkeeping that every call paid, not the conversions. The follow-up
[buster#5749](https://github.com/buster14a/buster/pull/5749), merged at 13:58 UTC, removes 0.44 instructions per body
token on `sqlite3.c` against `main` `6141fb5`. In wall time it reads level with `main` as the mean of placements
(−0.20% to +0.13% per corpus), and +0.06% to +0.46% slower at p0.

All nine `wf_gates` gates pass for `f5f0aa3` (build, self, tile, ctest, sqlite, lua, musl, rad and san, one lock grant
each; [`gates/`](gates/)).

## The heads before it

Against `main` `611c174`, with the same method ([`pair1/`](pair1/), [`pair2/`](pair2/)):

| corpus | `29e93c4` (warm and cold call paths, slow prologue) | `5815cc6` (warm and cold call paths, fast prologue) |
| --- | --- | --- |
| sqlite3 p0 / p16 / p32 / p48 / p1040 | 1.0114 (1.0005) / 1.0065 (1.0009) / 1.0086 (1.0005) / 1.0096 (1.0004) / 1.0389 (1.0011) | 1.0085 (1.0002) / 1.0056 (1.0011) / 1.0189 (1.0006) / 1.0093 (1.0009) / 1.0103 (1.0013) |
| lua33 p0 / p16 / p1040 | 1.0093 (1.0010) / 1.0048 (1.0005) / 1.0140 (1.0019) | 1.0070 (1.0008) / 1.0035 (1.0013) / 1.0035 (1.0005) |
| musl1336 p0 / p16 / p1040 | 1.0093 (1.0017) / 0.9988 (1.0017) / 1.0036 (0.9966) | 1.0113 (1.0000) / 0.9976 (1.0005) / 1.0036 (0.9999) |
| ctest220 p0 / p16 / p1040 | 1.0126 (1.0046) / 1.0062 (1.0047) / 1.0142 (1.0070) | 1.0152 (1.0070) / 1.0086 (1.0076) / 1.0111 (1.0066) |
| raddbg p0 / p16 / p1040 | 1.0004 (0.9998) / 1.0011 (0.9998) / 1.0102 (0.9999) | 1.0005 (1.0005) / 1.0008 (0.9994) / 1.0039 (0.9995) |
| radbin p0 / p16 / p1040 | 1.0071 (1.0046) / 1.0049 (1.0040) / 1.0158 (1.0035) | 1.0050 (1.0030) / 1.0036 (1.0025) / 1.0087 (1.0036) |
| lnk p0 / p16 / p1040 | 1.0073 (1.0027) / 1.0048 (1.0040) / 1.0200 (1.0017) | 1.0052 (1.0023) / 1.0038 (1.0027) / 1.0086 (1.0023) |

For `5815cc6` on `sqlite3.c` at p0, the PR body gives: instructions +0.40%, L1 instruction-cache misses +14% and
cycles +0.7%. Narrow-signature calls left the hot direct-call path, which `d4945f9` undid. Those counters were not
saved on benchpress, so they are quoted from the PR. [`gates-head.log`](gates-head.log) and
[`gates-head2.log`](gates-head2.log) are the gates of the two earlier heads. [`run3.log`](run3.log) is `d4945f9`'s
run, which its session stopped during the tile gate when `f5f0aa3` replaced it.

## Method

- [`build.sh`](build.sh): CI's clang (the benchpress cache's `efdd1dbd…` toolchain), `-O3 -march=znver5`, a
  `buster-wf-cc` per code placement `BUSTER_WF_HOT_PAD_BYTES` 0, 16, 32, 48 and 1040. `--check-placements` passed for
  both builds ([`pair4/placements-*.txt`](pair4/)).
- [`pair.sh`](pair.sh): `wf_bench --pair` on CPU 2 over the corpora of `9700x.yml`'s wavefront block, with the
  arms main, head and main again, interleaved, two runs of each arm in a row per round. Rounds: `sqlite3.c` 31,
  Lua's 33 units 21, c-testsuite's 220 units 21, musl's 1,336 units 11, `raddbg_main.c` 11, `radbin_main.c` and
  `lnk.c` 21. Each `.txt` holds the medians and each `.raw` the samples. [`sum.sh`](sum.sh) prints the ratio tables
  above from the `.txt` files.
- [`perf.sh`](perf.sh): `perf stat -r 40` with unmultiplexed event groups, base and head alternated twice.
- [`gates.sh`](gates.sh): `wf_gates --only GATE`, one gate per lock grant.
- Every build, run and gate held the 9700X lock through [`lock.sh`](lock.sh) (`exclusive.sh`), one grant per run.
  The `.err` files keep its waiting and settle lines. Every run exited 0 ([`pair1.log`](pair1.log),
  [`pair2.log`](pair2.log), [`run4.log`](run4.log)).
- Inputs: the CI corpus archive `preprocessor-391e729af658`, fetched by `tools/ci/fetch-wavefront.sh`
  ([`setup.sh`](setup.sh)). [`run4.sh`](run4.sh) drove the final head's builds, gates, pairs and counters.
- [`meta/binaries.sha256`](meta/binaries.sha256) has the hashes of the final builds. The binaries themselves and the
  source trees are not copied.
