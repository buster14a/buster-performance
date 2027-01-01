# Verify the shared-lexer trial

## Recompute the published results

From this directory in a Git checkout of `buster14a/buster-performance`, run

```sh
bash tools/replay
```

Git, Bash, GNU tar, sha256sum and Python 3.12 suffice. The [reader](tools/replay) checks [the public files](SHA256SUMS), reads the raw commit from [the archive index](ARCHIVED.tsv), and fetches missing data from `origin`. It restores only this record to a temporary directory with a private Git index. It checks every archived length, blob ID and SHA-256, then recalculates the [tables](tables) and compares the output to [verified.txt](verified.txt). It needs no benchmark machine and runs no compiler.

For a directory already containing both the current and archived files, use the following offline check. The last line adds [17 negative controls](checks/review/negative.log), in a temporary copy.

```sh
set -eu
sha256sum --quiet -c SHA256SUMS
sha256sum --quiet -c RAW.sha256
work=$(mktemp -d)
python3 -B tools/recheck.py "$work/tables" >"$work/verified.txt"
diff -ru tables "$work/tables"
cmp verified.txt "$work/verified.txt"
python3 -B tools/negative.py
```

The [verifier](tools/recheck.py) reads first runs, warmups, measured slots, predecessors, alternating copy sets, completion receipts, early bounds, full retests and both startup intervals. It checks the program and input hashes, real entry addresses, ABI evidence, matching object and stream manifests, performance counter order and event groups. [Original PC counts](tools/attribution.py) are remapped from the recorded symbol ranges. This reproduces the calculations. A repeat on new physical pages is a new experiment.

## Rebuild the candidate without editing a checkout

