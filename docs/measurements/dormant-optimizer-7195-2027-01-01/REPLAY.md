# Rechecking the disposable trials

## Verify the published measurements

From the repository root, enter this record and run the [replay script](tools/replay). It needs Git, Bash, GNU tar, sha256sum and Python 3.12 or later. No compiler, benchmark host or third-party Python packages are needed for this check.

```sh
cd docs/measurements/dormant-optimizer-7195-2027-01-01
bash tools/replay
```

[The raw revision](https://github.com/buster14a/buster-performance/tree/2f10dc6b5225d0e21f1d547bcd91206c9f617a09/docs/measurements/dormant-optimizer-7195-2027-01-01) contains 302 files. Both commits are on the same history. A shallow clone may need to fetch the raw commit from `origin` the first time. The script checks [SHA256SUMS](SHA256SUMS), extracts only this record to a temporary directory, verifies [RAW.sha256](RAW.sha256) and [ARCHIVED.tsv](ARCHIVED.tsv) and runs the offline checks there. The expected last line is `Replay agrees with review.txt.` The files in the working tree are left alone.

If the data are already present in an exported copy containing both [public](SHA256SUMS) and [raw](RAW.sha256) files, verify it directly without Git or network access.

```bash
set -euo pipefail
sha256sum --quiet -c SHA256SUMS
sha256sum --quiet -c RAW.sha256
python3 -B tools/recheck.py | cmp - review.txt
```

[The captured output](review.txt) includes exact ratios, all the retest decisions and the control ratios. For each `cell` line the columns are arm, workload, pad, first ratio, deciding ratio, deciding control, copy spread, rounds and upper bound if stopped early. The `startup` lines give arm, workload, pad, attempts, first ratio, deciding ratio, between-files lower and upper limits, between-rounds ratio and additional faults per file.

## Rebuild A6 and Embed without editing the compiler checkout

Use the [frozen buster tree](https://github.com/buster14a/buster/tree/f52284f6477a5f5e152c898d10e7bf29f80410f1) and the [pinned prior record](https://github.com/buster14a/buster-performance/tree/a60932a6805ac481e87fe5fefd5bdc06e1846a5f/docs/measurements/one-engine-trials-7195-2026-12-31). Rebuild on a host with the same LLVM, static libraries, CRT and kernel headers. The original build used the build host's Arch userspace, glibc 2.44, upstream Clang and LLD 23.1.4, and the Zen 5 flags in [host](build/host). Exact tool hashes are in [toolchain.log](build/toolchain.log). Differences in static libraries can change the binary hashes.

```sh
# Put the pinned toolchain first on PATH. The output directory must be new.
bash build/rebuild /path/to/buster ./fresh-7195 0
# Omit the final 0 and use another fresh directory for all eight pads.
```

The [fresh p0 replay](build/replay-0.log) reproduced both executable hashes on the build host. The [patch-only check](build/patch-check.log) also shows the four patched file digests from a fresh source export. The only paths patched are `src/buster/app/{cc.layout,cc.order,cc.c,opt.c}`. The [driver patch](build/embedded.patch) requires the [linker rule](build/ro.ld) and separate optimizer compile and link commands in [build/rebuild](build/rebuild). Applying the driver patch in isolation cannot produce the combined executable.

The [plain layout patch](build/a6-layout.patch) is the original A6 profile and symbol order. Use the same profile for both sides. The script applies the archived A6 layout and order, compiles and verifies the plain program, then applies the two-file driver patch. It links the private constants with the same `cc.ld`, order, plain flags and pad as A6. It verifies the only public optimizer definition with LLVM nm, verifies that `.dormant_ro` exists and checks both executable hashes. This script is the self-contained build recipe. The other scripts are the actual experiment commands and assume their original working directories and the frozen input collection.

- **Link** uses [the control build](controls/build). A1 is the unmodified optimizer unit compiled using the `buster-opt compile` line of frozen `drivers.flags`, the same host flags and pad zero. It stays fixed because these trials time the plain side. Only defined A1 symbols are prefixed to avoid link and order collisions. The optimizer object is a direct input with no section garbage collection. [The before/after checks](build/base.log) confirm the exact same plain `cc.o` and `pad.o` per pair. All eight plain executables match [A6.sha256](build/A6.sha256). Using the retained original A6 objects at pad zero independently gave `173ddce3ef594e3e9bfe06186189299f4a0b75e0d63ac4440bf432efa1e1fff8`, the same Link digest.
- **Live** used [the superseded handoff](controls/dispatch.patch). **RO** relinked Live with [ro.ld](build/ro.ld). Both are retained for diagnosis only. [The alternate-entry test](build/main-test) deliberately invoked the defective version with core dumps disabled, and then tested the replacement. **Batch** is A4R with one conditional around call checking, using the same profile to isolate this change.
- **Embed** uses no symbol-rewriting step. It has a single startup and a separately compiled optimizer. The compiler source, flags and linker rule are all required to reproduce it. This trial uses `exit` on the cold path, which already terminates execution. The measured source leaves the attribute on that helper unchanged.

## Instruction accounting

The pad-zero executable hashes are listed in [the binary map](trace/binaries.sha256). Run `objdump -d -Mintel --no-show-raw-insn -w` on each binary, storing the result as `ARM.asm` beside a scratch copy of the `.pcs.0` and `.pcs.1` files. Run `bash by-function` there. It rejoins each pair of parts into one PC list. It rejects a PC not found in the disassembly. The first two columns of each `.pcs` file are hexadecimal program counter and execution count. The `.strings` sidecars count the first arguments of `strlen` that point inside static image data. These are counts of the original application instructions, with no profiler instructions included. All targets are single-threaded non-PIE executables. The trace compares user instructions and direct observations of individual paths. The 9700X PMU supplies the totals used for decisions.

For a new trace use the public DynamoRIO Linux archive identified by [drversion](trace/drversion), extracted under `dr/`. Build [pc.c](trace/pc.c) with the following command.

```sh
gcc -O2 -DLINUX -DX86_64 -Idr/include -fPIC -shared -o probe.so pc.c -Ldr/lib64/release -ldynamorio -Wl,-z,now
```

[The trace invocation](trace/trace) uses the source paths of the earlier counter run, one application instruction per block and a fixed DynamoRIO cache base. [The private mount setup](trace/sysroot) reproduces these spellings on the Cloud CPU. Place the input sources in `originals/inputs/corpus/sqlite/` and binaries in `originals/bins/`. Map the 195 actually opened target headers in [headers.sha256](trace/headers.sha256) under `headers/`. For the final trace I mirrored additional directory-entry names from [inc.names](trace/inc.names) as empty directories where the header subset lacked them, so the include-directory filters would see them. This is a reduced replay of header lookup. It does not duplicate target filesystem ordering, OS metadata or CPU counters. Objects for all eight arms matched the original SQLite and shell digests. The extra Batch and Embed traces ran with the same command and those arm names. The published invocation includes both in the list. The runs used for the table finished with no trace errors. Early exploratory traces with automatic DynamoRIO placement intermittently raised SIGILL. The fixed `-vm_base 0x20000000` and single-instruction blocks gave clean complete runs. None of the traces were timed.

## Target protocol

The [archived sweep controller changes](controls/wf_bench_trial_a_glue.patch) cover uploads and variant selection. The stock alternating-sets timing, raw format, stopping bounds and 1.01 decisions are unchanged. The SHA-256 of the specific harness is in each manifest. The existing A6 sweep provided the exact pinned input tree. Each new comparison used a fresh copy. The `link-`, `live-` and `embed-` identifiers in the two-program manifests are derived from executable hashes. They are disposable bundle labels, never Git commits. The stock report prints them in its revision and tree fields. No qualification for a pull request is implied.

Every target test had a short exclusive hold. Timing controllers used the standard comparison queue, with CPU 2's sibling offline, `SOURCE_DATE_EPOCH=1700000000`, and the eight pads 0 through 3696 in steps of 528. First passes used two sets of four executable copies, in alternating order, counting the second of consecutive runs after warmup. A first ratio above 1.01 requires a fresh four-set, 25-round retest. The worst unrounded deciding cell counts. The startup tests used the archived two-order launcher with independent files, 25 rounds, fresh output, the exact integer threshold and the between-files wall estimate. The ctest220 fault difference is divided by 220. The timing rule and the separate startup fault observation are reported individually.

[The checks](tools/recheck.py) compare the TSV counts to each raw perf event, replay the schedule and counter validation, verify object and message hashes, re-read the stock reports and sample streams, and recompute the tiny-file decisions. `counts` contains 2,304 slots over four event groups, `ro-counts` 256, and `final-counts` 1,024. Each job interleaved all its arms over four independent file copies. The bootstrap intervals in the counter summaries apply only to those copies. Trace counts, medians of hardware counts and wall-time ratios are different measurements.

The analysis and measurements were coordinated in Codex with Google Antigravity `gemini-4-neon` at `thought_level=xhigh` in the original #7195 T3 thread. The compiler repository was left unchanged. The public evidence includes no compiler executables or third-party headers.

## Provenance and path substitutions

The [input and build notes](controls/original-inputs.md) and original control patches come from the earlier record at `a60932a6805ac481e87fe5fefd5bdc06e1846a5f`. Paths inside those historical notes are relative to that record. Its harnesses supply the source of the sweep, counter and output checks. The scripts under `tools/tiny` and `tools/final` adapt the pair names, input list, target directories and timeout for these runs. The archived driver and hold commands assume the original staging directories and the Ryzen owner's queue. The standalone build and offline verification commands above do not depend on those directories.

The original working tree, target stage, benchmark parent and home prefixes are abbreviated as `<WORK>`, `<STAGE>`, `<BENCH>` and `<HOME>` in the public copies. Wait messages containing other commands were removed. The public counter manifests substitute `<STAGE>` for the target path. Each corresponding run metadata file retains `manifest_sha256` for the measured path and adds `public_manifest_sha256` for the published spelling. The measurements, executable hashes and raw perf events are unchanged. Some diagnostics and the shell object include absolute path strings, so compare both sides at identical paths. For a trace, set `TRACE_STAGE` to the desired absolute prefix for `inputs/corpus/sqlite` in the isolated mount namespace. Different spellings can change the shell reference digest.

New measurement code, patches and prose use the project default terms. Historical scripts and patches retain their original terms. Clang, LLD, GNU Binutils, DynamoRIO, the system headers and all corpora were external tools or inputs. See the [repository license](../../../LICENSE) and [notices](../../../THIRD_PARTY_NOTICES.md).
