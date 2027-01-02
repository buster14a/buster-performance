# Reproduce the two comparisons

## Check the archived measurements offline

Use this directory and the adjacent [original qualification](../relink-qualification-7187-2027-01-01) and [offline rule](../startup-position-7187-2027-01-01) directories. The needed files are [pinned by hash](checks/inputs.sha256). From this directory use Bash, GNU Make, coreutils, sed, grep, diffutils, patch, findutils, awk, xz, a C17 compiler and libm.

```sh
make -s replay
```

This checks the file inventory and the measured streams without launching a Buster compiler or connecting to the host. [The pair replay](offline.sh) regenerates all three sets of absolute lists and matches the original positions, [stage manifests](checks), [lock receipts](holds), raw hashes, controller source and launcher pins. It checks all children, including predecessors and successors, and requires exact counts, sizes above zero, clean exits via the launcher, zero major faults and complete sums. All 30 lock-wrapper logs were empty. [Their hashes](checks/queue.sha256) are checked against empty files. The [ledger](run.log) is in acquisition order. The two compressed logs in each [block](records) are the original text, compressed after transfer. Each header retains the original panel index zero. B000 through B029 identify the independent holds.

The [reader preparation](build/reader.sh) takes the receipt parser, hard-coded rotation expansion and middle-rank calculation from `f9debacd24`. It enlarges the inode table, records copy and slot, and skips absent arms only in the two-arm acquisition. It takes the sum and strict threshold functions verbatim from `17d835408a`. [pairs.c](pairs.c) reads the original two six-arm logs and 60 new two-arm logs. All 528 inodes in these logs must differ. [audit.awk](audit.awk) independently derives the Williams row and pairs from the raw counts and obtains the two ranks by counting frequencies. [strata.awk](strata.awk) checks copy weights and order against the original and tabulates both distributions. The replay rejects 13 damaged streams after checksum verification. The wider, historical replay was also run offline and reproduced the original stop and [36 negative checks](checks/prior-replay.log).

## How the frozen inputs were recovered

The prior disposable copies were gone. David authorized exact reproduction of just the four pinned compiler images. [four.sh](build/four.sh) uses the object and individual image targets of the original recipes, skipping their broad build targets. It verifies the original order files, profiles, toolchain, runtime and the [four executable hashes](build/four.sha256). No layout was adjusted. See [the build receipt](build/four.log) and [probe receipt](build/probe.log). The source patches in that recipe are the archived trial inputs applied only to temporary exports of Buster.

The following records the preparation, separate from offline replay. It requires the five original sibling records referenced by the [historical recipe](../relink-qualification-7187-2027-01-01/REPLAY.md) at `f9debacd24a160b21bbf7d67d027861209cfe9d1`. Their Git trees were unchanged at `17d835408a81b1615703522ba4b08997b1f7bf2a`. Use a Buster checkout containing `f52284f6477a5f5e152c898d10e7bf29f80410f1`, the three [pinned packages](../directive-helpers-7187-2027-01-01/build/packages.sha256), LLVM 23.1.4 from that Buster revision's `src/buster/tools/ci/hosted-tools.lock` first on PATH, Debian 13 and GCC 14. Set BUSTER, PACKAGES and WORK to absolute paths, with WORK empty.

```bash
set -euo pipefail
export BUSTER PACKAGES LC_ALL=C SOURCE_DATE_EPOCH=1700000000
unset CPATH C_INCLUDE_PATH CPLUS_INCLUDE_PATH
r=$PWD
h=$(realpath ../directive-helpers-7187-2027-01-01)
mkdir "$WORK"/{images,probe,plain,traced}
(cd "$WORK/images" && bash "$r/build/four.sh")
(cd "$WORK/probe" && make -sf "$h/prepare.mk" BUSTER="$BUSTER" prepare inputs)
plain=/home/david/buster-fast-bench/7187-ctrl-pair-6b38a4c7
traced=/home/david/buster-fast-bench/7187-neon-pair-6b38a4c7
(cd "$WORK/plain"
 bash "$r/build/stage.sh" "$WORK/images" "$WORK/probe/stage" "$plain"
 bash "$r/build/controller.sh"
 cmp freeze.sha256 "$r/checks/freeze.sha256")
(cd "$WORK/traced"
 bash "$r/build/stage.sh" "$WORK/images" "$WORK/probe/stage" "$traced"
 cmp lists.sha256 "$r/checks/trace-lists.sha256")
```

