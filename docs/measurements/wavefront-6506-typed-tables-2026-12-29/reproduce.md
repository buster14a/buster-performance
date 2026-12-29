# Reproducing the offline counts and checks

Use a disposable build area. The compiler repository needs the [parent](https://github.com/buster14a/buster/tree/1c0dde194b39256dc6b379df161d38f92b5c9aca) in its history and the [candidate](https://github.com/buster14a/buster/tree/5ee58bdf08ddb3f89b95ab3cfe75473d46cdc5a4) checked out. Run these Bash commands from that checkout. Relative source paths in this guide are in Buster. Set `R` to this directory in buster-performance.

## Inputs and paths

The [environment](environment.txt) was a Linux x86-64 VM with AVX-512, using Clang 23.1.4 and the vector flags from the compiler. The standard [build and gate dependencies](https://github.com/buster14a/buster/blob/5ee58bdf08ddb3f89b95ab3cfe75473d46cdc5a4/docs/commands/wavefront.md) apply. The counter scripts also use GNU coreutils, binutils, awk and Git.

```bash
set -euo pipefail
export LC_ALL=C CC=clang BUSTER_TOOLCHAIN=path
export INPUTS=/workspace/wf-corpora
export WORK=/workspace/scratch/reproduce
export R=/path/to/buster-performance/docs/measurements/wavefront-6506-typed-tables-2026-12-29
export RUN=/workspace/scratch
export TMPDIR="$RUN"
mkdir -p "$RUN" "$WORK" "$RUN/src" "$RUN/report"
```

The offline inventory is the one from `build/fetch-pinned wavefront "$INPUTS"`. It includes the CI corpus with SQLite 3.53, musl 1.2.5 and generated headers, Lua 5.4.8, c-testsuite `5c7275656d751de0e68b2d340a95b5681858ed07` and RAD `5b0d5f67a46af5fffa52322e95a116dabf393103`. The gates also use the other inputs pinned in `src/buster/tools/ci/fetch-pinned.c`. Count only after they are available. The measurements used local copies. Keep the RAD tree prepared with the generated files used by `wf_gates` and create the `raddebugger/build` directory if needed. No input sources are redistributed here.

For the RAD build, the driver sees the [Debian 13 development packages](receipts/rad-packages.sha256) listed in [environment.txt](environment.txt) staged with `dpkg-deb -x` under `$RUN/rad-sysroot`. [Header hashes](receipts/rad-headers.sha256) are relative to its `usr/include`. A local `freetype2.pc` supplies the following output, in this order.

```text
-I/workspace/scratch/rad-sysroot/usr/include/freetype2 -I/workspace/scratch/rad-sysroot/usr/include/libpng16 -I/workspace/scratch/rad-sysroot/usr/include
```

`clang -print-resource-dir` was `/workspace/scratch/llvm/lib/clang/23`. The gates saw Clang 23 headers in their usual system location via a read-only mount in an offline namespace. Standard library link dependencies were provided locally. The counts used the explicit resource include directory and no system `/usr/lib/clang` directory. Leaving the gate mount in place during the count changed header discovery and the driver totals. Removing it reproduced the totals exactly. File-scope counts and object bytes agreed in both configurations. The three RAD counts use the same build hash and fixed date and time macros on every pass, including the unmodified driver. Source and manifest paths matter. A different absolute work path can change hash collisions in `wf_manifest_check_add` even when all outputs are identical. Keep it fixed across the arms in a comparison. The driver numbers here all use the same output layout.

## Source and counters

[The extractor](prototypes/reconstruct.sh) creates an empty source directory for each arm from Git. It checks the SHA-256 digest of the sorted SHA-256 manifest of `src/buster/compiler` and `src/tests/compiler/driver.c` taken together. `parent` and `qcheck` are the measured compiler revisions. The additional `cyclea`, `controlcert` and `qmutant` names apply patches to the candidate. The last two are deliberately instrumented or broken controls. The 75 parent files and 78 candidate files in this manifest reproduce both recorded digests when read from the pinned Git trees. The extractor also checks a digest after each patch, computed independently from the published source and patch text. Work on one arm at a time in each `WORK` directory. Use a fresh directory for a new run.

```bash
make_arm() {
    local arm=$1
    bash "$R/prototypes/reconstruct.sh" "$arm" "$RUN/src/$arm" >"$RUN/$arm.chain"
}
for arm in parent qcheck; do
    make_arm "$arm"
    bash "$R/count/run.sh" "$arm" "$RUN/src/$arm"
done
bash "$R/count/footprint.sh" parent qcheck >"$RUN/report/footprint.tsv"
bash "$R/count/tokens.sh" parent qcheck >"$RUN/report/tokens.tsv"
bash "$R/count/report.sh" "$RUN/report"
awk 'NR==1 || ($3=="FILE_SCOPE" && $4==90)' "$RUN/report/footprint.tsv" >"$RUN/report/coverage90.tsv"
for f in cost.tsv tokens.tsv coverage90.tsv objects.sha256; do
    diff -u "$R/work/$f" "$RUN/report/$f"
done
make_arm cyclea
bash "$R/count/run.sh" cyclea "$RUN/src/cyclea"
```

The output directory contains the full control-object manifest and per-symbol estimates. The sorted object manifest is hashed as `parent.objects` in [objects.sha256](work/objects.sha256). The uninstrumented RAD build and both instrumented builds have separate objects for comparison. Token probes add a single print of the compiler's `total_tokens` statistic after `wf_compile_memory`. Its batch invocation count includes work on preambles.

### Intermediate trees and work probes

[The source graph](experiments/arms.tsv) starts at the same parent. The full graph also reconstructs the candidate through intermediate steps. It includes deliberately incomplete attempts and fault injections. Use this path to reproduce individual experiments and to add the probes to the previous run.

```bash
bash "$R/experiments/verify.sh" >"$RUN/trees.tsv"
diff -u "$R/receipts/reconstructed.tsv" "$RUN/trees.tsv"
experiment() {
    local arm=$1
    bash "$R/experiments/reconstruct.sh" "$arm" "$RUN/src/$arm" >"$RUN/$arm.chain"
}
experiment tableprobe
RAD_ONLY=1 COUNTERS=trace bash "$R/count/run.sh" tableprobe "$RUN/src/tableprobe"
bash "$R/count/census.sh" >"$RUN/report/initializers.tsv"
for arm in parentprobe offprobe auditfinal auditcert; do
    experiment "$arm"
    COUNTERS=work bash "$R/count/run.sh" "$arm" "$RUN/src/$arm"
done
for arm in cycleb cyclec cycled; do
    experiment "$arm"
    bash "$R/count/run.sh" "$arm" "$RUN/src/$arm"
done
bash "$R/count/experiments.sh" "$RUN/report"
for f in control-objects.sha256 objects.sha256 initializers.tsv work.tsv; do
    diff -u "$R/work/$f" "$RUN/report/$f"
done
```

The [initializer census](work/initializers.tsv) sums visits to each object. An object can span multiple tiles. The four probes target the parent, `offclean`, `prtest` and `qfinal`. The latter two test-driver changes on the way to `qcheck` leave the production sources and estimates unchanged. These probes are independent of the instruction counts. The [experiment report](work/experiments.tsv) includes only trees that have an assembly histogram in `WORK`. To add a row, extract it with `experiment NAME`, run `bash "$R/count/run.sh" NAME "$RUN/src/NAME"` and regenerate the report. Earlier attempts can fail later correctness checks. They are unsuitable for production.

The packaged scripts reproduced both principal estimates, per-function reports, coverage, token totals, object manifests, review traces, the signature mutation and the pairing experiment in a clean run. Traversal verified all 177 source manifests. The other historical estimates were regenerated from the original counter files. The full set of 148 trees was not recompiled for this check.

## What the estimator counts

1. [run.sh](count/run.sh) reads the compiler's `buster-wf compile` flags and host flags, emits one `-O3 -S -fverbose-asm` file and links an untouched binary. [blocks.c](count/blocks.c) splits Clang's assembly at labels, calls, jumps and returns. Each block has a static mnemonic count. A conditional branch counts once irrespective of which successor runs. Branches include calls and returns. The vector column counts mnemonics beginning with `v`. Gather counts are separate and included in that column.
2. The instrumented binary increments a mapped counter at each block entry, preserving condition codes and the SysV red zone. [stage.sh](count/stage.sh) additionally uses the engine's own stage state with a minimal replacement for the counter-reading routine. It checks the generated calling convention, stage slot and `FILE_SCOPE` number. This build counts only blocks entered in that stage. The whole-driver binary runs without that stage switch. Never subtract stage counts from driver counts as though both used identical instrumentation.
3. [summarize.sh](count/summarize.sh) multiplies the observed entry counts by the original static weights. It excludes instrumentation, compiler-generated alignment directives, code outside the assembly unit, libc and kernel work. This is a relative estimate for the test driver. It does not model branch prediction, micro-ops, fused operations, vector lane cost, cache or TLB behavior. An inlined helper is charged to its assembly function.
4. [footprint.sh](count/footprint.sh) adds zero-size labels to the untouched assembly. It checks the original counter map, instrumented assembly and linked `.text` for byte identity. Each block is ranked by dynamic instruction contribution, breaking ties by block number. It stops at 90%, 99% and 100% of each observation. The report sums static spans and unique 64-byte lines, with the largest count for any line index modulo 64. This is an address-set description. It has no time window and cannot predict a miss rate.
5. The RAD commands compare complete objects against the untouched parent. [controls.sh](count/controls.sh) compares all 1,591 SHA-256 entries. [report.sh](count/report.sh) rechecks those identities, recomputes both stage and driver totals from the per-function rows, and emits the summary tables.

## Differential and negative controls

Build `buster-cc`, `buster-opt` and `buster-wf` at both source revisions. The commands below assume `$RUN/base` contains the parent's drivers built with the same vector settings. In the corresponding checkout, `wf_gates --only build --arch vector --inputs "$INPUTS" --tmp "$RUN/base" --keep-tmp` creates that directory. Use the candidate checkout for the remaining commands.

```bash
mkdir -p build
clang -O2 -Wall -Wextra -Werror src/tests/compiler/gates.c -o build/wf_gates
pair=(--inputs "$INPUTS" --keep-tmp --require-qemu
      --parent-cc "$RUN/base/buster-cc" --parent-opt "$RUN/base/buster-opt")
build/wf_gates --arch vector --tmp "$RUN/cert" "${pair[@]}"
build/wf_gates --arch v3 --linker clang --tmp "$RUN/cv3" "${pair[@]}"

p="$RUN/base"
q="$RUN/cert"
bash "$R/checks/grid.sh" "$p" "$q" "$RUN/grid"
bash "$R/checks/constraints.sh" "$p" "$q" >"$RUN/report/constraints.tsv"
for k in enums pragmas records protos; do
    bash "$R/checks/batch-$k.sh" "$p/buster-wf" "$q/buster-wf" >"$RUN/report/$k.log"
done
bash "$R/checks/pipe.sh" "$WORK/stat/parent" "$WORK/stat/qcheck" >"$RUN/report/pipe.tsv"
bash "$R/checks/mutations.sh" "$RUN/mutants" >"$RUN/report/signature-mutation.log"
trace="$RUN/mutants/controlcert-cc"
bash "$R/checks/reviews.sh" "$p" "$q" "$trace" >"$RUN/report/reviews.log"
bash "$R/checks/traces.sh" "$trace" >"$RUN/report/traces.log"
"$WORK/stat/qcheck" --test
```

[The grid](checks/grid.txt) gives the generator, inclusive seed range and number of rows. The grid has 2,246 generated inputs per driver. The aggregate files are `$RUN/grid/cc.tsv` and `$RUN/grid/opt.tsv`. Compare these against the [cc](receipts/grid-cc.tsv) and [opt](receipts/grid-opt.tsv) receipts. The runner compares each complete parent and candidate object at the driver default, 256, 511, 4096 and 49152, then checks each nondefault result against the same revision's default. It executes each default object and a Clang reference with the same harness. The control object SHA-256 is that of the candidate at the default tile size. The diagnostic runner checks acceptance or rejection at the default, 16 and 256, in ordinary and unity mode. It requires a diagnostic, status 1 and no object for a rejection. The invalid examples are outside the object-identity contract.

`controlcert` reports actual path selection. `DROP_REFRESH`, `DROP_DATA` and `DROP_KINDS` are source-probe controls that deliberately remove one guard at a time. None of the three exists in the candidate. A separate `qmutant` driver deliberately changes a signature word. The script requires the comparison to fail for that reason. Use the original release drivers for object comparisons.

## Synthetic work estimates

```bash
bash "$R/count/wide.sh" qcheck >"$RUN/report/wide.tsv"
SUITE=matrix ROWS=512 SEEDS='0 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 32 48 64 80 96 112 128 144' \
    bash "$R/count/wide.sh" qcheck cyclea cycleb cyclec cycled >"$RUN/report/periods.tsv"
diff -u "$R/work/periods.tsv" "$RUN/report/periods.tsv"
for n in 65 512; do
    SUITE=queue ROWS=$n SEEDS='0 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 24 32 40 48 56 63' \
        bash "$R/count/wide.sh" qcheck >"$RUN/report/queue-$n.tsv"
done
```

These controls show both favorable and unfavorable shapes. The generator is deterministic and the runner requires the unstripped Wavefront objects to match each other and execute like the Clang control. The seeds are fixed stress cases, with equal weight per pair when reporting a median. They do not model the distribution of any particular application.
