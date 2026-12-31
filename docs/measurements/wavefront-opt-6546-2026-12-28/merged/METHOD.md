# Reproducing the merged-parent comparison

Start with [the prototype comparison](../frontend/README.md) and [the production follow-up](../frontend/main/README.md). [The offline script](replay.sh) accepts the local Git objects or one of the recorded bundles. For an older run, [restore all revisions](../sources/README.md) and select the revision by name. The script checks the commits and source trees before building. Unless a step names the final revision, the examples here describe `891dbdcff`.

The results and links in [the report](README.md) refer to the two local commits in [revisions.txt](revisions.txt). The top directory of the extracted archive is `R`. Its `merged` directory is `K`. From `R` the inexpensive offline check is

```bash
sha256sum --quiet -c SHA256SUMS
clang -std=c17 -O2 -Wall -Wextra -Werror audit.c -o /tmp/check-6546
/tmp/check-6546 | cmp - checks/audit.txt
```

This checks the packaged files and arithmetic. Compiler runs require a local checkout with the merged parent, the same toolchain and [pinned inputs](../corpora.txt). The compiler inputs and binaries are outside this archive.

## Source and build

Set `BUNDLE` to the absolute path of `6546-merged.bundle`. The following local fetch reads only that file. Use a new scratch directory `W`, absolute paths for `R` and `I` (the input root), and a Bash shell from the source checkout. If the commits are already in your checkout, skip the first three lines of the command block. The snapshots are independent of working-tree changes.

```bash
git bundle verify "$BUNDLE"
git fetch --no-tags "$BUNDLE" refs/heads/codex/6546-resolved-merged
test "$(git rev-parse FETCH_HEAD)" = 891dbdcff8b01eed7dbf311490a4ed52db307710
set -euo pipefail
K=$R/merged
export LC_ALL=C BUSTER_TOOLCHAIN=path
mkdir -p "$W"
for item in parent:96f196fa2 corrected:7b0e12388 resolved:891dbdcff
do
    name=${item%:*}
    rev=${item#*:}
    mkdir "$W/$name"
    git archive "$rev" src build.sh cmake CMakeLists.txt | tar -C "$W/$name" -xf -
    grep -Fx "$(git rev-parse "$rev") $(git rev-parse "$rev^{tree}")" "$K/revisions.txt"
done
mapfile -d '' -t host < <(BUSTER_HOST_ARCH=vector ./build.sh print-host-flags)
test "${#host[@]}" -gt 3
flags=(-O3 -fno-strict-aliasing -fsigned-char -ffp-contract=off -Wall -Wextra -Werror -Isrc)
link=(-static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start)
sys=($(pkg-config --cflags freetype2) -isystem "$(clang -print-resource-dir)/include"
     -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include)
cd "$W/resolved"
for program in compare blocks
do
    clang -std=gnu17 -O2 -Wall -Wextra -Werror -Isrc "$R/$program.c" -o "$W/$program"
done
for program in instrument summarize
do
    clang -std=gnu17 -O2 -Wall -Wextra -Werror "$K/$program.c" -o "$W/$program"
done
clang "${host[@]}" "${flags[@]}" -Wno-unused-function "$R/irdiff.c" -o "$W/irdiff" -lm
```

The host used Clang 23.1.4 and the vector flags from the repository. The same [ordered inputs](../inputs.tsv), system headers and fixed date and time apply to all revisions. [compare.c](../compare.c) obtains the flags and checks each corpus through Buster's `corpora.h`. Set `QUIET=1` for measurements, which removes the two reporting switches.

```bash
for a in parent corrected resolved
do
    (
        cd "$W/$a"
        clang "${host[@]}" "${flags[@]}" -fno-pie src/buster/app/cc.c -o buster-cc "${link[@]}"
        clang "${host[@]}" "${flags[@]}" -fno-pie -S src/buster/app/opt.c -o buster-opt.s
        clang -fno-pie -c buster-opt.s -o buster-opt.o
        clang -fno-pie buster-opt.o -o buster-opt "${link[@]}"
        "$W/compare" "$I" "$PWD" "$PWD/objects" obj "${sys[@]}" > units
        (cd objects && sha256sum --quiet -c "$K/hashes/objects.sha256")
        "$W/blocks" < buster-opt.s > counted.s
        mkdir counted
        clang -fno-pie counted.s -o counted/buster-opt "${link[@]}"
        for level in 1 2
        do
            out=$PWD/o$level
            mkdir "$out"
            sed "s/cfg.opt_level = WF_OPT_O1;/cfg.opt_level = WF_OPT_O$level;/" \
                src/tests/compiler/opt/b1.c > "$out/b1.c"
            clang "${host[@]}" "${flags[@]}" -std=c17 -Wno-unused-function -O0 \
                -Isrc/tests/compiler/opt "$out/b1.c" -o "$out/wf_opt_b1_test" -lm
            "$W/compare" "$I" "$out" "$out/ir" ir "${sys[@]}" > "$out/inputs"
            (cd "$out/ir" && sha256sum --quiet -c "$K/hashes/b1-O$level.sha256")
            bash "$K/fixtures.sh" "$I" "$out/wf_opt_b1_test" "$out/extra" ir "$level"
            cmp "$out/extra/manifest" "$K/hashes/extra-$a-O$level.sha256"
            cmp "$out/extra/rejected" "$K/ir/rejected-O$level.txt"
        done
        for level in 0 1 2 3
        do
            bin=buster-opt
            if test "$level" = 0; then bin=buster-cc; fi
            bash "$K/fixtures.sh" "$I" "$PWD/$bin" "$PWD/extra-$level" obj "$level"
            ref=corrected-extra
            if test "$a" = parent; then ref=obj-extra; fi
            cmp "extra-$level/manifest" "$K/hashes/$ref-O$level.sha256"
        done
    )
done
cmp "$W/parent/buster-cc" "$W/resolved/buster-cc"
```

