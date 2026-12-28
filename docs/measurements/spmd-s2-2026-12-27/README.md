# S2 on the Ryzen 7 9700X

[Issue #6126](https://github.com/buster14a/buster/issues/6126) asks how many registers to use for a gang without reductions, what K-Gang spends ordering blocks and building masks, and how compiled loops compare with clang. These tests use `buster-opt` and the S2 clauses on the [S0 loops](../spmd-s0-2026-12-22). All timings ran on benchpress, pinned to CPU 2 under `exclusive.sh`.

## Width decision

[The rule posted before timing](https://github.com/buster14a/buster/issues/6126#issuecomment-8129687145) compares each width's worst ratio to clang on axpy and clamp, at 4,096 elements and over lengths 1 through 256. The lower worst ratio wins. Within 2% one register wins if it passes the 1.10 limit everywhere. If both miss, keep tuning and report it.

**Use two registers.** For `znver5` the worst ratio across these four comparisons was 1.0795 with two registers and 1.5556 with one. Both results are for the explicit widths. The separately linked default had a worst ratio of 1.0798. Sum, the other loop clang vectorized, peaked at 1.0511 for the default.

| Kernel | Elements | clang cycles/call | One/clang | Two/clang | Default/clang |
| --- | --- | ---: | ---: | ---: | ---: |
| axpy | 1–256 | 18.87 | 0.8280 | 0.8074 | 0.8092 |
| axpy | 4,096 | 306.67 | 1.2856 | 1.0795 | 1.0798 |
| clamp | 1–256 | 19.17 | 0.8064 | 0.7837 | 0.7836 |
| clamp | 4,096 | 257.17 | 1.5556 | 1.0181 | 1.0446 |
| sum | 1–256 | 21.16 | | | 0.7299 |
| sum | 4,096 | 162.95 | | | 1.0511 |

For `x86-64-v4`, the worst ratios on axpy and clamp were 0.7467 with two registers and 1.0175 with one. The default's worst ratio on the three vectorized loops was 0.7589. The [clang optimization remarks](results/clang-remarks.txt) show four interleaved vectors of eight lanes here and four vectors of sixteen on `znver5`. Adding `-Rpass=loop-vectorize -Rpass-missed=loop-vectorize` reproduced the clang objects byte for byte. Buster emitted identical kernel objects on the two targets.

| Kernel | Elements | clang cycles/call | One/clang | Two/clang | Default/clang |
| --- | --- | ---: | ---: | ---: | ---: |
| axpy | 1–256 | 24.74 | 0.6334 | 0.6200 | 0.6286 |
| axpy | 4,096 | 599.64 | 0.6401 | 0.5515 | 0.5505 |
| clamp | 1–256 | 20.10 | 0.7625 | 0.7467 | 0.7456 |
| clamp | 4,096 | 389.88 | 1.0175 | 0.7037 | 0.6726 |
| sum | 1–256 | 20.34 | | | 0.7589 |
| sum | 4,096 | 310.79 | | | 0.5494 |

[The first exploratory run](results/exploratory.tsv) at one placement had a 1.1904 ratio for two registers on long clamp. K-Gang then kept the endpoint for whole gangs invariant, removing the second induction variable. The table covers all four placements after that change. The exploratory run is separate.

The dot products show the effect of allowing a change of order. Plain clang keeps them serial under these flags. The S2 code accumulates by lane, combines in halves and adds the initial value last. Its fused and unfused dot products took 263.02 and 266.01 cycles per long call. Neither enters the width decision or the limit on loops clang vectorizes.

## Reproducing the loop measurements

Use clang 23.1.4 and set `BUSTER` to an absolute path to the release optimizing driver. The [build](build.sh) compiles [the loops](src/loops.c) with clang at `-O3` and Buster at `-O2 --opt-verify --opt-strict`, targeting each of `znver5` and `x86-64-v4` separately. The one- and two-register arms use 16 and 32 lanes of 32 bits. The [width reports](results/widths.txt) show the default widths too. The byte sum takes four registers of 32-bit accumulators. The [addresses](results/places.tsv) move each kernel by 0, 16, 32 and 48 bytes. [Checksums](results/sha256.txt) cover the objects and executables.

```sh
bash build.sh "$OUT" znver5 x86-64-v4
# On benchpress, set EXCLUSIVE_OWNER, EXCLUSIVE_TITLE and EXCLUSIVE_LINK.
for arch in znver5 x86-64-v4; do
    for pad in 0 16 32 48; do
        ~/buster-fast-bench/exclusive.sh timeout 110 taskset -c 2 "$OUT/$arch/t$pad" "$arch.$pad.1" >> "$arch.tsv"
        sleep 1
    done
done
python3 report.py results/znver5.tsv results/x86-64-v4.tsv
```

[The harness](src/bench.c) checks answers at 0 through 300 before measuring. A pinned `perf_event_open` counter measures user cycles around complete calls. Short calls rotate between eight windows. Each length runs 2,048 times in succession, so the resulting cycles per call are the arithmetic mean across lengths. Long calls use one window in L1 and run 8,192 times. Buffers are 64-byte aligned. Each arm gets one warm-up round followed by nine recorded rounds, shuffling arm order each round. The report takes the median at each placement, then the geometric mean across placements. The raw columns are target.pad.repeat, kernel, length, arm, round and cycles per call. The fixed-length protocol doesn't predict a shuffled sequence of lengths or misaligned buffers.

## Ordering and masks

[The instrumenter](instrument.py) operates on two private copies of [67e5a3d05](https://github.com/buster14a/buster/commit/67e5a3d0505f0f263858110b31a19dada78c30a9). The first copy times `wf_gang_region` from entry through replacement of the function. The second also times the block and edge checks in `wf_gang_order`, both calls of `wf_gang_masks` and every call of `wf_gang_edge`. The latter includes writing the mask rows. Cost inside these intervals is an estimate of the sequential work. It doesn't estimate the speedup of a parallel implementation.

[The input generator](profile.py) repeats the five kernels and a branch-heavy loop with a continue 240 times each. The order and masks depend on the shape of the function, so each row below summarizes 240 distinct compilations in the same translation unit. The measurements use fenced TSC ticks. Subtract the median back-to-back stamp cost once per interval, take the median across copies, then divide the combined median by the median from the whole-only build. The median of a sum can differ from the sum of the medians. These ticks are separate from the user cycles in the loop measurements.

```sh
bash profile.sh "$OUT" "$BUSTER_REPO" 67e5a3d0505f0f263858110b31a19dada78c30a9
cd "$OUT"
for mode in whole split; do
    ~/buster-fast-bench/exclusive.sh timeout 110 taskset -c 2 "./probe-$mode" -O2 -march=znver5 --opt-strict -c profile.c -o "$mode.o" > "$mode.tsv"
    sleep 1
done
cmp whole.o split.o
```

Run `python3 profile.py results/whole.tsv results/split.tsv` from this record. The raw columns are source line, body blocks, register groups, empty interval, total, number of inner intervals, order, entry masks and edges. [Probe checksums](results/probe-sha256.txt) identify the builds, input and outputs.


| Kernel | Blocks | Groups | K-Gang ticks | Order | Entry masks | Edge masks | Combined | Share |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| axpy | 1 | 2 | 4,066 | 38 | 114 | 76 | 228 | 5.61% |
| clamp | 7 | 2 | 4,522 | 152 | 114 | 76 | 304 | 6.72% |
| dot | 1 | 4 | 5,548 | 38 | 114 | 76 | 266 | 4.79% |
| dot2 | 1 | 4 | 5,548 | 38 | 114 | 76 | 266 | 4.79% |
| sum | 1 | 4 | 4,598 | 38 | 114 | 76 | 266 | 5.79% |
| mask | 8 | 2 | 9,272 | 152 | 114 | 874 | 1,140 | 12.30% |

The empty interval was 38 TSC ticks. The shortest intervals are near the counter's resolution. Interpret the shares as estimates. The eight-block example spends most of its measured sequential time forming edge masks, even with only one more block than clamp. The cost of the edge also depends on whether the branch can be folded and whether masks must be combined. The two instrumented drivers wrote [byte-identical objects](results/probe-sha256.txt).

### After the reload fix

I repeated the probes at [85f0398ba](https://github.com/buster14a/buster/commit/85f0398ba1c646fdfa660b9a126b6be389900428). The whole and split probes produced [the same object](results/85f0398ba/sha256.txt) as the first pair. The empty interval was 38 ticks again. The same commands apply with the revision above and `results/85f0398ba/{whole,split}.tsv`.

| Kernel | Blocks | Groups | K-Gang ticks | Order | Entry masks | Edge masks | Combined | Share |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| axpy | 1 | 2 | 4,180 | 76 | 76 | 76 | 228 | 5.45% |
| clamp | 7 | 2 | 4,674 | 152 | 114 | 76 | 342 | 7.32% |
| dot | 1 | 4 | 5,852 | 76 | 114 | 76 | 266 | 4.55% |
| dot2 | 1 | 4 | 5,852 | 76 | 114 | 76 | 266 | 4.55% |
| sum | 1 | 4 | 4,788 | 76 | 114 | 76 | 266 | 5.56% |
| mask | 8 | 2 | 9,614 | 152 | 76 | 874 | 1,102 | 11.46% |

### After preserving additional uses

I repeated the probes at [e17089627](https://github.com/buster14a/buster/commit/e1708962711d447d864e6b903b16fbe584eeacaa), the last revision here to change `gang.c`. Each probe compiled 1,440 loops. The [objects matched](results/e17089627/sha256.txt) each other and the earlier probes. The empty interval was 38 TSC ticks. Run `python3 profile.py results/e17089627/{whole,split}.tsv` to reproduce the table.

| Kernel | Blocks | Groups | K-Gang ticks | Order | Entry masks | Edge masks | Combined | Share |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| axpy | 1 | 2 | 4,104 | 76 | 114 | 76 | 228 | 5.56% |
| clamp | 7 | 2 | 4,674 | 152 | 76 | 76 | 304 | 6.50% |
| dot | 1 | 4 | 5,700 | 76 | 114 | 76 | 266 | 4.67% |
| dot2 | 1 | 4 | 5,738 | 76 | 114 | 76 | 266 | 4.64% |
| sum | 1 | 4 | 4,788 | 76 | 114 | 76 | 266 | 5.56% |
| mask | 8 | 2 | 9,576 | 152 | 114 | 836 | 1,102 | 11.51% |

## Revisions and checks

The timings use [the S2 implementation at 67e5a3d05](https://github.com/buster14a/buster/commit/67e5a3d0505f0f263858110b31a19dada78c30a9). After changes to source checks and wraparound handling, I rebuilt the loops with the release driver from [85fb55d88](https://github.com/buster14a/buster/commit/85fb55d88688c2d8a9d30f345a36851a6fca1f09). All eight objects, eight executables and six width reports matched. The release driver used clang 23.1.4 and the repository's `vector` host flags. Its SHA-256 was `796e822b604bab723facc17fc050e9312feb814388076f55d1cea4067a3df5a6`. The release `buster-cc` executable at that revision and at [the base](https://github.com/buster14a/buster/commit/cf909682887d535949ffbbbdb3a165c6acef3acd) had the same SHA-256, `afa490c98260d26ffcb02f3cb7920a5fa7ee4eb2137977506bc03c3e7b55132a`.

After the [review fixes at 85f0398ba](https://github.com/buster14a/buster/commit/85f0398ba1c646fdfa660b9a126b6be389900428), I rebuilt the release drivers from the committed tree with the same clang and host flags. The `buster-opt` SHA-256 was `f84850896a3e10c4f1d8d3a57cf297e5e42869b843316ac293b6c214a1f01aba`. All 22 entries in [the loop hashes](results/sha256.txt) still matched. `cmp` found no difference in any of the eight objects or eight linked binaries against the files used for timing, or in `buster-cc` against the base. The [tree, fold and index checks](#extra-native-checks) on this revision reproduced [the original output](results/qualification.txt) byte for byte.

The [9f9d65656 release](https://github.com/buster14a/buster/commit/9f9d6565603db2c2cecad6f23fcd996ee4eecf3c) used the same compiler and flags. `buster-opt` had SHA-256 `e7bfe28936e5b3999f7f17b086b6e94b40af85db6e6e0d2b0f9f9c38968e71a7`. All 22 timed objects, executables and width reports matched their original files with `cmp`. The base and head releases of `buster-cc` still matched byte for byte. [Gate excerpts](results/builds-9f9d65656.txt) give the revisions and hashes.

The first run timed out during `wf_opt_b2_test_san --exec --inputs 40` after 120 seconds. It had reported 34,131 native matches with zero differences. I reran `--only san,cxx,calls` with the same binaries, input counts and time limits. I used `taskset -c 0,2,4` for the retry so the three CPUs had separate L2 caches. The sanitizer gate passed, including B2 execution, leak detection and fault injection. The SPMD gate also passed separately under ASan and UBSan and on the AVX2 host build.

Check the files created by the commands above from the output directory, using the absolute path of this record for `RECORD`.

```sh
sha256sum -c "$RECORD/results/sha256.txt"
sha256sum -c "$RECORD/results/probe-sha256.txt"
```

### Extra native checks

[The check script](qualify.sh) uses the [S2 fixtures](https://github.com/buster14a/buster/tree/85fb55d88688c2d8a9d30f345a36851a6fca1f09/src/samples/compiler/opt/spmd) from the compiler checkout. It changes the explicit width and the oracle's lane count together, and extends the dense set of lengths through 257. It compiles the scalar tree and integer oracles with clang, UBSan, vectorization disabled and contraction off.

- All 150,640 tree comparisons passed at 4, 8, 16, 32 and 64 lanes, seven optimization levels and both targets. Each build reported the requested width for all eight loops. As a sensitivity check, substituting serial accumulation for the 16-lane implementation failed 1,757 of 2,152 comparisons, including cancellation.
- [Integer folds and stepped loops](src/folds.c) matched [serial execution](src/folds_check.c) in 66,000 checks per target. The tests vary element and gang widths, sparse and empty masks, multiple last writes, paired ascending and descending loops and the index after each loop.

[Results](results/qualification.txt) were recorded on a native AVX-512 host, independently of timing on the 9700X. From the record directory with absolute paths for the release driver and Buster checkout, run

```sh
BUSTER="$BUSTER" bash qualify.sh "$OUT/check" "$BUSTER_REPO"
```

### Floating-point operation audit

[The check](src/fenv_rows.c) enumerates the IR instructions and compares the classification against a list of names, independently of opcode ranges. It finds 13 scalar operations in 95 opcode slots, three x86 operations in 25 and 46 vector operations in 220. The scalar x86 cases are square root and the two conversions to integer that use the rounding mode. Loads, shuffles, moves between register classes and bitcasts don't perform arithmetic. A floating comparison that produces a mask does.

[All 150 examples passed](results/fenv_rows.txt). The check covers a scalar row for each of the 16 scalar or x86 operations and all legal vector lengths for each of the 46 vector operations. `cmpps` and `cmppd` return 128-bit vectors. Wider comparisons return masks and are checked separately. For each example the test writes marked IR, reads back the version 6 binary, checks both marks and requires the verifier to accept it. Clearing only the operation's mark must fail at that row with a floating-point flag error. Clearing the function mark as well must restore acceptance.

Run from the Buster checkout with the same clang and host flags as the release build.

```sh
mapfile -d '' -t flags < <(BUSTER_HOST_ARCH=vector ./build.sh print-host-flags)
clang "${flags[@]}" -Isrc -O1 -g0 -Wall -Wextra -Werror -Wno-unused-function \
    "$RECORD/src/fenv_rows.c" -lm -o "$OUT/fenv-rows"
"$OUT/fenv-rows"
```

### Conversions, masks and the floating-point environment

[Three more loops](src/mixed.c) compare all outputs, including untouched bytes, with a UBSan-checked serial copy. The first converts unsigned 64-bit input to double, divides under a mask, then converts back. The second uses all six comparisons on inputs including both signs of zero, infinities and NaNs. The third uses nested branches, a continue and multiple updates to the same sums and last value. Each run covers lengths 0 to 335 for six sets of inputs. All [423,360 comparisons](results/mixed.txt) passed. Every compilation reported the requested width for all three loops.

[The operations fixture](https://github.com/buster14a/buster/blob/85f0398ba1c646fdfa660b9a126b6be389900428/src/samples/compiler/opt/spmd/ops.c) includes a store between the loads of a potential min/max and a tail-recursive function that uses the two halves of a union. [The oracle](https://github.com/buster14a/buster/blob/85f0398ba1c646fdfa660b9a126b6be389900428/src/samples/compiler/opt/spmd/ops_check.c) checks the results at lengths 0 through 131. Each of the [14 configurations](results/ops.txt) reported nine vector loops. Two more functions use `FENV_ACCESS ON`. In all four rounding modes, ordinary integer division preserved the incoming status flags, including pre-raised invalid and underflow. The explicit vectors raised divide-by-zero and inexact and rounded the additions as requested.

Run with absolute paths for the release driver and Buster checkout, from this directory on a native AVX-512 host.

```sh
BUSTER="$BUSTER" bash mixed.sh "$OUT/mixed"
BUSTER="$BUSTER" bash ops.sh "$OUT/ops" "$BUSTER_REPO"
```

### Release and integration builds

[Gate excerpts and hashes](results/builds.txt) use the default vector host on x86-64 Linux. The full run uses the ordinary 14 gates with the pinned inputs, Clang 23.1.4 and QEMU. The parent drivers were built at `cf909682887d535949ffbbbdb3a165c6acef3acd`. The two inventory comparisons covered 1,837 objects each. The SPMD fixture ran separately against the ASan/UBSan optimizing driver with leak detection and against an AVX2 host build.

```sh
clang -O2 -Wall -Wextra -Werror src/tests/compiler/gates.c -lm -o build/wf_gates
build/wf_gates --arch vector --require-qemu --inputs "$INPUTS" \
    --parent-cc "$BASE/bin/buster-cc" --parent-opt "$BASE/bin/buster-opt" \
    --tmp "$OUT/gate" --keep-tmp
```

I also compiled these local merge trees of S2 (`85f0398ba`) with main (`560d650c9f636f49f7e87ac10687f62c8c5779d1`) and [#6525](https://github.com/buster14a/buster/pull/6525) (`a53284bb0384bb388ecc1e658fa6601bd51ae163`). These are separate compatibility checks. All three builds used the optimizing driver's flags with host optimization reduced to `-O0` for the checks, and passed the SPMD fixture. The release `buster-cc` built on main matched the one built on main plus S2. Both used the ordinary host optimization flags.

| Merge | Tree |
| --- | --- |
| S2 with main | `621d176bb7c576e4795bc6a3f877f1e2595f150b` |
| S2 with #6525 | `167596b373a9b76d7ca4f93c82d0b2f86e1c5c59` |
| All three, either merge order | `9609c85a7841db6f711f461394848587454a7612` |

For [9f9d65656](https://github.com/buster14a/buster/commit/9f9d6565603db2c2cecad6f23fcd996ee4eecf3c), the same SPMD gate also passed on each of these local merges with main (`703deb72c2ab403a902c382efd7ca4311764371c`) and [#6525](https://github.com/buster14a/buster/pull/6525) (`814cf3b4d0090c1ae90c91056972d13475e7f842`). These checks use the same host optimization setting of `-O0`.

| Merge | Tree |
| --- | --- |
| S2 with main | `37921f9cf8d7619c7a9cb30466d6ffcf60063a03` |
| S2 with #6525 | `900bb214cfbdc31f244ceded53ac8b5739a23795` |
| All three, either merge order | `fad41c9c2dd54572228e1b5ca2f9eb749a19a74b` |

### Reload through a possible alias

[The store in this test](src/reloads.c) can target either input or a separate buffer. Each iteration first saves two values, writes through a third pointer and then selects a reloaded value by comparing the saved ones. A conditional store and a continue precede the second select. Every iteration accesses only its own index, so the independence rule holds even when the pointers alias.

On [the reviewed revision](https://github.com/buster14a/buster/commit/f3979ef25889ff2ceb9b496e6d9fbdc139e754f1), `-O2 -march=x86-64-v4` at 32 lanes [failed with a single element](results/reloads-before.txt) for signed and unsigned 32- and 64-bit inputs. The first select used an integer minimum of the old values. At `85f0398ba`, all [329,280 full-buffer comparisons](results/reloads.txt) passed. There are eight element types, three alias choices and lengths 0 to 195 for each combination of width, target and optimization level. The script checks the reported width on all eight loops before comparing their outputs with clang under UBSan.

```sh
BUSTER="$BUSTER" bash reloads.sh "$OUT/reloads"
```

### Gathered pointers and products with other uses

[Two loops](https://github.com/buster14a/buster/blob/9f9d6565603db2c2cecad6f23fcd996ee4eecf3c/src/samples/compiler/opt/spmd/reuse.c) use a gathered address as data and a product as the last value of a loop. The first loop checks all the saved addresses and the pointer returned by the function. The second uses numbers for which the product and sum are exact with or without fusion. A failure sets bit 0 for the pointer or bit 1 for the product.

With the [old driver](https://github.com/buster14a/buster/commit/85f0398ba1c646fdfa660b9a126b6be389900428) at 16 lanes, [the failure bits](results/reuse-before.txt) were 1 with contraction off and 3 with fast contraction. In e17089627 K-Gang counts uses that save a value at its home before dropping any instruction. A gather can still use the base and index directly when a store needs the pointer too. [All 210 builds](results/reuse.txt) reported the requested width on both loops and passed against the serial UBSan oracle at lengths 0 to 131, for 55,440 loop comparisons.

### Function rollback and the installed header

[The rollback check](fallback.sh) puts a sum and a byte copy in the same function in both orders. At length three the serial sum of `2^25, -2^25, 1` is one and the eight-lane tree gives zero. With a stride of two, the indexed byte access forces the whole function back to serial, or fails compilation when the sum uses `_Gang(8)` or `_Strict`. The control uses contiguous bytes. [Across 84 builds](results/fallback.txt), 40 ran both loops at eight lanes, 16 ran both serially and 28 were rejected. All runnable cases checked both the sum and the full output buffer against the expected values.

[The installation check](install.sh) runs outside the checkout through a symlink to the driver, with `spmd.h` under the installation prefix. Both optimization levels passed. [The log](results/install.txt) also shows that `-I` and `-isystem` take priority. With `-nostdinc` the implicit include fails as expected, and the explicit one works.

### Checking helpers before inlining

[The valid helper fixture](https://github.com/buster14a/buster/blob/9f9d6565603db2c2cecad6f23fcd996ee4eecf3c/src/samples/compiler/opt/spmd/helper.c) includes calls on both sides of a definition and a shared leaf. At e8e55c894 a direct call cached during ordinary lowering requested a body while the draft checker had inlining disabled. Compiling case zero at `-O2 -march=znver5` crashed. UBSan reported an offset from a null pointer in `wf_inl_callee`. At [9f9d65656](https://github.com/buster14a/buster/commit/9f9d6565603db2c2cecad6f23fcd996ee4eecf3c), the checker resolves calls in a separate table. The usual direct-call path is unchanged.

[The diagnostic script](diagnostics.sh) compares each rejection byte for byte with the default `-O0` diagnostic. It also links and runs both positive controls in every configuration. The 69 direct cases and 44 helper cases cover seven optimization levels with and without `-fno-inline`. [The 1,582 rejections](results/diagnostics.txt) all matched and the 28 positive controls passed. The columns give the fixture, level, inlining option, rejection count and SHA-256 of the concatenated diagnostics.

Use a clean output directory and absolute paths. For the failure bits, use `BUSTER_OLD` from 85f0398ba and the same new fixture as the passing run.

```sh
BUSTER="$BUSTER_OLD" bash reuse.sh "$OUT/before" "$BUSTER_REPO" before
BUSTER="$BUSTER" bash reuse.sh "$OUT/after" "$BUSTER_REPO"
BUSTER="$BUSTER" bash fallback.sh "$OUT/fallback"
BUSTER="$BUSTER" bash install.sh "$OUT/install" "$BUSTER_REPO"
BUSTER="$BUSTER" bash diagnostics.sh "$OUT/diag" "$BUSTER_REPO"
```

### Compiler throughput builds

The [sweep manifest](results/sweep-9f9d65656.txt) records both revisions, the eight corpora, the 16 release driver hashes and the input hash. The harness names the executables `buster-cc` on disk even when the selected driver is `buster-opt`. [Placement checks](results/placements-9f9d65656.txt) found eight distinct page offsets per tracked function on each side. The base and head layouts differ at some corresponding placements. The raw log interleaves those warnings with the address table. Read all eight placements together. The separate 1% compiler-throughput test still needs the 64 cells on the 9700X and any retests selected by the harness. The compiled-loop cycle ratios above measure execution of the generated code.

```sh
BUSTER_SWEEP_DRIVER=buster-opt \
BUSTER_SWEEP_CORPORA=sqlite3,shell,lua33,musl1336,ctest220,raddbg,radbin,lnk \
    build/wf_bench --sweep build build/sweep-6126-l "$INPUTS"
```