Set `BUSTER` to a checkout containing [f52284f6477a5f5e152c898d10e7bf29f80410f1](https://github.com/buster14a/buster/commit/f52284f6477a5f5e152c898d10e7bf29f80410f1). The pin is its tree `ee0e46f44f4734fb1315e51768bea11fe3b11a1f`. Put the pinned upstream LLVM 23.1.4 first on PATH. The release host used Arch Linux, glibc 2.44, LLD 23.1.4 and GNU ld 2.47. The [build log](build/controls.log) pins the tools, static C library and startup objects. A different CRT or toolchain can change the hashes. Use a fresh directory, a two-core allocation on the owner's build host, and no existing Buster build directory.

```sh
set -eu
rec=$PWD
work=$(mktemp -d)
bash build/rebuild "$BUSTER" "$work/release"
bash build/verify-release "$work/release"
bash build/check-chain "$BUSTER" "$work/chain"
```

The first command applies [one complete patch](build/lexer.patch) to an archive of the frozen `src`, uses the [two archived placement profiles](build/lean-profiles.sha256) and [startup order](build/pack-order), and links through [isolated.ld](build/isolated.ld). It verifies all eight executables and the alternative CRT executable. To build just pad zero, append `0` to `rebuild` and omit `verify-release`. The [clean rebuild](build/reproduction.log) matched every hash. The [patch-chain check](build/chain.log) independently reconstructs the variants and compares the final sources, including the two order inputs. It also checks the walk sources and the driver flag file against the original.

### Controls and intermediate programs

[rebuild-lab](build/rebuild-lab) assembles the separate recipes used for the controls, failed trials and diagnostic links in one fresh directory. It takes two build slots. It checks each program against the recorded hashes. The names under `bins` below are stage labels. Each path ends in `pPAD/buster-cc`, including the standalone optimizer copies.

```sh
bash build/rebuild-lab "$BUSTER" "$work/lab"
bins=$work/lab
```

| Name | Source and build route |
|---|---|
| `cc`, `opt` | Frozen direct and optimizer drivers with their own flags and links |
| `base` | A6, frozen direct driver with the fresh #7195 order |
| `embed` | A6 plus [the historical Embed patch](build/controls7195/embedded.patch), fixed optimizer pad |
| `embed2` | Same Embed source, optimizer position varied as well. Pad zero is identical |
| `first` | `first.patch` on Embed. Bad installed header lookup. Rejected before timing |
| `lazy`, `eager` | `lazy.patch` on Embed, then just `eager.patch` for the forced-start control |
| `full`, `placed` | `lazy.patch` then `full.patch`, and a separately ordered build of the same C. Review blockers disqualify both |
| `lean` | `lean.patch` on Embed, same two original flag families and inherited order |
| `twin` | [Restore a second scanner](build/twin) to `lean` at pads 0 and 2112, keeping the direct object |
| `order` | `lean` with a separate profile per driver and ordered sections |
| `packed` | `order` plus [guards](build/guards.patch), [module registration](build/modules.patch) and [startup grouping](build/pack-order) |
| `paired` | [Restore a private scanner](build/paired) only to the optimizer in `packed`. Use a fresh optimizer profile and the exact original plain objects of `packed` |
| `pool` | [Relink](build/pool) the same two `packed` objects once, allowing ordinary placement of optimizer constants |
| `seat` | [Exchange two equal-size tables](build/seat) in a single pad-zero probe. The private-name-only control must have identical load segments |
| `shifted` | [Repeat the fixed table exchange](build/extend-seat) across all pads. Keep the existing pad-zero image. Only the two startup workloads are timed |

The frozen [host flags](build/controls7195/host), [A6 order patch](build/controls7195/a6-layout.patch) and reference hashes come from the [#7195 record](https://github.com/buster14a/buster-performance/tree/aa5ca94d29/docs/measurements/dormant-optimizer-7195-2027-01-01). The historical control uses `base`, while this experiment's primary plain comparison uses `cc`.

For the placement-matched arm, run [build/paired](build/paired) from the separate lab root with no arguments to consume [its own archived profile](build/paired-profile.sha256). The wrapper does this automatically using two slots. To run just the private optimizer rebuild serially in the prepared lab before `paired` exists, use `CORES=1 bash "$rec/build/paired"`. For fresh training use a separate lab root after building `packed`, before `paired` exists. Copy `tools/layout-lean.patch` to `$PWD/layout-lean.patch` in that lab. Invoke `bash "$rec/build/paired" "$BUSTER" "$inputs"` there. The command instruments the optimizer only, using the same training recipe as for the shared program and a new private scanner. The direct object is already compiled. Use `paired:embed` in [the placement checker](tools/places). The active optimized scanner then comes from the optimizer object.

The [training recipe](build/train) uses the frozen `wf_layout` with [the two-input adaptation](tools/layout-lean.patch). Run from a separate build directory after producing `lean`, with `layout-lean.patch` copied there, before creating `lean-profiles`. Use `bash train "$BUSTER" "$inputs"`. Run the scripts with the archived profiles to reproduce the specific binaries. New training data may move the code. The placement flags come from the suffix of the direct driver's compile flags, starting at `-gline-tables-only`. The optimizer keeps its own code-generation flags, without IPRA and the four direct-driver tuning flags. The extra sectioning and block placement can affect generated instructions.

## Inputs and program checks

On an AVX-512 Linux host with Clang 23, LLVM tools, GNU binutils, strace, GDB and the frozen tree's gate dependencies, create a fresh pinned input directory. The working directory for its digest must contain the name `wavefront-inputs`. Include the host C, Clang and GUI development headers for the compiler gates.

```sh
git -C "$BUSTER" archive f52284f6477a5f5e152c898d10e7bf29f80410f1 | tar -C "$work" -xf -
clang -O2 "$work/src/buster/tools/ci/fetch-pinned.c" -o "$work/fetch-pinned"
inputs=$work/wavefront-inputs
"$work/fetch-pinned" wavefront "$inputs"
(
  cd "$work"
  export LC_ALL=C
  find -L wavefront-inputs -name .git -prune -o -type f -print0 |
    sort -z | xargs -0 sha256sum | sha256sum -c "$rec/checks/inputs.sha256"
)
```

The [combined release](build/packed.sha256) has no companion optimizer file in these checks. Give `--wf-opt` to select its optimizer. A bare `-O2` remains the original direct driver's spelling and behavior.

```sh
host=$rec/build/controls7195/host
src=$work/release
pads="0 528 1056 1584 2112 2640 3168 3696"
bash tools/source-proof "$BUSTER" "$work/ir"
bash tools/abi "$work" "$src" "$host" "$work/abi"
bash tools/guards "$src" "$work/guards" "$host"
bash tools/standalone "$src" "$work/standalone" "$host"
bash tools/symbols "$bins" packed "$src" "$work/elf"
python3 -B tools/symbol-map.py "$bins" | cmp - checks/linked-lexer.tsv
bash tools/static-origins "$bins" "$work/origins"
bash tools/specialization "$bins" "$work/special" "$src" packed
bash tools/review-codegen "$bins" | cmp - checks/review/codegen.tsv
bash tools/pair-proof "$bins" | cmp - checks/pair-proof.log
python3 -B tools/table-proof.py "$bins" | cmp - checks/seat-instructions.tsv
bash tools/fault-origin "$bins" | cmp - checks/fault-origin.txt
python3 -B tools/position-proof.py "$bins" | cmp - checks/position-proof.tsv
for arm in packed paired shifted;do
    bash tools/entry "$bins" "$work/entry-$arm" "$arm" $pads | cmp - "checks/$arm-entry.tsv"
done
bash tools/startup-order "$bins" "$inputs" "$work/startup"
bash tools/routes "$bins" "$work" "$work/routes" packed $pads
bash tools/reject-first "$bins" "$work" "$work/rejected"
bash tools/batch "$work" "$bins/opt/p0/buster-cc" "$bins/packed/p0/buster-cc" "$work/batch"
bash tools/matrix "$work" "$inputs" "$bins" "$bins/packed/p0/buster-cc" "$work/matrix"
```

The generated-program test uses `test/speedtest1.c` from [SQLite 3.53.2](https://www.sqlite.org/2026/sqlite-src-3530200.zip). [runtime-objects](tools/runtime-objects) checks its SHA-256. Run `bash tools/runtime-objects "$bins" "$inputs" "$speedtest1" "$work/runtime" lean packed`. It compares all 37 compiled units at every placement. Identical object bytes satisfy the generated-code check. We did not time generated programs.

The [standard gates](tools/gates) need a separate disposable **full checkout** of the frozen commit. The auxiliary source builds used A6's layout before the harness substituted the exact packed release binaries. Starting with that clean checkout, run

```sh
patch -d "$checkout" -p1 --fuzz=0 <build/controls7195/a6-layout.patch
patch -d "$checkout" -p1 --fuzz=0 <build/lexer.patch
(cd "$checkout" && sha256sum --quiet -c "$rec/checks/gate-source.sha256")
bash tools/gates "$checkout" "$inputs" "$bins/packed/p0/buster-cc" "$work/gates"
```

This runs the build, self tests, other release gates and sanitizer suite in four invocations. The optimizer adapter in that checkout only passes `--wf-opt` to the measured file. It is never timed. See [the four receipts](checks/gates).

For the separate combined-driver check use `bash build/asan-replay "$BUSTER" "$work/san"`. Run `tools/batch` and `tools/matrix` as above with `"$work/san/trial"` instead of the release and new output directories. Set `ASAN_OPTIONS=detect_leaks=1:halt_on_error=1` and `UBSAN_OPTIONS=print_stacktrace=1:halt_on_error=1`. The full matrix exits 1 on six libpng rows. In another fresh directory `bash build/asan-replay "$BUSTER" "$work/san-control" paste-control` isolates the [diagnostic-only change](checks/paste-diagnostic-only.patch). The same matrix there exits 0. [asan.patch](build/asan.patch) uses the CRT and the sanitizer's memory interceptors. The release entry is tested separately.

## New 9700X measurements

A fresh hardware run is optional. Only use the designated machine and its existing coordination tools for claimed measurements. The [recorded host](holds/setup.log) used Linux 6.18.50-2-lts, glibc 2.44, perf 7.2.9-1, logical CPU 2 and its sibling offline. The compiler builds came from the separate pinned build host. The measurement tools were built on Linux with the staged upstream LLVM 23.1.4. Use the same host libraries for the [instrument hashes](build/tools.sha256).

```sh
stage=$work/instruments
bash tools/build-tools "$BUSTER" "$stage"
bash tools/stage-programs "$bins" "$stage" "$inputs"
```

On this record's build host, a second build using the archived private optimizer profile reproduced [all nine diagnostic executables](build/rebuilt-controls.log), including the one table-swap probe.

The staging step checks full hashes, [real symbol positions](tools/places.c) and [mode probes](tools/modes.c). In a fresh private staging directory on the 9700X place `tools/`, `bins/`, `checks/`, `int.c`, the top-level `*.sha256` files and a real copy of `wavefront-inputs/`. The controller reads the new absolute list hash. Keep the historical receipts unchanged. Use the repository's [exclusive protocol](https://github.com/buster14a/buster/blob/f52284f647/docs/commands/benchpress.md). Run setup under one short hold. The following higher-level commands take their **own** holds, so never wrap the sequence in one lock.

```sh
bash tools/hold setup bash tools/setup
bash tools/validate cc:0 opt:2 base:0 embed:0 embed2:2 lean:0 lean:2 packed:0 packed:2 paired:0 paired:2 shifted:0 shifted:2
bash tools/profile packed0 0 cc base embed packed
bash tools/profile packed2 2 opt embed2 order packed
bash tools/run-sweep packed0 cc packed 0
bash tools/run-sweep packed2 opt packed 2
bash tools/small run packed0 cc packed 0
bash tools/small run packed2 opt packed 2
python3 -B tools/worst-copy packed0
python3 -B tools/worst-copy packed2
python3 -B tools/wide-interval packed0
python3 -B tools/wide-interval packed2
```

For the additional comparisons substitute the first four fields of [the sweep summary](tables/sweeps.tsv) or [the startup summary](tables/tiny.tsv) once per pair. For the other rotations, `tools/profile` takes a series name, level, and the four arm names in the order in its `counters/SERIES/arms.tsv`. Use `GROUP_LIST=G1` for `lean*` and `layout*`. The extra controls at two pads use `bash tools/hold LABEL bash tools/ctest-profile PAD GROUP` for each of `G1` and `G2`, and `ctest-route 2112 G1` for the argument-position test. Prepare the 220-file list via the startup checks first. Run `child-faults LEVEL PAD` and `file-trace UNIT` similarly (unpadded integers `1`, `56`, `216`, `220`), one hold for each invocation. For the additional matched controls run `bash tools/hold matched-setup bash tools/matched-diagnostics` once. Compare the generated `matched.sha256` with [diagnostics.sha256](build/diagnostics.sha256) using `cmp matched.sha256 "$rec/build/diagnostics.sha256"` when the record is available on the staging host. Use `ctest-matched` at both pads and groups, `match-children` at both levels and pad zero, and `match-trace` on 1 and 220. The pooled-constants control uses `pool-children` and `pool-trace`. Run [map-faults](tools/map-faults) under a separate hold per executable.

The [diagnostic controller](tools/seat-probe) uses pad zero, with eight sets for each ancillary measurement. Its per-process raw data remain separate from any gate. With the stage prepared as above, run

```sh
bash tools/hold check-seat-0 bash tools/check seat 0 0
bash tools/hold check-seat-2 bash tools/check seat 2 0
bash tools/hold seat-preflight python3 -B tools/seat-probe verify
GROUP_LIST=G1 bash tools/profile seat2 2 opt paired packed seat
GROUP_LIST=G1 bash tools/profile seat0 0 cc paired packed seat
bash tools/hold faults-seat-2 bash tools/map-faults seat 2
bash tools/hold faults-seat-0 bash tools/map-faults seat 0
python3 -B tools/seat-probe compare
bash tools/hold seat-postflight-fresh bash tools/seat-postflight
```

The separate eight-placement comparison uses `bash tools/small run table2 paired shifted 2` and `bash tools/small run table0 packed shifted 0`. It shares no decisions with the pad-zero diagnostic. Rebuild `shifted` with `bash "$rec/build/extend-seat"` after `seat` in the same lab. This step is included in `rebuild-lab`. The [byte check](tools/position-proof.py) verifies the load image against the unshifted compiler, including the original-order control used to disambiguate the two private symbol names. The [breakpoint proof](checks/shifted-entry.tsv) should match [the shared release](checks/packed-entry.tsv) after removing the first column.

The mapping diagnostic uses `bash tools/hold mapping bash tools/map-window` after staging both programs. It has no elapsed-time criterion. The helper maps only the first 256 KiB of a compiler's file privately, aligned to 64 KiB with file offset zero. It checks a fresh mapping for each pair of loads. [mapping.c](tools/mapping.c) and the [pinned helper hashes](build/mapping.sha256) document the test.

[The small sweep patch](tools/sweep.patch) adds the two-word combined optimizer command to the manifest and copied-file probes and lets `report` read the already staged run. It retains the alternating-sets schedule, stopping rule and comparator. [The other changes](tools/adapt.patch) adapt the native checks and counters to the same explicit route. No such tools were changed in Buster. The recorded `sweep-v2` reports are diagnostic and carry no PR speed receipt.

**Recorded details.** Embed used [v1](build/tiny-tools-v1.sha256) of the tiny controller, which printed the end of the outer command to whole seconds. The inner grant records both nanosecond timestamps and supplies the actual duration. [v2](build/tiny-tools-v2.sha256) retains the [inner end time](tools/grant-end.patch). The historical preflight footer said `32/16`. The 16 individual rows and 3,536 comparisons are authoritative. [The corrected footer](tools/footer.patch) gave [identical rows](small/preflight-footer-check). Pass `v1` or `v2` as the third argument of `tools/build-tools` for those exact historical scripts. Its default uses both corrections. The first Embed report originally had an empty machine label. Re-reading the same samples with the target CPU name restored changed that label alone.

[Two non-timing checks stopped during setup](checks/review/setup-rejections.txt). The initial header inventory missed relative opens and was repeated with descriptor paths. The table probe's postflight refused the existing preflight output names. The [postflight script](tools/seat-postflight) verifies and saves those six files, recompiles all six and compares the new bytes. The rejected checks generated no timing samples.

## Reconstruct the untimed traces

This step needs GCC, bubblewrap (`bwrap`), user namespaces and the x86-64 Linux library layout used by [trace/run](trace/run). Use the [DynamoRIO Linux build and checksum](trace/drversion) from #7195. Place its extracted tree under `$trace/dr` and supply the 87 target headers under `$trace/headers`, using [the paths and hashes](trace/headers.sha256). [headers](trace/headers) inventories the system headers under one hold using `strace -y`. The trace script uses a private mount namespace, a fixed code cache base, measured argument lengths, and directory names from the earlier record for the include filter. It compares all 220 output hashes before and after each trace. This is a reduced replay of header lookup on a different CPU. Absolute counts and timing are separate questions.

```sh
bash trace/run "$rec" "$bins" "$inputs" "$trace"
bash trace/run "$rec" "$bins" "$inputs" "$trace" front
bash trace/run "$rec" "$bins" "$inputs" "$trace" paired
python3 trace/map.py "$bins" "$trace/rows" "$work/ranges"
python3 trace/map.py "$bins" "$trace/paired" "$work/ranges"
python3 trace/map.py "$bins" "$trace/front" "$work/front-ranges"
```

The [mapping](trace/map.py) uses the sizes of text symbols, the linker stub section bounds, and the next symbol for two unsized CRT helpers. The offline reducer folds Clang's internal-linkage names back to their C names. User PC visits are a separate measurement from hardware instructions retired.

Only hashes, source, patches, receipts and text samples are published. Benchmark binaries, whole corpora, compiler build trees and perf data files are excluded. `<STAGE>`, `<WORK>` and `<HOME>` abbreviate machine paths. The original hashes and public manifest hashes are distinguished in the counter logs. Wait messages about other holders were omitted. Process owner names and addresses outside the static executable mappings are suppressed.

New measurement code, patches and text use the repository's [license](../../../LICENSE). Earlier tools and patches retain their original terms. Buster, its corpora, system headers, LLVM, Binutils and DynamoRIO are external inputs. See [the notices](../../../THIRD_PARTY_NOTICES.md).

---
Agent session: 6b375f34-4c50-83eb-9ebc-90b2ee08507c (Codex thread ID, no share URL exposed)
Model: OpenAI / GPT-6

Agent session: mcp:ce42779f-dab7-44af-b6dc-c973751ba082 (T3 thread ID, no share URL exposed)
Model: Google Antigravity / gemini-4-neon (thought_level=xhigh)