`compare` expects a new result directory on each invocation. For O1 and O3 replace the two `"-O2"` assignments in a copy of the comparison program. At O0 also use `"buster-cc"` and omit `"--wf-opt"`. Run `obj` and check `obj-main-O{0,1,3}.sha256`. For forced projection insert `args[n++] = "--opt-eager-decls";` immediately after `args[n++] = "--wf-opt";` in the object runner and pass `--opt-eager-decls` after the level in [fixtures.sh](fixtures.sh) commands. Set `cfg.eager_decls = true;` immediately after the level in the resolved binary reader. The eager switch requests all already-resolved file and record information. It leaves the frontend's own pending declarations intact.

## IR and production

The O0 above is the **host** build of the B1 test executable. The target level comes from `b1_default_opt_cfg`. Standalone dumps are the full binary format with checksums. For a diagnostic run, use `irdiff parent.ir resolved.ir` only after comparing the original hashes. It verifies any proposed explanation of the differences by reserializing and checking all bytes. For [the aliasing control](ir/), set `cfg.strict_aliasing_explicit = true;` and `cfg.strict_aliasing = true;` at O1 or `false` at O2 in the reader made from the prerequisite and resolved trees.

For production use a separate copy of each `src`. Add `#include <buster/tools/ci/suite_hash.h>` after the `period.c` include in `src/buster/compiler/opt/codegen.c`. Insert [stream.inc](../stream.inc) immediately after the declaration of `built` that checks `cg->mod.func_count == funcs + 1u`. Build the optimizer driver at host `-O0`, run the O2 object tests with `QUIET=1`, and verify every object against its release hash. Save just the lines beginning `wf_stream ` from each log, preserving order, then hash each text stream. A refusal has no fabricated IR. The production dump is made before the live function slot can be reused. No change used to emit a trace, count visits or count instructions is in a release binary.

## Work counts

Use [instrument.c](instrument.c) and [summarize.c](summarize.c) in this directory for the merge. The tools one level above target the older reader and use different columns. The adjusted reader count is checked two ways. First, count the actual entries into `wf_opt_parse_file_decl_tokens_cold`. Second, subtract empty notifications and queued entries from the file notifications, then add the replayed entries. The equivalent token check is `file_tokens - queued_tokens + replayed_tokens == parsed_tokens`. These equalities hold for each file.

```bash
for a in parent corrected resolved
do
    (
        cd "$W/$a"
        mkdir read
        cp -aL src read/
        file=src/buster/compiler/opt/capture.c
        "$W/instrument" < "$file" > "read/$file" 2> visits.txt
        (cd read && clang "${host[@]}" "${flags[@]}" -O0 -fno-pie \
            src/buster/app/opt.c -o buster-opt "${link[@]}")
        "$W/compare" "$I" "$PWD/read" "$PWD/reads" obj "${sys[@]}" > read.units
        (cd reads && sha256sum --quiet -c "$K/hashes/objects.sha256")
        for mode in obj batch
        do
            QUIET=1 "$W/compare" "$I" "$PWD/counted" "$PWD/$mode-count" "$mode" "${sys[@]}" > "$mode.inputs"
        done
        (cd obj-count && sha256sum --quiet -c "$K/hashes/objects.sha256")
        (cd batch-count && sha256sum --quiet -c "$K/hashes/batched.sha256")
    )
done
for a in parent corrected
do
    "$W/summarize" "$R/inputs.tsv" "$W/$a/reads" "$W/$a/obj-count" "$W/$a/batch-count" \
        "$W/resolved/reads" "$W/resolved/obj-count" "$W/resolved/batch-count" \
        "$W/$a/totals.tsv" > "$W/$a/units.tsv"
done
```

The source instrumentation reports per-call data and capture statistics. The separate [assembly counter](../blocks.c) instruments basic blocks and counts only original instructions within the driver's function boundaries. It preserves flags and red-zone data. It excludes separately linked code and kernel execution, and treats a repeated string instruction as one instruction. These estimates are sensitive to path lengths and code generation. When rebuilding, compare the work counters independently of instruction counts. Use fresh snapshots with matching flags and system headers.

