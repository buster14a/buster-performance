# Offline replay of the 112-child trace

From this directory run

```sh
make -s replay
```

Keep the complete sibling [startup-00162 record](../startup-00162-7187-2027-01-01) alongside it, including its 216 archived diagnostic launches. [history.sha256](history.sha256) pins its inventory. The other studies provide context. Neither the compiler images nor a connection to the measurement host is needed. The default Make target only compiles and runs offline readers. It launches no Buster process.

Use Bash, GNU Make, coreutils, findutils, sed, grep, diffutils, awk, xz and a C17 compiler on Linux x86-64. [replay.sh](replay.sh) decompresses copies under `TMPDIR`. The case-sensitive directory names and empty lock-wrapper logs are part of the record. A second check with Clang and its sanitizer runtimes is

```sh
make -s replay CC=clang CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all'
```

## What is verified

1. Check [the record inventory](SHA256SUMS), [frozen controller](freeze.sha256), both historical slot streams and all earlier trace events. [schedule.awk](schedule.awk) independently verifies the forward or reverse seven-slot order and projects the two pairs from the actual receipts. [controls.awk](controls.awk) reads both archived direct and optimized medians and paired totals. The original C reader verifies every historical ordered fixed sequence, address and IP against the earlier image maps.
2. Decompress each `evidence/raw/NNN.script.xz`. Verify all 465 entries in [the host manifest](evidence/acquired.sha256) against these expanded streams, output and error receipts, perf statistics, copies, directories and lock logs. The manifest digest is in [run.log](evidence/run.log). Check the lock owner, host, CPU, runtime, file and controller pins, copy inventory hashes before and after each cycle and every observed slot.
3. [receipts.awk](receipts.awk) binds each [launch](tables/launches.tsv) to its original round, list digest, stack footprint, binary, copy and inode. `original_minflt` comes from the earlier singleton log. `wait4` comes from the current trace. The columns must stay separate. Check fresh output size, rusage arithmetic, child and launcher major faults, and event totals.
4. [reader.c](reader.c) joins fork, exec, maps, sampled events and exit per stream. The address and IP are hexadecimal. Numerical kernel IPs are zero. [events.tsv](tables/events.tsv) has every child sample in order. DSO file offsets resolve both glibc instructions. The post-exec ELF association uses [allocated sections](build/sections.tsv) and the executed inode, including the anonymous BSS extension. The [child totals](tables/children.tsv) retain the unsampled difference and unclassified sampled count separately.
5. [pairs.awk](pairs.awk) forms X minus Y within one round and placement and checks the full identity for every row of [pairs.tsv](tables/pairs.tsv). Use its zero-based `x_index` or `y_index` as the three-digit raw file stem. For example, [000](evidence/raw/000.out) and [001](evidence/raw/001.out) are the first t7s and t5s pair. `d_compiler` sums text, read-only and BSS differences. `d_launcher` sums spawn and entry. `d_stack` sums kernel and user stack faults. Add `d_gap` and `d_unknown` to those three terms to recover `delta`.
6. [audit.awk](audit.awk) reads the original perf text a second way. It checks all process boundaries, mapping owners, stack bounds, the libc offsets, order and multiplicity of the image events against the prior sites, and the changed first reader. All six regenerated tables must compare byte for byte. [negative.sh](negative.sh) tests altered copies behind the checksum checks. A failed comparison or a crash cannot substitute for the intended rejection.

Expected results include 8,512 fixed events, 56 pairs, sums −3 and −1, and 16 rejected mutations. The checks test this archived result. They never select a favorable block.

## Provenance of the four files

The following documents **build-only** reproduction on Debian 13 if the matching images are no longer available. This is separate from replay. The recorded measurement is closed.

* Use a Git checkout of [Buster f52284f647](https://github.com/buster14a/buster/tree/f52284f6477a5f5e152c898d10e7bf29f80410f1) as `BUSTER`, an empty `WORK` directory, and the matching [upstream LLVM 23.1.4](https://github.com/buster14a/buster/blob/f52284f6477a5f5e152c898d10e7bf29f80410f1/src/buster/tools/ci/hosted-tools.lock) first on PATH. Set `PACKAGES` to the three [pinned packages](../directive-helpers-7187-2027-01-01/build/packages.sha256). The required glibc package digest starts with `57c098d5`. The similarly named generic package has different bytes. Use absolute paths.
* Keep all the sibling `*-7187-2027-01-01` records from [17d835408a](https://github.com/buster14a/buster-performance/commit/17d835408a81b1615703522ba4b08997b1f7bf2a) for the frozen inputs and make rules. The isolated headers, runtime, pad objects, shared driver objects and original symbol orders come from those records. [rebuild.sh](build/rebuild.sh) selects only four final images. Its hashes and [the build receipt](build/rebuild.log) must agree.
* The historical launcher recipe also builds the static placement checker. The recorded launcher matched [probe.log](build/probe.log). Retrieve only `tests/single-exec/00162.c` from [c-testsuite 5c7275656d](https://github.com/c-testsuite/c-testsuite/blob/5c7275656d751de0e68b2d340a95b5681858ed07/tests/single-exec/00162.c) into the location in [inputs.sha256](pins/inputs.sha256), in the probe stage.

```bash
set -euo pipefail
export BUSTER PACKAGES LC_ALL=C SOURCE_DATE_EPOCH=1700000000
unset CPATH C_INCLUDE_PATH CPLUS_INCLUDE_PATH
r=$PWD
mkdir "$WORK/images" "$WORK/probe"
cd "$WORK/images"
bash "$r/build/rebuild.sh"
bash "$r/build/sections.sh" | cmp - "$r/build/sections.tsv"
bash "$r/build/stack.sh" | cmp - "$r/build/stack.tsv"
for arm in t5s t7s; do
    objdump -d -Mintel --start-address=0x55fffd --stop-address=0x560007 "$arm/p3168/buster-cc"
done | cmp - "$r/build/crossing.txt"
cd "$WORK/probe"
make -s -f "$r/../directive-helpers-7187-2027-01-01/prepare.mk" BUSTER="$BUSTER" prepare
cd stage
# After installing the pinned source file
sha256sum -c "$r/pins/inputs.sha256"
```

## How the closed measurement ran

The original 53-byte stage in [pins/list](pins/list) contained the four files under `bins/`, the launcher under `tools/`, one input, `pins/`, `freeze.sha256`, [run.sh](run.sh) and [trace.sh](trace.sh). The host verified their hashes after transfer and again under lock. The last three lines of [transfer.log](build/transfer.log) are the CPU 2 sibling list, list length including newline and ASLR setting.

The controller ran once. Each of seven cycle holds used the owner's `exclusive.sh`, a 105-second timeout and CPU 2. All copies were created once under the first hold. The original arm filenames and copy order survived in both directories until the last hold. Each perf invocation inherited one launcher's descendants. It recorded minor faults with data addresses at period one. After each launch, the controller saved the full per-process script text except kernel module maps, redacted numerical kernel IPs, saved the aggregated stats and retained both receipts. The text was compressed losslessly after download. No binary perf captures, executable images, corpus files, or distribution packages are included.

The source adaptations refer to [41a4c0f669](https://github.com/buster14a/buster-performance/commit/41a4c0f669e378013720a720df79736debb5760d). Original material uses [Apache-2.0 WITH LLVM-exception](../../../LICENSE). Upstream materials retain [their terms](../../../THIRD_PARTY_NOTICES.md).
