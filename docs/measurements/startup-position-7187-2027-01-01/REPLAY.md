# Replay the first-position investigation

## Offline verification

Use this directory and the adjacent `startup-aa`, `startup-00162`, `relink-qualification`, `startup-00129` and `directive-helpers` records, plus `shared-lexer` for the disposable launcher patch. Each has suffix `-7187-2027-01-01`. Their inputs are pinned at [ccd3cf5a88](https://github.com/buster14a/buster-performance/commit/ccd3cf5a885e23f4d29d4b303785ce9daedf58bf). Use Bash, GNU Make, a C17 compiler and libm, GNU coreutils, findutils, awk, grep, sed, patch, diffutils and xz. From this record run

```sh
make -s replay
```

There are no network or benchmark commands in that target. It builds readers in temporary directories. The expected terminal trace check is `REPLAY_ALL_OK`. A successful replay verifies evidence, without asserting a qualification result.

* [The main recipe](Makefile) verifies the exact inventory and hashes, [pinned earlier logs](history.sha256), source and launcher pins, all 14 list files, placements, 56 distinct origin files, the hold ledgers and raw hashes. `A000` through `A199` are fresh. The identically numbered A000–A099 in [the earlier study](../startup-aa-7187-2027-01-01/records) are separate. The [archive tables](tables/archive) use those earlier counts only.
* The [reader](offline.c) takes the original 28-round rotation table and receipt checks from [the earlier reader](../startup-00162-7187-2027-01-01/decide.c) with the [A/A adaptations](../startup-aa-7187-2027-01-01/reader.patch), room for 28,360 distinct inodes and the [launcher exception log](exceptions.patch). It checks every child, including fillers, the per-launcher sums and both list digests. The [audit](audit.mk) independently sums and sorts 7,270 groups, including the 270 groups of 28 position targets. It tests 27 damaged streams after checksum verification. The [historical contrasts](historical.h) come directly from the pinned logs. The [extra review checks](diagnostics.awk) independently summarize the three-bin distributions and child and launcher transfer. The original acquisition-specific checks are independently available via `make -s replay` in each earlier directory.
* [The intervention replay](touch/replay.mk) checks the source patch against the pinned reconstructed launcher source and recorder, verifies 12 more holds, checks each parent read, regenerates the block sums and intervals, and tests five corruptions. [The argument-page replay](gap/gap.mk) checks the hold, all 28 child receipts and their period-one events. The [gap reader](gap/check.awk) calculates the observed and predicted columns separately.
* [The trace replay](trace/Makefile) checks Neon's 12 measured and two static inspection holds. It expands the 216 [event streams](trace/streams), builds [the extractor](trace/extract_records.c) and regenerates the records from the actual perf text, child counts, stderr receipts, aggregate event statistics, lists and ELF tables. It regenerates the seven [trace tables](trace/tables) and tests two corruptions. [Independent joins](trace/crosscheck.awk) match source, process, copy, executable digest, reported sums and order, resolve both pre-exec offsets from each launcher's maps, and verify stack bounds and ordered fixed sites in all four waves.
* For a second implementation of the C runtime checks, use `make -s replay CC=clang CFLAGS='-g -fsanitize=address,undefined -fno-omit-frame-pointer -std=c17 -O1 -Wall -Wextra -Werror'` with the corresponding sanitizer runtimes installed.

## Inputs and launch shape

Neon rebuilt the eight t7s executables from [Buster f52284f647](https://github.com/buster14a/buster/tree/f52284f6477a5f5e152c898d10e7bf29f80410f1). The [reconstruction instructions](../startup-00162-7187-2027-01-01/REPLAY.md#rebuild-the-binaries) and [input packages](../directive-helpers-7187-2027-01-01/build/packages.sha256) specify the pinned runtime and linker. Stop after rebuilding and verifying t7s. None of the historical competitors needs to run. The same [eight hashes](trace/build/candidate.sha256) were checked at transfer and on the 9700X. The three original probe executables and `places-script` matched byte-for-byte in two independent preparations. [Local toolchain](freeze/toolchain.txt) · [Neon configuration](freeze/neon.txt).

The [prior probe recipe](../directive-helpers-7187-2027-01-01/prepare.mk) targets `prepare inputs` reconstruct `fault-child.c`, `tools/fault-child`, `tools/places` and the pinned inputs. The local preparation fetched the same c-testsuite commit `5c7275656d751de0e68b2d340a95b5681858ed07` directly via Git and checked all source hashes. Follow the [A/A stage instructions](../startup-aa-7187-2027-01-01/REPLAY.md#reconstruct-the-measured-inputs) for `tools/capture` and `tools/places-script`. Substitute this record's [stage.mk](stage.mk) for `prepare.mk` when constructing the final stage. From the probe stage, with `record` set to this directory's absolute path, prepare the metadata and position controller using `make -sf "$record/stage.mk" setup stage="$stage"`. It uses Debian GCC 14.2.0-19. Use `make -sf stage.mk duplicate` after transferring stage.mk, the generated files, probes, source files, directory links and just `bins/t7s` to the measurement stage.

The recorded untraced stage was `/home/david/buster-fast-bench/7187-pos-6b3822799e9c01`. Neon's stage was `/home/david/buster-fast-bench/7187-pos-trace-196ce2b5`. These names reconstruct historical list hashes. A new measurement needs its own 53-byte directory and regenerated absolute list hashes. [F/B/L](lists) use the identical literal 108-byte target path within each stage. The only filler aliases are two links to `single-exec` with the same length. The two child commands were `BIN -O0 -w -c INPUT -o OUTPUT` and `BIN --wf-opt -O2 -w -c INPUT -o OUTPUT`. The launcher received only `PATH=/usr/bin:/bin`, `LC_ALL=C` and `SOURCE_DATE_EPOCH=1700000000`. Padding was 40 bytes and two or one extra pointers respectively. The launcher checked 12 pointers, 332 or 341 string bytes, list order and digest, a new nonempty object, successful exit and cleanup. Object size is not a correctness test.

## What ran on the 9700X

Every measurement used `exclusive.sh` once per block with task attribution, timeout, CPU 2 alone, its SMT sibling offline, 4 KiB pages and ASLR 2. Queue wait time is outside the measurement. The runs used no production invocation or timing gate.

1. **Untraced.** The stage ran `make -sf measure.mk run` once. [measure.mk](measure.mk) writes all 230 holds [in order](run.log). The pinned capture was called with block index zero on seven t7s slots. That is why the raw headers all read `# block 0`. Nothing evaluated the counts on the host. [position.c](position.c) uses only slot zero (named t4p in receipts, bytes t7s). [A000](holds/A000.log), [P000](holds/P000.log) and [the final ledger](COMPLETE) bind every uncompressed stream. The publication compresses each log with xz. Empty lock-wrapper stderr files are represented by their hashes.
2. **Parent read.** Reconstruct the verified `fault-child.c` in a separate scratch directory. Copy this record's `position.c` and the sibling startup-00162 `capture.c` and `screen.h` there. Apply `patch -sp1 --fuzz=0 < "$record/touch/probe.patch"`. Check [the four hashes](touch/sources.sha256). Build `clang -O2 -Wall -Wextra -Werror -fPIE -pie fault-child.c -o tools/prime-child` and `gcc -std=c17 -O2 -Wall -Wextra -Werror position.c -o tools/paired`. Use `ln tools/prime-child tools/other-child`, preserving this hard link on transfer. [The relocations](touch/relocations.txt) resolve the actual libc functions. After the main ledger closed, `make -sf touch/run.mk run` acquired all 12 blocks under the [corrected schedule](https://github.com/buster14a/buster-performance/commit/8991ed18db0388c472ff5845e8bc25bdddcac303). Its [freeze](touch/freeze.sha256) hashes to `e8e3c41106cb3048ee46843f4af9a6fb9398807b14c16b056b7f8f0b6dd92a08` in every receipt.
3. **Boundary check.** This additional diagnostic was designed after tracing and was not precommitted. The separate [G000 hold](gap/G000.log) ran `make -sf gap/gap.mk run` through the same stage and pinned launcher. It used the same executable copy for four sets of seven argument sizes, reversing alternate sets. High addresses in this compact test are classified as `high`. [Every event log](gap/events) and receipt is retained.
4. **Position trace.** [The trace driver](trace/scripts/run-all-blocks.sh) and [per-block recipe](trace/scripts/trace-block.sh) show the exact period-one command. A single pad-0 setup triplet preceded the balanced series and is excluded from all estimates. The driver expects its scripts at the root of its own stage, the named pins, the original probes and the nine trace lists. Each matched triplet uses one of four copies per hold. The raw lock-wrapper logs in the two `queue` directories, `touch/queue` and `gap` include only the joint #7187 sessions. The waiting messages precede lock acquisition. File `r00_F_0` denotes round 0, list F, first launcher in the triplet. `.out` contains one-based index, minor faults, major faults and object bytes. `.err` has the receipts. `.stats` contains the aggregate part of the perf report. `.script.xz` is the compressed text of perf script after the collection filter. Numeric kernel IPs are replaced with zero, retaining symbol and offset. The initial extraction was checked against the original text before redaction. Binary perf captures are excluded. [Host metadata](trace/host_info) and [focused disassembly](trace/disasm) record the actual libc and launcher. The [second inspection](trace/holds/host-spawni.log) gives the additional objdump command.

For an optional check with the rebuilt executables, set `images` to the directory containing `t7s/`. GNU nm versions can order aliases at equal addresses differently. Compare the full symbol sets after sorting and use the recorded order for attribution.

```bash
set -euo pipefail
export LC_ALL=C
for pad in 0 3168 3696; do
    file="$images/t7s/p$pad/buster-cc"
    nm -nS --defined-only "$file" | awk 'BEGIN{OFS="\t"; print "addr","size","type","name"}
        NF==4 && $3~/^[BDTWbdrt]$/{print $1,$2,$3,$4}' | sort | cmp - <(sort "trace/elf/t7s-p$pad.symbols.tsv")
    readelf -WS "$file" | sed -nE 's/^ *\[ *[0-9]+\] +//p' | awk 'BEGIN{OFS="\t";print "section","vaddr","file_off","size","flags"}
        $7~/A/{print $1,$3,$4,$5,$7}' | cmp - "trace/elf/t7s-p$pad.sections.tsv"
done
```

Original measurement code and adaptations follow [Apache-2.0 WITH LLVM-exception](../../../LICENSE). The launcher, capture and list adaptations are from the pinned sibling records. The glibc disassembly identifies offsets in the measured [glibc build](https://github.com/bminor/glibc/tree/1848099f063e99d4ffecbd7667766d54862398b9) under [its terms](https://github.com/bminor/glibc/blob/1848099f063e99d4ffecbd7667766d54862398b9/COPYING.LIB). Other external material retains [its terms](../../../THIRD_PARTY_NOTICES.md). No compiler binaries, toolchain packages or external corpus sources are distributed.

---
Agent session: 6b382279-9e9c-83eb-b889-15293a283061 (Codex thread ID, no private share URL exposed)<br>
Model: OpenAI / GPT-6

Agent session: mcp:196ce2b5-61cf-4a25-8bb8-2cbfd5e0c176 (T3 thread ID, private URL withheld)<br>
Model: Google Antigravity / gemini-4-neon (thought_level=xhigh)