To control path effects, copy the counted executable to one path for each run. Do not compare the preliminary instruction columns across arbitrary paths when [paired fresh](checks/matched-obj.tsv) and [paired batch](checks/matched-batch.tsv) data are available.

```bash
mkdir "$W/pair" "$W/pair/driver"
cd "$W/pair"
for run in parent.1 corrected.1 resolved.1 resolved.2 corrected.2 parent.2
do
    cp "$W/${run%.*}/counted/buster-opt" driver/buster-opt
    for mode in obj batch
    do
        env -i PATH="$PATH" LC_ALL=C QUIET=1 "$W/compare" "$I" "$PWD/driver" "$PWD/run" \
            "$mode" "${sys[@]}" > "$run-$mode.inputs"
        ref=objects
        if test "$mode" = batch; then ref=batched; fi
        (cd run && sha256sum --quiet -c "$K/hashes/$ref.sha256")
        mv run "$run-$mode"
    done
done
```

Each file log in `obj` mode and each corpus log in `batch` mode contains a 16-digit hexadecimal count. Convert with `printf '%d' "$((16#$value))"` and check each repeated pair. The tabular reports keep all six counts, including duplicates. The % change is `100 × (resolved / parent − 1)`, taking sums before division.

For [the unused-header controls](header-counts.tsv), compile [headers.c](../headers.c) and run it in a new directory. Verify the 35 files with Clang C17. Use the same driver variants, targeting O2. For the visit build add `--opt-capture-stats --opt-report`. Produce a binary B1 dump per file with the O2 reader. Verify the ordinary, counted and visit objects and compare the two revisions' dumps. Give `summarize` a two-column name and source table, one row per file, with `-` for both batch directories.

## Demand, tiles and versions

* [Name requests](reuse/) use [start.inc](../reuse/start.inc), [finish.inc](../reuse/finish.inc) and [reach.h](../reuse/reach.h) on a fresh copy. Follow [the census method](../reuse/README.md), using both branches that read `lp.ret_type, &pr` in `lower.c` on the new code. One calls `wf_read_kept_list_cold` and one calls `wf_parse_fn_params_cold`. Increment `reach_read[pidx]` after each. Capture's result-only and full-type counters stay at zero on the parent. Build at host O1. Check all O2 objects, then run [report.c](../reuse/report.c) with the two directories, in a new directory containing `inputs.tsv` and an empty `reuse` subdirectory.
* For [the independent span trace](lists/), apply [lists.sed](lists.sed) to `lower.c`, `lower_always_inline.c`, `opt/capture.c` and `opt/b1_sink.c` under `src/buster/compiler`. Relabel the two B markers in `capture.c` and `b1_sink.c` as F and S. There are five logging sites on the parent and four on the resolved side. P is the ordinary pending prototype, K its retained-definition counterpart, A the always-inline reader, I the inline body, F fallback and S the B1 sink. Identify each span within its file by function name ID, token offset and length. Token storage is local to the unit.
* In the same disposable tree apply [expanded.sed](../expanded.sed) to `unit.c` and [source.sed](../source.sed) to `app/opt.c`. Build at host O0. Use `QUIET=1` with `obj` and `batch` and verify each output. The [original method](../WORK.md#how-the-counts-were-established) describes the token and tile columns. Only the traces establish actual work. Equal objects alone do not show that no list was decoded twice.
* [versions.c](../versions.c) generates paired orders of 1, 64, 256, 1,024 and 4,096 definitions. Use the [original recipe](../METHOD.md#changing-declaration-versions-across-many-held-functions) with the updated drivers and `--opt-eager-decls`. Compare full B1 dumps and objects, then link and run every object.
* Compile [pairs.c](../pairs.c) with `-DEXPECTED_PAIRS=88`. The initial manifest had 53 pairs. Use the merge's `src/samples/compiler/diag/clauses.txt` with the same [diagnostic recipe](../METHOD.md#declaration-diagnostics-in-headers). The initial count guard caught the enlarged manifest after comparing all rows. The run with the corrected count produced the same table and [zero comparison failures](checks/diagnostics.log). Use [contexts.c](../contexts.c) unchanged to test shared headers under different declarations with both orders and with the files isolated.
* For [the three generated groups](generated/), use [decls.c](../decls.c) with no argument, then `plain` in another directory, and [redeclarations.c](../redeclarations.c) in a third. Use `-O2 -w --opt-verify --opt-strict --tile-target N -c` once for each group with N equal to 0 and 64, in fresh output directories. Use the O2 B1 readers file by file. Compare the resolved and eager hashes to each other, to the same file on the parent, and separately to the first (direct) spelling in each group of eight. Only the first two groups vary spellings in sets of eight. The third group is its own direct control. The mixed run uses the 768 input names and order recorded in [mixed.tsv](generated/mixed.tsv).
* The [six small C cases](../controls/) were the only task given to DeepSeek Flash. I reviewed them and ran them locally using the [control procedure](../METHOD.md#generated-controls). The new [results](checks/controls.log) are independent of the earlier prototype's runs. There was no remote compiler or timing work on these cases.
