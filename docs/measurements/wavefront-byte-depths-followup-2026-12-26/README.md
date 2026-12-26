# Byte depth scans after the expression changes

## Cost on the Ryzen 7 9700X

In the [baseline counter run](pilot/fNow-core.log), SQLite took 67.246 user cycles per [reference token](https://github.com/buster14a/buster-performance/tree/d9e30029d0edeb0e2b0a64839243eb4e7f7ad715/docs/measurements/wavefront-name-bounds-2026-12-26/counts.tsv) at 2.264 instructions per cycle. The denominator is 689,270 expanded tokens from the earlier SQLite census. Executing 152.243 instructions at a maximum of eight per cycle takes at least 19.03 cycles. The 0.939 branch misses per token cost 24.03–32.85 cycles at 25.6–35 each, before overlap. The [cache event group](pilot/fNow-cache.log) counted 5.559 L1I tag misses, 9.640 Op Cache misses and 0.215 L2 data reads per token. The kernel added 4.618 measured cycles. These counts miss part of process exit. The floor, recovery estimate and cache costs overlap.

The 32 KiB L1 instruction cache must serve the whole compiler. SQLite spent 1,520,520 of about 105 million user instructions in `wf_structure_tile`. The new scan removes 390,393 of those, or 0.566 per reference token. That represents 0.071 cycles of peak retirement bandwidth per token or 0.25 cycles at the process's mean IPC. The multiply latency, memory accesses, branch recovery and other parallel work all affect how much of that reaches the wall clock.

## Same patch on the integrated base

[Base 8671b803c](https://github.com/buster14a/buster/commit/8671b803caeeabb82d07de577e7214394ef0c2b3) includes [the packed operand work](https://github.com/buster14a/buster/pull/6503). [Candidate 58030c263](https://github.com/buster14a/buster/commit/58030c26353eb3583a6f91c9b2b8efa9f2738fa5) carries the same depth calculation and test as the [original experiment](https://github.com/buster14a/buster-performance/tree/586e73f63cf76a55d5e9f5954a3025b5275a3874/docs/measurements/wavefront-byte-depths-2026-12-26). The stable patch ID relative to each base is `69b13f1314233a03777285b406fbcf29a769e776`. The change adds one to each delimiter increment, so closing, ordinary and opening tokens contribute 0, 1 and 2. Multiplication by `0x0101010101010101` computes inclusive prefixes in each group of eight. Each byte holds at most 16. A second level of sums for the eight groups reaches at most 128, even for 64 opens. Neither product can carry between bytes. At position *i* from 1 to 64, subtracting *i* cancels the bias. Subtract 64 for the outgoing carry of a full block. Only the last live token determines a partial block's outgoing carry. The depth bytes still wrap, including before the nesting checks reject bad input.

In the unpadded direct compiler, the [original loop](proof/loop-base.txt) executes 140 instructions for each full block of 64 tokens. Thirteen reference the stack. The [new loop](proof/loop-head.txt) executes 104, five with stack references. It drops four `popcnt` and eleven `vpslldq` instructions. Clang emits four `vpmullq` instructions. Two wide products calculate the independent brace and parenthesis prefixes. The two narrow products use the same packed group totals. One uses the multiplier shifted by a byte to get each group's incoming sum. The other gives both outgoing totals. The [symbol sizes](proof/variants.log) fell from 1,830 to 1,754 bytes for the tile function and from 1,255 to 1,176 for its cold tail.

## Counter results

The [instrumented counts](src/blocks.c) cover the whole `wf_structure_tile` function, including setup and checks. They exclude the out-of-line tail and the separate scan of deferred declarations. Each [uninstrumented assembly build](proof/variants.log) matched its corresponding compiler byte for byte. The last three counts compare the [unpadded candidate](pilot/depth5b-core.log) with its unpadded parent on CPU 2 of the 9700X. All deltas are candidate minus parent.

| Project | Tile function instructions Δ | Δ % | Stack references Δ | All instructions Δ | Branch misses Δ | User cycles Δ | Δ % |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| sqlite3 | -390393 | -25.67 | -86919 | -420059 | +131 | -44165 | -0.10 |
| shell | -111312 | -25.68 | -24780 | -116945 | +958 | +7349 | +0.04 |
| lua33 | -312646 | -25.55 | -70031 | -327490 | +1287 | -62043 | -0.16 |
| musl1336 | -1233705 | -23.96 | -293739 | -1313532 | +10798 | +96684 | +0.08 |
| ctest220 | -42668 | -21.64 | -11094 | -47990 | +97 | +79934 | +0.81 |
| raddbg | -3436501 | -25.03 | -785337 | -3526910 | +1308 | -1755710 | -1.04 |
| radbin | -803018 | -24.95 | -183984 | -837967 | -604 | -607616 | -1.28 |
| lnk | -902341 | -23.96 | -215293 | -962639 | -73 | -436200 | -0.71 |

The tile function executed 7,232,584 fewer instructions and made 1,671,177 fewer stack references over the eight jobs. The unpadded counter run showed 7,553,532 fewer total instructions and 2,721,767 fewer user cycles. The sum gives each job one run and gives the larger inputs more weight. The three RAD projects accounted for 2,799,526 fewer cycles. The other five sum to 77,759 more. On musl the 10,798 extra branch misses alone would cost 276,429–377,930 cycles before overlap. The counter groups do not locate the extra misses. Block instrumentation and whole-process counters measure different things.

## Cold single-threaded compilation

The [official report](sweep/report.log) is within the 1% gate at all 64 comparisons of eight projects and eight placements. The slowest reads 1.0044 (`ctest220` without padding, whose main copies spread up to 1.20%). None needed a retest.

[wall.tsv](wall.tsv) has the absolute times. With equal project weights the candidate's throughput is **+0.237%**. It was faster in 49 of 64 comparisons and in the mean of six projects. All 24 RAD comparisons were faster, by 0.50%, 0.53% and 0.38% on average for `raddbg`, `radbin` and `lnk`. SQLite, its shell and c-testsuite gained 0.20%, 0.24% and 0.17%. Lua lost 0.09% and musl 0.02%. Those five are within what copies of one binary differ by.

[split.tsv](split.tsv) compares each head arm with the main arm beside it. The three RAD projects are faster in both halves, and also after the other compiler ran. For Lua, musl and c-testsuite the two halves disagree about the sign.

The first 46 comparisons ran in one session and the last 18, from `p2640-radbin` on, in another after a handoff. Both used the same directory, drivers and runner, which checks every file against the [manifest](sweep/manifest) at each hold. [run.log](sweep/run.log) covers both.

The [layout check](sweep/build.log) matched the page offsets of five of seven monitored functions on all pads. Both `wf_handle_directive` and `wf_warp_inactive_if` moved back by 256 bytes without padding and by 80 bytes modulo the page at every other placement. Pad 1584 moved the seven functions back a whole page as well. The [symbol addresses](proof/placement.tsv) come from `nm -n` on the 16 sweep drivers. Code placement remains a possible source of variation. The two pairings and the other-predecessor samples share the same drivers and host. The [tile and tail functions](proof/scan-positions.tsv) match page offsets at every pad.

The [first complete sweep](https://github.com/buster14a/buster-performance/tree/586e73f63cf76a55d5e9f5954a3025b5275a3874/docs/measurements/wavefront-byte-depths-2026-12-26) used the base before the expression changes and measured +0.214%, with 46 of 64 comparisons faster. All 24 RAD comparisons were faster there too.

## Correctness

The [build and self log](proof/gates5b-orig.log) shows a successful build including the QEMU checks and a failed combined self run. Both optimized-test executables for `atomic_rmw` hit the old harness's 30-second limit under concurrent load. The runner compared their empty outputs as equal. The ordinary suite caught a timeout of the Clang reference. I repeated the [ordinary values suite](proof/values.log) by itself with stock deadlines. All 230 units, 1,215 refusal rows, 65 tile targets and 39 feature macros passed. I also checked the [retained binaries and outputs](proof/atomic.log). The same Clang and optimized executables each exited zero in 31 ms in isolation with identical output including `threaded 1`. The other 212 pairs had identical, nonempty output. [PR 6488](https://github.com/buster14a/buster/pull/6488) contains the separate fixture and runner fixes. This measurement uses neither.

In a [second combined run](proof/gates5b-self-only.log) only the [Clang reference in the ordinary suite](proof/self-only-values.log) timed out. The [optimized suite](proof/self-only-output.log) gave all 213 matching nonempty pairs. A further CPU affinity trial was stopped before it finished.

The [combined self group passes](proof/gates-self-6488.log) with stock deadlines once PR 6488's fixes are merged in. That run built `58030c263` merged with `a148891dd`, which changes no compiler source, and ran `--only build,self` with QEMU required. All 213 optimized fixtures matched under the runner that also requires both programs to exit with 0.

The [other groups](proof/gates5b-rest.log) passed. The [local runner adjustment](proof/gate-time.diff) gave the [B2 sanitizer execution](proof/san_opt_b2_test.log) 480 seconds instead of 120, with all 40 inputs. Parent and candidate had identical objects for 1,837 units at each of `-O0` and `-O2`. One function at each level was outside the control-flow check. The ABI tests ran 41,964 pairings, covering 50 known signature discrepancies and no unexpected ones. The archive builds lack Git metadata. The [revision check](proof/revisions.log) compared the tracked files separately. [Style](proof/style.log) passed. The [module check](proof/modules-icf.log) used [the module table correction](proof/modules.diff) from the separate fixes branch.

The [original arithmetic and deferred slice checks](https://github.com/buster14a/buster-performance/tree/586e73f63cf76a55d5e9f5954a3025b5275a3874/docs/measurements/wavefront-byte-depths-2026-12-26) cover the same implementation. The current [compiled drivers](proof/drivers.sha256) and [instrumented builds](proof/variants.log) have their own results here. All 1,594 outputs of the two instrumented drivers agreed.

## Reproduction

For a fresh, complete run, set the owner, title and link for your session. The wall and split summary tools need all 64 comparisons. Use the repository's pinned Clang 23.1.4 and its `tools/ci/fetch-pinned.c wavefront` inputs. Run the following in a checkout of the tested commit, with `record` the absolute path of this directory and `inputs` the absolute path of the inputs. Use an absolute, new path for `work`. Set `base` to the parent drivers' directory and `base_sha` to the base commit in the manifest. The default linker was GNU ld 2.44. The official send and report commands assume access to the shared 9700X. The harness takes the host lock separately for each hold.

```sh
mkdir -p build
clang -O2 tools/wavefront/wf_bench.c -lm -o build/wf_bench
clang -O2 tools/wavefront/wf_gates.c -o build/wf_gates
build/wf_gates --arch vector --require-qemu --rad-system-headers --inputs "$inputs" --parent-cc "$base/buster-wf-cc" --parent-opt "$base/buster-wf-opt"
export BUSTER_SWEEP_BASE="$base_sha"
export BUSTER_SWEEP_CORPORA=sqlite3,shell,lua33,musl1336,ctest220,raddbg,radbin,lnk
build/wf_bench --sweep build "$work" "$inputs"
build/wf_bench --sweep send "$work" "$owner" "$title" "$link"
build/wf_bench --sweep report "$work"
clang -O2 -Wall -Wextra -Werror -Itools/wavefront "$record/src/wall.c" -lm -o /tmp/wf-times
clang -O2 -Wall -Wextra -Werror -Itools/wavefront "$record/src/split.c" -lm -o /tmp/wf-split
cp "$work/manifest" "$work/results/"
/tmp/wf-times "$work/results"
/tmp/wf-split "$work/results"
```

Return to the candidate source root for the local checks. Set `parent` to an absolute path to the parent sources, `candidate` to the directory containing the unpadded candidate driver and `tmp` to a new scratch directory. The local checks require Bash and GNU tools. Use a host that supports the target instructions.

```sh
set -eu
mkdir "$tmp"
bash "$record/src/count.sh" "$parent" "$PWD" "$inputs" "$tmp/count"
cmp "$tmp/count/base/driver-check" "$base/buster-wf-cc"
cmp "$tmp/count/head/driver-check" "$candidate/buster-wf-cc"
cmp "$tmp/count/base.tsv" "$record/pilot/base.tsv"
cmp "$tmp/count/head.tsv" "$record/pilot/head.tsv"
```

With GNU binutils 2.44, these commands extract the loop between the target and the backward branch, inclusive, in each unpadded binary. Use the same flags and linker for matching addresses.

```sh
objdump -d -Mintel --no-show-raw-insn --disassemble=wf_structure_tile "$base/buster-wf-cc" | sed -n '/ 510d10:/,/ 511028:/p' >"$tmp/base.txt"
objdump -d -Mintel --no-show-raw-insn --disassemble=wf_structure_tile "$candidate/buster-wf-cc" | sed -n '/ 510d50:/,/ 510fb5:/p' >"$tmp/head.txt"
cmp "$tmp/base.txt" "$record/proof/loop-base.txt"
cmp "$tmp/head.txt" "$record/proof/loop-head.txt"
```

The [local object comparison](src/count.sh) fixes date and time macros using the [local patch](src/parity.diff). Source paths can be embedded in the resulting objects. Compare the two arms from the same directory. The standard sweep and counter measurements use the original inputs and flags. The [fixture recheck](src/recheck.sh) takes a new output directory. Run it from the optimized value fixture directory retained by the original runner with `--keep-tmp`.

For the counter pilot build [observe.c](src/observe.c) with `clang -O2 -Itools/wavefront` and link with `-lm`. In a campaign directory containing `wavefront-inputs/`, unpadded drivers and a private output directory on tmpfs, set `BUSTER_CAMPAIGN_DIRECTORY` to the absolute path of that directory. The first line of each [pilot log](pilot/) specifies the command after the word `run`. Run each under the shared lock on the 9700X with CPU affinity set by `taskset -c 2`. The logs start inside the lock. The counted processes ran nine times per group. The official sweep sets the 1% gate on each placement.
