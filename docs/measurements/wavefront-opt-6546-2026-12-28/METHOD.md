# Repeating the #6546 comparison

For the GitHub handoff, [restore the exact commits](sources/README.md) or use the [latest replay instructions](frontend/README.md#source-and-reproduction). The bundle references below document the original validation. Restoring from source needs no bundle.

Use two clean source snapshots named `base` and `head`. [revisions.txt](revisions.txt) pins the commits. The first line gives the base commit and tree. The remaining lines give the local commits in order. Use the last one for `head`. The [patch receipt](checks/patch.txt) verifies that applying the single combined patch to the base reproduces the measured tree. The notes below use Bash to invoke the C tools in this directory. Keep instrumented variants in independent copies of each snapshot.

The local `6546.bundle` preserves the five commits. It contains the changes since `614ae0361`. I tested a [local import](checks/bundle.txt) into a new shallow repository containing just that parent, checked the resulting tree and ran `git fsck` before and after. With the parent available in a local checkout, set `B` to the absolute bundle path and use the following commands. These leave the working tree untouched.

```bash
git bundle verify "$B"
git fetch --no-tags "$B" refs/heads/codex/6546-demand-capture
test "$(git rev-parse FETCH_HEAD)" = d65ca5dabc0ed720b0d6f598996ab4ab306fa759
test "$(git rev-parse 'FETCH_HEAD^{tree}')" = 0b3bddea013e6b240d9cba62c9c7fd6d0e88da60
```

To verify the extracted evidence alone, use the following commands from this directory. [audit.c](audit.c) adds the per-unit data, checks the independent name and request traces, compares manifests and reproduces the [recorded audit](checks/audit.txt).

```bash
sha256sum --quiet -c SHA256SUMS
clang -std=c17 -O2 -Wall -Wextra -Werror audit.c -o /tmp/audit6546
/tmp/audit6546 | cmp - checks/audit.txt
```

## Inputs and compilers

The build used the repository's Clang 23.1.4 and the vector host flags printed by `./build.sh`. The two sides used the same host compiler, headers and flags. The [placement binaries](9700x/README.md) were built and verified locally. No 9700X timing was collected.

From a Buster checkout, with `R` set to this directory, `I` to the input root and `W` to a new scratch directory, all absolute paths, build the readers as follows.

```bash
export BUSTER_TOOLCHAIN=path
mapfile -d '' -t host < <(BUSTER_HOST_ARCH=vector ./build.sh print-host-flags)
flags=(-O3 -fno-strict-aliasing -fsigned-char -ffp-contract=off -Wall -Wextra -Werror -Isrc)
link=(-static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start)
for src in blocks compare instrument lists summarize headers decls redeclarations
do
    clang -std=gnu17 -O2 -Wall -Wextra -Werror -Isrc "$R/$src.c" -o "$W/$src"
done
clang "${host[@]}" "${flags[@]}" -Wno-unused-function "$R/irdiff.c" -o "$W/irdiff" -lm
clang -O2 -Wall -Wextra -Werror src/tests/compiler/gates.c -o "$W/wf_gates"
clang -O2 -Wall -Wextra -Werror src/buster/tools/dev/bench.c -o "$W/wf_bench" -lm
```

If the pinned inputs are absent, Buster's `build/fetch-pinned wavefront "$I"` fetches them. [corpora.txt](corpora.txt) gives the checked hashes. [inputs.tsv](inputs.tsv) gives unit order and paths relative to `I`. The comparison reader uses the repository's `corpora.h` to load and check each corpus. It fixes the source clock the same way as `gates_objcheck.c`. For the two SQLite files, c-testsuite, Lua and RAD use matching system headers on the two sides. musl has its own.

```bash
sys=($(pkg-config --cflags freetype2) -isystem "$(clang -print-resource-dir)/include" -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include)
```

In each snapshot build the drivers from the corresponding source. Set `D` to a new directory per build. Use a separate directory for the second B1 reader.

```bash
clang "${host[@]}" "${flags[@]}" -fno-pie src/buster/app/cc.c -o "$D/buster-cc" "${link[@]}"
clang "${host[@]}" "${flags[@]}" -fno-pie src/buster/app/opt.c -o "$D/buster-opt" "${link[@]}"
clang "${host[@]}" "${flags[@]}" -Wno-unused-function src/tests/compiler/opt/b1.c -o "$D/wf_opt_b1_test" -lm
mkdir "$D/O2"
sed 's/cfg.opt_level = WF_OPT_O1;/cfg.opt_level = WF_OPT_O2;/' src/tests/compiler/opt/b1.c > "$D/O2/b1.c"
clang "${host[@]}" "${flags[@]}" -Wno-unused-function -Isrc/tests/compiler/opt "$D/O2/b1.c" -o "$D/O2/wf_opt_b1_test" -lm
"$W/compare" "$I" "$D" "$D/fresh" all "${sys[@]}" > "$D/units"
"$W/compare" "$I" "$D/O2" "$D/higher" ir "${sys[@]}" > "$D/units-O2"
```

`compare` takes an output directory that does not exist. Mode `all` runs the stock B1 reader and an independent `-O2` object build once per file. `ir` or `obj` runs just one. `batch` uses one invocation of the ordinary driver for each corpus, including its whole input list in the same order as the benchmark. Set `QUIET=1` for instruction counting. This omits the capture statistics and fallback report. The alternative-level checks used copies of `compare.c` with the two object-level strings changed to `-O1` or `-O3`.

The gate runs against both parent drivers. The cloud image has no `/usr/lib/clang/`. For this gate alone, Clang's VFS overlay mapped both copies of `pp.c` to an otherwise identical file using the same-length prefix `/workspace/inc/`. The `23` symlink there points to the pinned Clang resource directory. Both sides see the same headers. On a host with the standard directory, use plain Clang. The regular builds above and the measurement binaries have the repository's original path.

```bash
"$W/wf_gates" --arch vector --inputs "$I" --rad-system-headers --clang clang \
    --parent-cc "$W/base/buster-cc" --parent-opt "$W/base/buster-opt" --require-qemu
```

## Read the dumps before interpreting differences

Compare SHA-256 manifests from `*.ir` and `*.o` in the output directories. Both comparisons use all bytes. The B1 binary format includes its version and CRCs. The stock test harness selects O1 and captures a complete module. Changing its optimization setting to O2 checks alias metadata too. The files under [hashes](hashes/) use stable unit names. `hashes/objects.sha256` and `hashes/batched.sha256` use the two output naming conventions.

For the additional object fixtures use the values directory except `*_main.c`, the three `unity_[abc].c` includes and `limits_held_body.c`. Include the shape fixture and Lua's `luac.c`. Apply the gate's special flags for `asm_ident.c` and `luac.c`. The test harness cannot dump three of these units on either revision. `asm_ident` needs the C17 treatment of `asm`, `attr_init` needs the eventual ifunc resolver and `loop_return` encounters the verifier's two-class aggregate return check. These are still checked as objects and through the production path below.

After a mismatch, `irdiff base.ir head.ir` reports differing instructions. It then tries to reproduce the original dump from the candidate in memory by restoring alias IDs and removing only newly added volatile bits. It regenerates and checks the entire file. A successful diagnosis remains a mismatch in the original comparison. The [strict-aliasing control](ir/README.md) changes that setting independently of the target level, with separate manifests for each configuration.

### Production capture

To check production lowering independently, make a disposable copy of each compiler. In `opt/codegen.c` include `<buster/tools/ci/suite_hash.h>` next to the include of `period.c`. Insert [stream.inc](stream.inc) just after the declaration of `built` in `wf_opt_codegen_read`. Build this diagnostic driver with the flags above and a final host `-O1`. Its target setting stays at `-O2`. Run `compare` in `obj` mode and the additional object fixtures. For each unit keep the lines beginning with `wf_stream ` in their original order, including an empty stream for a unit without any reads. Hash these files using `sha256sum`.

Each successful read hashes the full live binary dump before storage can be reused. A failed read contributes its position and refusal instead. The production digest includes earlier functions that are still live, so the byte count is cumulative. Both the instrumented objects and those from the regular driver must agree with the reference. [checks/production.tsv](checks/production.tsv) records attempts and bytes. [ir/production-units.txt](ir/production-units.txt) names the supplemental units whose hashes changed.

### Request order

Two controls exercise the very same frontend and projection code. Insert one of [eager.inc](eager.inc) and [force.inc](force.inc) at the location named in its first comment, only in a disposable copy. Recompile both the B1 reader and driver there. No production option or fallback parser is needed.

* `eager.inc` asks for every resolved file binding and existing field before lowering starts. It leaves unsupported or unused declarations that the frontend itself defers alone. Repeat the two B1 levels and the production and object comparisons.
* `force.inc` is for the generated inputs only. It also walks the views visible to each definition, requests the frontend's pending parameter lists and visits all signature arguments. Compare with the ordinary driver for both tile sizes. [checks/generated.tsv](checks/generated.tsv) gives each arm's digest of the ordered per-file hash list. `0` is the default tile size. `64` forces frequent tile reuse.

## Count the work

The four counting passes below use separate drivers. The placement binaries are uninstrumented.

1. For a count of visits, feed each snapshot's `src/buster/compiler/opt/capture.c` through `instrument` on standard input into the corresponding file of a fresh copy. Rebuild the driver and run `compare` in `obj` mode. `file_tokens` sums the lengths of the spans handed to the removed file-scope reader. It includes punctuation and any material that reader skipped. It is not a count of individual memory reads. Stats count stored types, signatures, parameters and capture storage per translation unit. `total_bytes` estimates logical capture storage and excludes the reserved virtual address space. The new parameter count includes materialized deferred lists shared with the frontend.
2. Run `lists` separately on `lower.c`, `lower_always_inline.c`, `opt/capture.c` and `opt/b1_sink.c`, passing the basename as its only argument. Pipe the original source through this tool into the copy. Build at host `-O1`, target `-O2`. In each trace, P is the frontend list reader, S the B1 sink, F fallback and A inline expansion. The numbers are identifier, lazy token offset and length. Within a translation unit the same span uniquely identifies the same saved list. Interned identifier numbers can differ across revisions. Compare sorted unique (unit, offset, length) triples and count repetitions within each build.
3. For an instruction estimate, first use the stock compile flags with `-fno-pie -S src/buster/app/opt.c`. Run `blocks < buster-opt.s > counted.s`. Link each assembly file separately with the driver link flags. Check that the unmodified assembly yields the same program as the ordinary compiler build. Run `QUIET=1` with `compare` in `obj` mode, once per file.
4. Repeat the counted driver in `batch` mode. One process compiles each entire corpus. Use the same input order and compiler flags on both sides. Compare instrumented outputs with the normal driver and with the other revision.

The assembly counter increments by the number of original instructions on each executed path. It preserves flags and the red zone. It counts instructions emitted inside Clang's function boundaries. A repeated string instruction counts once. Linked library code, padding, the instrumentation itself and kernel work are excluded. The process prints its count in hex immediately before exiting. Since this changes code layout, all these counts are a measure of work only.

Produce the tables with `summarize units visits0 ins0 batch0 visits1 ins1 batch1 totals.tsv > units.tsv`. The first file is the list from `compare` in single-file mode. The following six arguments are output directories. The tool rejects missing metrics and missing units.

For normalized work counts, the independent token traces and the worker check see [WORK.md](WORK.md). The [history comparison](history/README.md) explains the saved binding counts and retains the earlier timeout logs.

## Generated controls

Use a fresh directory per group. `decls` writes 1,536 files and `decls plain` writes another 1,536. In every group of eight files the first uses a direct typedef. The other seven use different `__typeof__` expressions. All eight express the same type. Compare each file with its own parent build, then separately with the parent build of that group's first file. `redeclarations` writes 512 files with two directions of redeclaration, different source positions, later array completion and held inline functions. Check the inputs using `clang -Werror -std=gnu17 -fsyntax-only ./*.c`.

Run the B1 reader with the O2 setting on each file and the object driver once per group in a new directory per arm with `-w -O2 --tile-target 0 -c ../*.c`, then with `--tile-target 64`. Compare sorted SHA-256 lists. Additional checks at `-O1` and `-O3` use `-std=gnu17`. The mixed-order test alternates the volatile, redeclared and plain files from [checks/mixed.tsv](checks/mixed.tsv) in one process. It varies the tile target across 0, 64 and 1024 and compares all outputs with the originals.

`headers` writes 35 translation units. Each has one header with 0, 32, 256, 1,024 or 4,096 unused entries and the same function body. The seven shapes add plain prototypes, declarations involving record and callback types, the same declarations with forced layouts via `sizeof`, unused inline definitions, plain globals, simple typedefs or mixed scalar globals. Run the normal driver, both counter drivers and the O2 B1 reader on each. Use `summarize` with `-` for the two batch directories to check all 35 pairs of rows.

The six small programs in [controls](controls/) are the bounded correctness suggestions from DeepSeek Flash. They were reviewed and run independently under GCC, Clang and both Buster revisions with `-std=c17 -O2`. For Buster add `--opt-strict --opt-verify`, compile to each object and link it with `clang -no-pie`. Compare the two Buster objects and check for `keep` and `probe` in the `used.c` object.

[half.c](half.c) checks Buster's unsupported-type diagnostics with `-DT=_Float16` or `-DT=__bf16`, `-DUSE=0` to `-DUSE=6`, with and without `-DHEADERS`, and the default and 64-token tile sizes. Only the unused variant should compile.

The [18 depth inputs](depth/) add one pointer, array or pointer to a function per typedef. Compile each with `-w -c -O2 --opt-report --opt-strict` on both arms and compare [the objects](checks/depth.sha256). For `src/samples/compiler/opt/exec/late_refusal.c` use `-O2 --opt-report -w -c` with either `-DREFUSED_FIRST` or `-DREFUSED_LAST`. Repeat with `--bisect-fn=2..6` for the first and `--bisect-fn=0..4` for the last. All four [hashes](checks/late.sha256) per order agree.

### Declaration diagnostics in headers

[pairs.c](pairs.c) takes all 53 pairs for C17 section 6.7 in the checked-in manifest. Each pair goes in an included header after 18 unrelated file-scope declarations. A following function uses no name from the header. The two drivers must reject each invalid form with the listed message, identical stderr and no object. Valid forms must yield identical objects. The [results](checks/diagnostics.tsv) cover O1 and O2 with the default and 64-token tile targets. The two bad columns are exit statuses of 1. The two good columns are zero. Both equality columns must be 1.

```bash
mf="$PWD/src/samples/compiler/diag/clauses.txt"
mkdir "$W/pairs"
clang -std=c17 -Wall -Wextra -Werror -O2 "$R/pairs.c" -o "$W/pairs/control"
(cd "$W/pairs" && ./control "$mf" "$W/base/buster-opt" "$W/head/buster-opt" > results.tsv)
cmp "$W/pairs/results.tsv" "$R/checks/diagnostics.tsv"
```

### One header in different translation units

[contexts.c](contexts.c) changes the text immediately before a common header. No declaration from that header is needed by the function that follows. The first source gives the declaration a valid context, and the second makes it invalid. For each of twelve pairs, the control compiles each file alone and both together in both orders. It compares the diagnostics byte for byte, checks which objects exist and compares their bytes with the respective standalone output. All Buster runs use `-std=c17 -Werror -pedantic-errors` at O1 or O2 with the default or 64-token tile size. GCC and Clang at O2 with the same standard and warning flags accept the first file and reject the second in every pair.

```bash
mkdir "$W/contexts"
clang -std=c17 -O2 -Wall -Wextra -Werror "$R/contexts.c" -o "$W/contexts/check"
(cd "$W/contexts" && ./check "$W/base/buster-opt" "$W/head/buster-opt" > results.tsv)
cmp "$W/contexts/results.tsv" "$R/checks/contexts.tsv"
```

In [checks/contexts.tsv](checks/contexts.tsv) the parent and candidate columns are process exit statuses. The two object columns indicate which objects were present. The two compilers give the same results in all 192 comparisons. Four invalid contexts are diagnosed by both Buster revisions. They are the explicit assertion on an earlier type, a packing-dependent assertion, the array of a typedef for `void`, and the assertion on a record's member type. The other eight cases are pre-existing differences with GCC and Clang. They cover incompatible object and callback declarations, an incomplete member, a bit-field too wide for its type, a negative bound, two forms of conflicting array bounds and a repeated enumerator.

### Changing declaration versions across many held functions

[versions.c](versions.c) emits 1, 64, 256, 1,024 or 4,096 incomplete array declarations and as many address-taken inline functions. In the `together` case every array is completed after the last function. In `apart` each is completed just after the function with the same number.

Each function reads one initialized array and asks C17 `_Generic` about its address. A pointer to an array of unknown length is compatible with a pointer to an array of three elements. A pointer to the completed two-element array is incompatible. Except for the first function, a second query looks at the preceding array. At that point it is still incomplete in the first shape and already complete in the second. A wrong declaration view changes the function result. The generated main function calls every function through the table and also checks that the first and last completions are visible at the end.

Build the generator with `clang -std=c17 -O2 versions.c -o versions`. In scratch storage use `versions N ORDER > ORDER-N.c` with the numeric sizes and labels above. For O1 and O2 run the corresponding standalone reader with `--file ORDER-N.c -std=c17 --dump-bin FILE`. Check the binary IR against the same level of the parent. For objects use `-std=c17 -OLEVEL --opt-report --opt-verify --opt-strict --opt-capture-stats --tile-target TILE -c ORDER-N.c` at 0 and 64. Compare every object with the default-tile parent, link with `clang -no-pie` and run it. Repeat with [eager projection](eager.inc). GCC and Clang at `-std=c17 -pedantic-errors -O2` also run the four controls with 1 and 64 entries.

In [checks/versions.tsv](checks/versions.tsv), `base` is the parent, `head` is demand-driven and `ehead` fills the available types early. The IR column repeats once for each tile setting because the standalone reader has one setting. The object comparison and execution run separately for every row. The `versions` and `swaps` columns are the optimizer’s name log and version swap counters. They exclude the ordinary compiler’s separate inline machinery.

In both 4,096-function shapes, demand built 25 types and one signature at O2, compared with 4,123 types and 4,098 signatures in the parent. The number of name swaps was unchanged at 16,382 for `together` and 8,192 for `apart`. All 120 objects matched their group and ran to the expected result. The 60 binary dumps matched within each group as well.

For [work at each size](checks/versions-work.tsv), run the assembly-counted compilers with `-std=c17 -O2 -c ORDER-N.c -o counted/check.o` and compare the object with that group's O2 reference. At 4,096 functions the count is 175,191,222 against 181,312,770 for `together` and 171,596,355 against 177,804,318 for `apart`. Both counts grew by about four times between 1,024 and 4,096 functions. The experiment concerns optimizer capture only. It does not measure a change to the ordinary compiler’s cursor.

## Additional local checks

Use the same gate executable and inputs with `--only gen --linker clang` for the [generator comparison](checks/gen.log). The gate checks the refusals and the reference compilers' exclusions against the existing known cases. For a targeted run of MemorySanitizer, build the optimizer tests with the compiler and host flags from above. The regular gate covers the optimization tests separately under ASan and UBSan.

```bash
clang "${host[@]}" "${flags[@]}" -std=c17 -Wno-unused-function -gline-tables-only -O1 \
    -fsanitize=memory -fsanitize-memory-track-origins=2 -fno-omit-frame-pointer \
    -DBUSTER_WF_CHECK_LABELS=1 -fno-pie -no-pie src/tests/compiler/opt/opt.c -lm -o "$W/msan-opt1"
MSAN_OPTIONS=halt_on_error=1 "$W/msan-opt1" --opt1
export BUSTER_DEBUG_INFO=0 BUSTER_HOST_ARCH=vector
./build.sh --config Release --jobs 2
build/compiler test-call-graph
./build.sh check-call-graph --config Release --jobs 2
```

## Isolated increases and function counts

[checks/outliers.tsv](checks/outliers.tsv) retains every input whose fresh-process result was higher in this run. Pass zero comes from [units.tsv](units.tsv). Seven more comparisons use the same counted drivers, source files, include flags, clock and `--wf-opt -O2 -c` arguments under the same output name. Every output matches the release object. Command and file paths can influence startup work in these small processes.

The files in [profile](profile/) come from a second assembly build. Compile [blocks.c](blocks.c) with `-DBUSTER_WF_COUNT_FUNCTIONS`. Verify the ordinary build of the tool still generates byte-identical counting assembly from the original `-S` files. The diagnostic build uses one 64-bit counter per function emitted by Clang. It writes names, in order, to standard error during instrumentation, followed by a summary line. The counter driver writes the array of little-endian counts to standard error on exit. Run it with `QUIET=1` in batch mode and separately on `00128.c` and `00045.c` in c-testsuite. The latter was higher on an earlier build and remains as a control. Check each object against its original manifest. Decode each log with the corresponding name list, dropping the last line of the instrumenter's output.

```bash
sed '$d' map > names
test "$(wc -c < "$log")" = "$((8*$(wc -l < names)))"
paste names <(od -An -v -w8 -tu8 "$log" | awk '{print $1}') | LC_ALL=C sort > arm.tsv
```

Use `LC_ALL=C join -a1 -a2 -e 0 -o '0,1.2,2.2' base.tsv head.tsv` and subtract the base from the head for each row. Omit rows with two zeros. A function's count includes its inlined code and excludes calls' bodies. Compiler inlining and different addresses can move counts between functions or change startup work. [totals.tsv](totals.tsv) remains the main result.

### Rebuilding and fixing the driver path

An independent copy of the measured source reproduced [both sets of compiler bytes and both assembly files](checks/rebuild.sha256). The two builds used different working paths. [Per-corpus counts](checks/rebuild.tsv) vary by at most 0.000691% in batch mode and 0.067856% across the fresh-process sums. The figures include driver startup, option parsing and filesystem work in compiled code. Moving files may change the lengths and alignments of strings.

A separate control runs **parent, head, head, parent** with the same executable path, working directory, output path and minimal environment. Copy the counted driver for the requested arm to `$W/driver/buster-opt` before each pair of invocations. With `W` as the working directory and a fresh `run` path for each invocation, use

```bash
env -i PATH="$PATH" LC_ALL=C QUIET=1 "$W/compare" "$I" "$W/driver" "$W/run" "$mode" "${sys[@]}"
```

For mode `obj` check every object with [objects.sha256](hashes/objects.sha256) and read the single hexadecimal integer in each `UNIT.o.log`. For `batch`, check [batched.sha256](hashes/batched.sha256) and read `CORPUS.log`. Move the run directory aside between invocations. Retain all four results in that order. [Fresh](checks/matched-obj.tsv) and [batch](checks/matched-batch.tsv) counts are in decimal. For each corpus [audit.c](audit.c) compares the sum of the two candidate passes with the sum of the two parent passes. This control is additional to the independently built counters in the main table.

## Memory and code size

The measurement in [checks/memory.tsv](checks/memory.tsv) uses the regular release executables. Build [compare.c](compare.c) with `-DBUSTER_WF_RESOURCE_USAGE` and run it in batch mode on each arm. It collects `wait4` resource usage for the child. There are three passes in base/head, head/base and base/head order. Each of the six batches was checked against [hashes/batched.sha256](hashes/batched.sha256). Peak RSS is the per-process high-water mark from Linux in KiB. No elapsed time from this host enters the results.

For [checks/footprint.txt](checks/footprint.txt) use `size --format=sysv` on the two ordinary binaries and inspect `wf_opt_init_cold` in the assembly. The first store is `slab_raw_bytes`, the second is the usable slab length, with a 2 MiB difference for alignment. The single `MAP_NORESERVE` mapping allocates pages when touched. These numbers address a separate question from the sum of logical storage in the capture statistics.

### Where the reservation changed

[layout.c](layout.c) compiles against the optimizer types of each revision. Set `parent=1` for the parent and `parent=0` for the candidate. Build it within the corresponding source tree.

```bash
clang "${host[@]}" "${flags[@]}" -Wno-unused-function -O0 -DPARENT="$parent" \
    -Isrc/tests/compiler/opt "$R/layout.c" -o "$W/layout-$parent" -lm
"$W/layout-$parent"
```

The [parent](checks/layout-before.tsv) and [candidate](checks/layout-head.tsv) tables multiply each entry size by the capacity from the source and round up to 4 KiB boundaries. Their totals agree with the mapping lengths in the compiled drivers. Changes in the initial reservation, in MiB, are as follows.

| Table | Change |
| --- | ---: |
| Name history, eight more bytes for each of 524,288 versions | +4.00 |
| Parameter notes, after removing one array of parameter IDs | +3.00 |
| Scratch for the iterative type walk | +1.50 |
| Field metadata | +1.00 |
| Signature parameter qualifiers | +0.50 |
| Declaration attributes | +0.25 |
| Removed string pool | −1.00 |
| **Total** | **+9.25** |

## Query order and source of a declaration

[record-order.c](record-order.c) uses the in-memory test compiler. It presents eight record declarations at file scope and nested in another record, with the default tile and a 64-token target. In separate compilations it either requests a pointer before layout or asks the frontend for layout first. It checks packed, explicit alignment, aliasing, target identity, reuse and deferral. In each source snapshot compile the diagnostic with the host and flag arrays above.

```bash
clang "${host[@]}" "${flags[@]}" -Wno-unused-function -O0 -Isrc/tests/compiler/opt \
    "$R/record-order.c" -o "$W/order" -lm
"$W/order"
```

The [first compiler change](checks/records-8efc4811c.tsv) and [first record fix](checks/records-b13dc89b5.tsv) are negative controls. Their commands return 1 for a failed assertion. The [record fix](checks/records-a0c43442d.tsv) and the [measured snapshot](checks/records-d65ca5dab.tsv) both return 0. [The origin control](origin/README.md) tests the proposal to leave only included declarations for later.

## Single-step cross-check

For a second count, use the unmodified `p0` executables from the [placement build](9700x/README.md). [steps.c](steps.c) launches the compiler as its own child and counts steps on Linux x86-64. It samples the instruction pointer before each step. Consecutive stops on the same address, such as the iterations of a repeated string instruction, count once in `instructions` and individually in `raw_steps`. This covers userspace startup, padding and library code too. No wall time under tracing is used.

[steps-inputs.tsv](checks/steps-inputs.tsv) pins three batches. The two c-testsuite groups follow the sampling in [the original investigation](https://github.com/buster14a/buster-performance/blob/main/docs/measurements/wavefront-opt-6075-tested-joins-2026-12-26/scripts/many.sh). Take files 4, 13, 22 and so on in the ordered 220 files. Alternate the resulting 25 between groups of 13 and 12. The original musl file list could not be confirmed. This sample takes the central file of each of 14 equal intervals, zero-based index `floor((2*k + 1) * 1336 / 28)`, for `0 <= k < 14`.

Build the counter with `clang -std=c17 -O2 -Wall -Wextra -Werror steps.c -o steps`. In a new output directory per group and arm, use the same arguments as [compare.c](compare.c) in batch mode. The corpus options and header paths come first, then the fixed clock, ordered absolute filenames and `-O2`. Run `steps "$compiler" "${args[@]}" > counts`, keeping child standard error separate. Check the two numbers per batch and the object digests against the corresponding inputs. Repeat the command with the single assembly counter directly, without `steps`, reading its hexadecimal count from standard error. Every object in both comparisons must match the [regular object hash](hashes/objects.sha256).

The [full c-testsuite batch and SQLite shell](checks/steps-corpora.tsv) use the same procedure. They compare the unmodified driver with the main [batch counts](totals.tsv). Take the ordered files with keys starting with `ctest220-` or `shell-` from [inputs.tsv](inputs.tsv). The common flags are `-w -c`, followed by `"-I$I/corpus/sqlite"` on the shell only. Append the system flags, fixed date and time options, then the input files. For the shell add `-o "$PWD/unit.o"`. End both commands with `-O2`. Check all 221 objects from each compiler against [batched.sha256](hashes/batched.sha256), one subdirectory per corpus. The count includes startup and linked code. As with the earlier samples, it excludes time in the kernel and the observer.