These two 53-byte names reproduce the archived absolute list hashes. Each stage contains the pinned launcher, the four binaries, all 221 source checksums and the original source lists with that stage's prefix. Only the two indicated lists ran. The executable copies have the same `/dev/shm/wf7187-units.XXXXXXXX/a04c00` through `a05c03` naming as the historical block. The command was `BIN -O0 -w -c INPUT -o OUTPUT`. The launcher inherited only `PATH=/usr/bin:/bin`, `LC_ALL=C` and `SOURCE_DATE_EPOCH=1700000000`. It added two pointers and 40 bytes of padding and verified seven arguments, 12 pointers and 332 string bytes. Every child had to produce a fresh, regular nonempty object. [Sizes](tables/objects.tsv) also agree with the historical targets. This does not test object equivalence.

The untraced stage ran [untraced.sh](untraced.sh) once with no arguments, with one lock per block and a 100-second timeout inside it. Each round visits both arms at pad 0, then both at pad 1056. The [only recorder changes](pair.patch) restrict lists and programs and update the count. The other four programs and unrelated placements are absent. The six-slot numbers are the original positions before projection. They preserve the relative order and copy rotation of the two remaining arms. The launcher executes every source in its original list order. No gate or online decision ran.

The original measurement code and adaptations are under [Apache-2.0 WITH LLVM-exception](../../../LICENSE). The external inputs retain [their terms](../../../THIRD_PARTY_NOTICES.md). No compiler executable, package, corpus or binary perf capture is included.

## Trace and cross-checks

[Gemini 4 Neon xhigh](checks/neon.txt) acquired the trace from the separate 53-byte stage prepared above. Its [scripts](trace/scripts) and [pins](trace/pins) were named `trace-scripts` and `trace-pins` on the host. [run-all-waves.sh](trace/scripts/run-all-waves.sh) ran once. One host inspection and seven four-round holds used the 9700X lock with a timeout of 105 seconds per hold. Each cycle used every copy once and covered both orders twice for each pad. `wave` in the output is this same cycle. The stage kept the same 16 physical executable files until all the holds completed. [The launcher command](trace/scripts/trace-wave.sh) ran under `perf record -e minor-faults -d -c 1` with inheritance and a cleared environment, followed by the same three variables. The [host receipt](trace/host_info/env.txt) reports the running kernel from uname. The installed package version differs.

The [streams](trace/streams) contain compressed perf script text, child counts in .out, launcher receipts in .err, and the final event statistics in .stats. The collection script omits unrelated kernel-module mappings and replaces numerical kernel IPs with zero while keeping symbol offsets. [The packaging recipe](trace/scripts/package-evidence.sh) uses these files and the ELF tables. The publication trims trailing spaces in static disassembly and readelf text. [Focused compiler instructions](build/sites.txt) come from `bash build/disassemble.sh "$WORK/images"` with GNU binutils 2.44. The two local macro arrays share a symbol name. The source operand of the direct call identifies the one used. The glibc excerpts refer to [glibc 1848099f](https://github.com/bminor/glibc/tree/1848099f063e99d4ffecbd7667766d54862398b9) under [its terms](https://github.com/bminor/glibc/blob/1848099f063e99d4ffecbd7667766d54862398b9/COPYING.LIB).

The top-level replay also runs the [trace replay](trace/Makefile). It regenerates the [baseline](trace/baseline), decompresses all 112 streams, rebuilds the C and awk joins and compares every recorded table. It tests ten changes to private copies of the trace data, including loss, inode reuse and a divergent fixed event in one round. The [independent join](join.sh) checks the executed order against the original six-arm logs and pairs the same launch on each side. [events.awk](events.awk) parses fork, exec, stack maps and child events from the perf text again, without using the C classifications. [elf.sh](elf.sh) independently verifies the direct symbol digests against the original audit. [sites.awk](sites.awk) checks the first touch on page `0x432000` and the remaining sequence in section-relative coordinates. The two `EXTRA` labels in a file's symbol diff identify the two unmatched instructions. They do not measure a net extra page.

To repeat the sanitized reader checks with Clang and its runtimes installed, use the following command. This is offline only.

```sh
make -s replay CC=clang CFLAGS='-std=c17 -O1 -Wall -Wextra -Werror -g -fsanitize=address,undefined -fno-omit-frame-pointer'
```
