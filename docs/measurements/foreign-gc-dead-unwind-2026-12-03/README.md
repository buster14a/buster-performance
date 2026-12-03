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

---
Agent session: 6b10a339-cc48-83eb-b530-cc5ac6960050 (Codex thread ID, no share URL is exposed)
Model: OpenAI / GPT-6
