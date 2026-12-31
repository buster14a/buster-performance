# Reproducing the two integrations

Use the [original environment and pinned inputs](../reproduce.md#inputs-and-paths). The earlier guide also defines the estimator, its exclusions and the individual counters. Use an x86-64 AVX-512 Linux host with Clang 23.1.4. Keep each experiment in a disposable directory outside any Git checkout. Run these commands in Bash in a full Buster checkout of `274a22c740590efd27969b07e659c86f39d95d69`, with the commits in [sources.tsv](variants/sources.tsv) and `121f20e2c` available. Set `R` to the **parent** of this directory in buster-performance.

```bash
set -euo pipefail
export CC=clang BUSTER_TOOLCHAIN=path LC_ALL=C
export RUN=/workspace/scratch INPUTS=/workspace/wf-corpora
export R=/path/to/buster-performance/docs/measurements/wavefront-6506-typed-tables-2026-12-29
export X="$R/integrated" TMPDIR="$RUN"
mkdir -p "$RUN"
bash "$X/variants/verify.sh" >"$RUN/verified.tsv"
diff -u "$X/variants/verified.tsv" "$RUN/verified.tsv"
WORK="$RUN/tip" bash "$X/pair.sh" tip
WORK="$RUN/tip3" bash "$X/pair.sh" tip3
```

[The extractor](variants/reconstruct.sh) checks a SHA-256 digest of the sorted file hash manifest of `src/buster/compiler` and `src/tests/compiler/driver.c`. Each patch is independent and applies to its row's public commit. The first eight rows are unmodified. `pair.sh` uses the label `parent` in each work directory, including for `parent3` in `tip3`. Preserve the work paths for exact counts. A different manifest path can change whole-driver hash-table work on small batches. Keep the same path for both revisions of each pair. The source extractor and probes can run anywhere. See [the earlier guide](../reproduce.md#what-the-estimator-counts) for the comparison with uninstrumented objects, header paths, and how the footprint check verifies the linked code.

## Prototype runs

[estimates.tsv](estimates.tsv) has one row per instrumented stage per tree. [work.tsv](work.tsv) uses source counters in five separate probe builds. The directory in the first column identifies the working path. The smaller `tipx` and `tipy` runs reused the `tip` control hashes. Each is a separate working directory. Count one arm at a time in each. The two tables can be reproduced with the following commands after the paired runs.

```bash
for group in tipx tipy; do
    mkdir -p "$RUN/$group/offline" "$RUN/$group/stat"
    cp "$RUN/tip/offline/parent.objects" "$RUN/$group/offline/"
    cp "$RUN/tip/stat/"parent-*.o "$RUN/$group/stat/"
done
run_variant() {
    local group=$1 name=$2 counters=$3
    local tree="$RUN/$group/src-$name"
    bash "$X/variants/reconstruct.sh" "$name" "$tree"
    WORK="$RUN/$group" COUNTERS="$counters" bash "$R/count/run.sh" "$name" "$tree"
}
while read -r group name; do
    run_variant "$group" "$name" assembly
done < <(awk '$3=="FILE_SCOPE" && $2!="parent" && $2!="tfields"{print $1,$2}' "$X/estimates.tsv")
while read -r group name; do
    run_variant "$group" "$name" work
done < <(awk 'NR>1 && !seen[$2]++ {print $1,$2}' "$X/work.tsv")
bash "$X/variants/summary.sh" "$RUN/tables" "$RUN/tip" "$RUN/tipx" "$RUN/tipy"
for f in estimates.tsv work.tsv; do diff -u "$X/$f" "$RUN/tables/$f"; done
WORK="$RUN/tip" SUITE=matrix ROWS=512 SEEDS='0 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 32 48 64 80 96 112 128 144' \
    bash "$R/count/wide.sh" tmerge tmatrix tperiod >"$RUN/matrix.tsv"
diff -u "$X/matrix.tsv" "$RUN/matrix.tsv"
```

The two probes in [checks/probes.sh](checks/probes.sh) build the deliberate mutations outside production. Run `bash "$X/checks/probes.sh" "$RUN/probes"` and compare the two lines to [bad256.out](checks/bad256.out) and [bad511.out](checks/bad511.out), last lines only. It also checks the visibility trace against [late.log](checks/late.log). The 63/64/65-token boundary trace is in [256-marks](checks/256-marks) and [511-marks](checks/511-marks). The fields after `shared` give the start, parameter tokens, span length, payload count and packing decision.

## Native gates and diagnostics

Use the development headers and pinned dependencies expected by [the build guide](https://github.com/buster14a/buster/blob/274a22c74/docs/commands/wavefront.md). In the original gate environment the Clang 23 resource headers were visible at the standard system path in an offline namespace. The assembly counts above used the explicit include path described in the first report. The timing lines printed by tests are progress information only.

```bash
base=0c6c3389b52f25844472e4df267617e3e55c60cc
git worktree add --detach "$RUN/check-parent" "$base"
parent="$RUN/tgbase"
head="$RUN/tcert"
gate_build() {
    mkdir -p build
    clang -O2 -Wall -Wextra -Werror src/tests/compiler/gates.c -o build/wf_gates
}
common=(--arch vector --inputs "$INPUTS" --require-qemu --keep-tmp)
(
    cd "$RUN/check-parent"
    gate_build
    build/wf_gates "${common[@]}" --tmp "$parent" --only build
    git log -1 --format='%H %T' >"$parent/revision"
)
gate_build
pair=(--parent-cc "$parent/buster-cc" --parent-opt "$parent/buster-opt")
build/wf_gates "${common[@]}" --tmp "$head" "${pair[@]}"
bash "$R/checks/constraints.sh" "$parent" "$head" >"$RUN/constraints.tsv"
diff -u "$X/tip3/constraints.tsv" "$RUN/constraints.tsv"
bash "$X/checks/qualified.sh" "$parent" "$head" >"$RUN/qualified.tsv"
diff -u "$X/checks/qualified.tsv" "$RUN/qualified.tsv"
bash "$X/checks/upstream.sh" "$RUN/diagnostic-main" >"$RUN/upstream.tsv"
diff -u "$X/checks/upstream.tsv" "$RUN/upstream.tsv"
for mode in O0 O2; do
    (cd "$head/objcheck/$mode" && sha256sum -c "$X/gates/$mode.sha256")
    (cd "$head/objcheck/parent-$mode" && sha256sum -c "$X/gates/$mode.sha256")
done
```

The single invocation above is the recipe for a fresh run. The recorded validation was split. See [the results](README.md) for the initial failure, changed fixtures and subsequent gates. `qualified.sh` expects the pinned parent's old bug. To check a new baseline, use the fixture directly and require `9 4` on a corrected compiler. The upstream check is diagnostic only. It compiles the two C drivers from the inspection main and selects `unused` and `rank` from the same ledger. It supplies each binary as its own comparison control.

To rerun the pool boundaries, build the vector `buster-cc` and `buster-opt` drivers for `dcd5860e2` and `4ec9f3664` in separate directories and pass those directories to [checks/boundary.sh](checks/boundary.sh). The original quick builds added `-O1` after the compiler's own build options. The generated inputs themselves used `-O0` and `-O2`. Each of 256 seeds runs at five tile targets, compares full objects against both the parent and the default tile size, and executes the default objects against Clang. To exercise pragma replay after building `tpool`, run `bash "$X/checks/treplay.sh" "$RUN/tip/stat/parent" "$RUN/tip/stat/tpool"`.

All 57 manifests were reconstructed from their Git roots and independently checked against the saved source digests. Both pairs' summaries were regenerated from the original counts with complete hash comparisons. The visibility and last-word probes were rebuilt and rerun from this package. The full set of historical assembly experiments was not recompiled for publication.
