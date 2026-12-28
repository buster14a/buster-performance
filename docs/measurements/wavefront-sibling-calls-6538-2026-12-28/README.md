# Wavefront Opt sibling calls, #6538 step 2

[PR #6677](https://github.com/buster14a/buster/pull/6677) lets K-Emit restore a scalar SysV caller's frame and jump to a direct or indirect target when the result and frame allow it. The [correctness record](validation/) gives the disassembly, comparison with sibling calls disabled, independent DeepSeek Flash fixtures, Win64 boundary and gate logs. The [source review tests](validation/review/) check unprototyped calls, default argument promotions, alignment padding and the unwind rows on both the PR head and its merge with main. The driver builds, fixture runs and assembly inspection ran on a cloud EPYC host. [Source review](https://github.com/buster14a/buster/pull/6677#issuecomment-8152253035) and [hosted CI](https://github.com/buster14a/buster/actions/runs/52307531829) cleared the measured head.

## Compile time on the Ryzen 7 9700X

**The slowest placement failed the 1% gate.** In the single qualification of `buster-opt -O2`, 61 of 64 measurements were within the limit after five automatic repeats. At p2112, compile time increased by 1.17% for Lua, 1.09% for c-testsuite and 1.05% for SQLite’s shell. All eight corpus means were within 1%. The slowest placement decides the gate.

The [local profile](profile/) attributes 63–79% of the increase in executed compiler instruction lines for those three inputs to K-Emit. Some routines also moved within their pages. A [scratch patch](profile/early-check.patch) reduced the extra work and reproduced all 1,839 optimized objects from the checker. It has no 9700X result. The PR and the measurements below remain at the reviewed commit.

The [official report](qualification/report.txt) used medians for runs immediately following the same executable in main, head, head, main order. The first pass used four fresh copies per build and 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only. See [the 11 lock holds](qualification/holds.txt).

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3232 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0085 | 1.0073 | 1.0064 (21 rounds) | 1.0070 (23 rounds) | 1.0098 | 1.0082 | 1.0025 (17 rounds) | 1.0037 (15 rounds) | **1.0067** | 1.0098 | 1.0020 | 1.38% |
| shell | 1.0086 | 1.0034 (17 rounds) | 1.0055 (23 rounds) | 1.0078 | 1.0105 (first 1.0102) | 1.0078 | 1.0061 (21 rounds) | 0.9989 (15 rounds) | **1.0061** | 1.0105 | 0.9997 | 1.14% |
| lua33 | 1.0072 | 1.0002 (17 rounds) | 1.0078 | 1.0045 (17 rounds) | 1.0117 (first 1.0106) | 1.0094 | 1.0005 (17 rounds) | 1.0060 (21 rounds) | **1.0059** | 1.0117 | 0.9998 | 0.78% |
| musl1336 | 1.0089 | 0.9955 (17 rounds) | 1.0009 (17 rounds) | 0.9992 (17 rounds) | 1.0082 | 1.0087 (first 1.0261) | 0.9986 (17 rounds) | 1.0021 (17 rounds) | **1.0028** | 1.0089 | 1.0005 | 1.22% |
| ctest220 | 1.0053 (23 rounds) | 0.9973 (19 rounds) | 0.9953 (19 rounds) | 1.0041 (19 rounds) | 1.0109 (first 1.0121) | 1.0098 (first 1.0125) | 0.9963 (17 rounds) | 1.0043 (19 rounds) | **1.0029** | 1.0109 | 1.0007 | 1.92% |
| raddbg | 1.0037 (19 rounds) | 1.0045 (17 rounds) | 1.0043 (23 rounds) | 1.0066 (23 rounds) | 1.0019 (15 rounds) | 1.0067 (21 rounds) | 1.0047 (15 rounds) | 1.0019 (15 rounds) | **1.0043** | 1.0067 | 0.9997 | 0.65% |
| radbin | 0.9993 (15 rounds) | 1.0025 (19 rounds) | 1.0047 (19 rounds) | 1.0066 (21 rounds) | 1.0050 (17 rounds) | 1.0054 (17 rounds) | 1.0004 (15 rounds) | 1.0005 (15 rounds) | **1.0031** | 1.0066 | 0.9989 | 0.65% |
| lnk | 1.0006 (17 rounds) | 1.0023 (15 rounds) | 1.0045 (17 rounds) | 1.0033 (15 rounds) | 1.0025 (15 rounds) | 1.0063 (19 rounds) | 0.9996 (15 rounds) | 1.0029 (17 rounds) | **1.0027** | 1.0063 | 0.9993 | 0.80% |

### Automatic repeats with eight copies per build

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| shell at p2112 | 1.0105 | 1.0004 | 0.24% |
| lua33 at p2112 | 1.0117 | 1.0013 | 1.06% |
| musl1336 at p2640 | 1.0087 | 1.0048 | 1.29% |
| ctest220 at p2112 | 1.0109 | 0.9974 | 1.72% |
| ctest220 at p2640 | 1.0098 | 0.9990 | 0.97% |

## Revisions and placement

- Base [`1c4e6c05de10`](https://github.com/buster14a/buster/commit/1c4e6c05de1031a2c9f0b822fff075fa416a6d90) is the merge base. Head [`f06aa3dfc69a`](https://github.com/buster14a/buster/commit/f06aa3dfc69aefe959c4a1636376b5f519c39895) is the reviewed PR. See [revisions and trees](qualification/revisions) and [program and input hashes](qualification/manifest).
- Clang 23.1.4 used the vector host flags and each tree's own `drivers.flags`. The two non-optimizing `buster-cc` builds have the same SHA-256, `c501df686cbf37c730c739e35e7cf53a30d2fe91af63dbb6c0c73b032212abb3`. The sweep measured `buster-opt -O2`. The executable inside each pad directory has the runner's common filename `buster-cc`.
- At p3168, `wf_opt_ssa_finalize` [repeated the page offset at p0](qualification/collision-check.txt) on both sides. No timing used that set. Following [#6521](../wavefront-b2-columns-6521-merge-2026-12-26/), I shifted that pad by one 64-byte line to p3232 for both builds before timing. The [scratch patch](qualification/placement.patch) changes only the pad and table header. The [runner self-tests](qualification/runner-self-test.txt) passed. On each side, all eight tracked symbols have [eight distinct page offsets and at least four positions in a line](qualification/placements.txt). Some functions moved between builds, so an individual ratio includes layout effects.
- [Raw samples and receipts](qualification/raw/) and [the full report](qualification/report.txt) belong to manifest `e93d5d137864360c`. The [Wavefront timing guide](https://github.com/buster14a/buster/blob/f06aa3dfc69aefe959c4a1636376b5f519c39895/docs/commands/wavefront-timing.md) describes the lock, order, stopping rule and automatic repeats. Ratios above 1 mean the head took longer to compile.

## Reproducing the build

From a clean Buster checkout of the head, set `record` to this directory's absolute path and `inputs` to the inputs prepared by `fetch-pinned wavefront`. The build reads the original Git trees. Only the copy of the runner uses the patch.

```sh
work=$(mktemp -d)
git archive HEAD src | tar -xf - -C "$work"
(cd "$work" && git apply "$record/qualification/placement.patch")
clang -O2 "$work/src/buster/tools/dev/bench.c" -o "$work/wf_bench" -lm
"$work/wf_bench" --self-test
export BUSTER_SWEEP_DRIVER=buster-opt
export BUSTER_SWEEP_BASE=1c4e6c05de1031a2c9f0b822fff075fa416a6d90
export BUSTER_SWEEP_CORPORA=sqlite3,shell,lua33,musl1336,ctest220,raddbg,radbin,lnk
"$work/wf_bench" --sweep build build/sweep-6538-final "$inputs" HEAD
```

For the recorded qualification I used this runner's `--sweep send` once for the PR, then `--sweep report` to fetch the samples and check the receipts. The table above comes directly from that report.
