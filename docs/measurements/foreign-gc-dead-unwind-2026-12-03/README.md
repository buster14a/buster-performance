# Discarded unwind information in foreign section garbage collection

Buster’s foreign linker validates each input unwind frame and connects code, frame-description entries (FDEs) and common-information entries (CIEs) in its reachability graph. It used to parse the original records again to produce a final plan even after all those graph nodes had been discarded. The candidate skips that second pass for freshly validated frames with at least one FDE when neither the physical section nor any record is reachable. Standalone terminators, prior COMDAT plans, mixed-live frames and explicit references retain their existing finalization. [Compiler change](https://github.com/buster14a/buster/commit/ebba616cdde733937e786da5d70129475287634a)

| Linked program | Second parses, base → candidate | Records reparsed | Retained output-arena bytes allocated by final planning |
| --- | ---: | ---: | ---: |
| Zstandard decompression using 34 library objects | 32 → 13 | 847 → 391 | 71,488 → 48,080 |
| zlib Adler-32 using 15 library objects | 15 → 1 | 137 → 5 | 8,096 → 640 |
| 4,096 generated functions, all discarded | 1 → 0 | 4,097 → 0 | 196,736 → 0 |
| Same object with its last function rooted | 1 → 1 | 4,097 → 4,097 | 196,808 → 196,808 |
| All 4,096 functions in one rooted text section | 1 → 1 | 4,097 → 4,097 | 376,984 → 376,984 |

The all-discarded input also avoided a 16,420-byte scratch section map. These numbers count allocations by the final planning routine and its changes to arena lengths, including alignment. They do not measure peak process RSS. The initial parse and reachability graph still ran. [Full census](census.tsv) · [Counter patch](counting.patch)

All eight workloads produced byte-identical complete executables with each compiler’s scalar and vector paths. Every executable returned 37, and GNU readelf decoded identical frame tables. The Zstandard client checked all 16,966 decompressed bytes using the independently computed 32-bit FNV-1a hash 1,871,589,908. Its binary retained 378 FDEs. The zlib client checked the Adler-32 of “Wikipedia” against 0x11e60398 and retained four. The generated case retaining only the last function had exactly one FDE. The fully live and GC-disabled controls had 4,096 each. [Executable hashes and FDE counts](objects-and-fdes.txt)

## Replay

Use base `a86d7d8aaef9a7c14763f084865cd48491c21cd7` and candidate `ebba616cdde733937e786da5d70129475287634a`. Build both for correctness with `BUSTER_HOST_ARCH=vector ./build.sh --config Debug --jobs 3`. Set `cc` to the pinned Clang 23.1.4 and use Debian 13 amd64 GCC and GNU binutils for the entry and library objects. The binary inputs came from Debian trixie’s `zlib1g-dev` version `1:1.3.dfsg+really1.3.1-1+b1`, `libzstd-dev` version `1.5.7+dfsg-1` and the matching system libc. [Input hashes](inputs.sha256) · [zlib source package](https://sources.debian.org/src/zlib/) · [Zstandard source package](https://sources.debian.org/src/libzstd/)

Run in a writable copy of these sources. Set `base` and `head` to absolute compiler paths.

```sh
mkdir -p zlib zstd output
(cd zlib && ar x /usr/lib/x86_64-linux-gnu/libz.a)
(cd zstd && ar x /usr/lib/x86_64-linux-gnu/libzstd.a)
gcc -O2 generate.c -o generate
./generate 4096 > functions.c
"$cc" -O1 -ffunction-sections -fasynchronous-unwind-tables -fno-stack-protector -c functions.c -o functions.o
"$cc" -O1 -fasynchronous-unwind-tables -fno-stack-protector -c functions.c -o unsectioned.o
python3 make-sample.py
gcc -c entry.s -o entry.o
gcc -c adler-entry.s -o adler-entry.o
gcc -c zstd-entry.s -o zstd-entry.o
gcc -O2 -c zstd-work.c -o zstd-work.o
for name in all-dead last-live all-live no-gc lib-adler zlib-dead zstd-work zstd-dead
do
    for side in base head
    do
        for mode in vector scalar
        do
            exe="$PWD/output/$name-$side-$mode"
            bash case.sh "${!side}" "$name" "$mode" "$exe"
            rc=0
            "$exe" || rc=$?
            test "$rc" = 37
            cmp "$exe" "$PWD/output/$name-base-vector"
            readelf -wf "$exe" > "$exe.frames"
            cmp "$exe.frames" "$PWD/output/$name-base-vector.frames"
        done
    done
done
```

The temporary counter build uses the candidate with just `counting.patch` applied. Set `BUSTER_UNWIND_CENSUS_BASE=1` to execute the previous finalization for all frames, then unset it to execute the candidate. For each case, both modes reproduced the exact uninstrumented executable from each source revision. Each `frame` row reports object, section, original record count, relocation count, original FDE count, discard predicate and whether the rebuild was skipped. The `plans` row measures the retained and scratch arena growth across the final planning routine. The publishing, aliasing and initial validation contracts are checked separately by the compiler’s foreign-link test suite.

The compiler change, regression and clients are original work from this session. The existing Debian zlib and Zstandard objects were linker inputs. Their code is available from the linked source packages.

## Locked Ryzen 7 9700X

The two production Release builds reduced the median retired user instructions on the Zstandard decompression link by 244,236 (5.1%) and on the zlib Adler-32 link by 74,949 (8.2%). Both links took longer in the candidate binary. A GC-disabled control that never calls the modified function also increased from 1.087 to 1.148 ms while its retired instructions changed by 286.

To check sensitivity to the compiler executable layout, a second experiment put the old and new algorithms into a single Release binary built from the candidate with the linked patch. One environment lookup per GC finalization selects the branch. The GC-disabled control bypasses that lookup as well. In this experiment the Zstandard medians were 1.135 and 1.125 ms, Adler-32 was 0.545 and 0.540 ms, and the GC-disabled control was 1.085 ms for both. The instruction reduction reproduced in each live library. The table reports both experiments so readers can use the production timings when deciding whether to adopt the change. [Conditional build patch](benchpress/same-layout.patch)

| Build series | Link | Base median (ms) | Candidate median (ms) | Baseline control median (ms) | Base user instructions | Candidate user instructions |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| exact | all-dead | 1.441 | 1.408 | 1.440 | 15,070,092 | 12,602,146 |
| exact | last-live | 1.462 | 1.520 | 1.474 | 15,210,100 | 15,210,440 |
| exact | all-live | 1.569 | 1.657 | 1.571 | 16,653,640 | 16,654,002 |
| exact | no-gc | 1.087 | 1.148 | 1.088 | 7,778,754 | 7,779,040 |
| exact | lib-adler | 0.555 | 0.603 | 0.560 | 909,891 | 834,942 |
| exact | zlib-dead | 0.554 | 0.520 | 0.558 | 897,458 | 819,184 |
| exact | zstd-work | 1.171 | 1.212 | 1.159 | 4,760,410 | 4,516,174 |
| exact | zstd-dead | 0.965 | 0.991 | 0.968 | 3,364,393 | 2,914,064 |
| matched | all-dead | 1.443 | 1.374 | 1.441 | 15,091,858 | 12,623,626 |
| matched | last-live | 1.464 | 1.470 | 1.469 | 15,231,893 | 15,231,920 |
| matched | all-live | 1.558 | 1.550 | 1.551 | 16,654,970 | 16,654,988 |
| matched | no-gc | 1.085 | 1.085 | 1.087 | 7,779,760 | 7,779,760 |
| matched | lib-adler | 0.545 | 0.540 | 0.542 | 912,012 | 836,259 |
| matched | zlib-dead | 0.548 | 0.461 | 0.546 | 899,603 | 820,497 |
| matched | zstd-work | 1.135 | 1.125 | 1.139 | 4,763,264 | 4,517,641 |
| matched | zstd-dead | 0.947 | 0.931 | 0.955 | 3,367,215 | 2,915,613 |

The exact series used the two named commits and a byte-identical copy of the base compiler. The matched series used the same compiler file and invocation path for all three sides. The environment switch was 0, 1 and 0 for base, candidate and control. Both used identical input objects and the same output path for each link. The dynamic Zstandard link supplied the exact Debian libc and pinned its interpreter to `/lib64/ld-linux-x86-64.so.2`.

All builds used `BUSTER_HOST_ARCH=znver5 ./build.sh --config Release --jobs 8`. Each native build, link and verification acquired the 9700X lock. The single-lane linker ran on CPU 2 with the performance governor on Linux 6.18.50-2-lts and perf 7.2.9-1. Each workload warmed up all three sides once and measured twelve per side in the orders BHC, HCB, CBH, BCH, HBC, CHB repeated twice. A `CLOCK_MONOTONIC_RAW` timer measured fork through wait4. User-mode counts include this common timer. All 624 links matched their full cloud-baseline executable SHA-256 and their programs returned 37 after the timer. Both the ordinary Debug and address/undefined/bounds sanitizer builds passed the foreign cross-check suite (102,402 checks each), including GNU GDB, GNU ld and LLD.

[Individual samples](benchpress/samples.tsv) · [Compiler hashes](benchpress/compilers.sha256) · [Raw perf and output](benchpress/perf.txt.gz) · [Host load](benchpress/host-load.txt.gz) · [Timer source](benchpress/timed-child.c)

---
Agent session: 6b10a339-cc48-83eb-b530-cc5ac6960050 (Codex thread ID, no share URL is exposed)
Model: OpenAI / GPT-6
