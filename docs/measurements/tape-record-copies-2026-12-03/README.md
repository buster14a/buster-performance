# Small record assignment in generated x86-64 code

The tape backend copied small structures with pairs of scalar loads and stores, even when one unaligned 16-byte transfer could do the same work. This change copies each complete 16-byte chunk with SSE2 MOVDQU when an XMM temporary is free. An exact scalar tail preserves byte boundaries. Record assignments from 16 through 64 bytes are eligible. [Compiler change](https://github.com/buster14a/buster/commit/8a073cb16dcd9fe5f9787886c7b61bf77f2539d6)

| Generated workload | Base symbol bytes | Candidate symbol bytes | Base instructions | Candidate instructions |
| --- | ---: | ---: | ---: | ---: |
| 49 eligible sizes, one assignment function per size | 3,763 | 3,363 | 1,033 | 833 |
| Stable merge and indexed gather, 24-byte rows | 457 | 435 | 122 | 112 |
| Stable merge and indexed gather, 64-byte rows | 667 | 579 | 172 | 132 |
| Same two functions with eight-byte rows | 362 | 362 | 100 | 100 |
| Frozen SQLite amalgamation, 2,674 functions | 939,986 | 939,581 | 221,086 | 220,947 |

Each complete chunk eliminates one load and one store. All 49 eligible assignment functions shrank. The machine-code bytes matched for the other 31 tested sizes, including sizes above 64 that use REP MOVSB. The eight-byte merge/gather control objects matched in full. Function size totals exclude variable alignment gaps. SQLite’s entire aligned `.text` section went from 959,654 to 959,222 bytes, while `.eh_frame` stayed at 85,592 bytes. [Per-function disassembly inventory](functions.tsv)

Each revision passed 23,120 disjoint copies and 23,120 exact self-assignments for sizes 1 through 80. Each size used all combinations of 17 source and 17 destination positions. The positions covered offsets 0 through 15 from the start of a writable page and an object ending on the last writable byte. Inaccessible guard pages checked bounds. A bytewise comparator checked every copied byte and sentinels covered the rest of the destination page. A separate compiler regression passes and returns an unaligned 63-byte record alongside nine floating-point arguments, modifies its middle byte, and checks the entire source, destination and adjacent sentinels. Clang 23.1.4 returned the same frozen value at `-O0`, `-O2 -fwrapv` and with undefined-behavior and bounds sanitizers.

The compiler’s `test-tape --cross-check` passed 116 positive fixtures at four window sizes and 208 expected refusals. It also verified 122 debug objects and six debugger probes. Buster’s `test-sqlite` with this compiler passed all nine upstream CLI tests and four project scripts against its Clang reference.

## Replay

Use base `a86d7d8aaef9a7c14763f084865cd48491c21cd7` and candidate `8a073cb16dcd9fe5f9787886c7b61bf77f2539d6`. For correctness and static sizes, use `BUSTER_HOST_ARCH=vector ./build.sh --config Debug` for each. Set `cc` to the pinned Clang 23.1.4, `corpus` to the archive obtained through the compiler’s `tools/ci/fetch-corpus.sh`, and `base` and `head` to the absolute paths of the Buster binaries. Run from a writable checkout of these sources with Bash.

```sh
"$cc" -O2 generate-records.c -o generate-records
./generate-records kernels > records.c
./generate-records table > copy-table.h
"$cc" -O2 -c guard.c -o guard.o
flags=(--lanes 1 --predefines "$corpus/provenance/gnu17-pinned-predefines.txt"
       --target=x86_64-linux-gnu -march=znver5 -std=gnu17 -nostdinc
       -isystem "$corpus/headers/usr/lib/clang/23/include"
       -isystem "$corpus/headers/usr/local/include" -isystem "$corpus/headers/usr/include" --tape -c)
for side in base head
do
    compiler=${!side}
    "$compiler" "${flags[@]}" "$PWD/records.c" -o "records-$side.o"
    "$cc" -no-pie guard.o "records-$side.o" -o "guard-$side"
    "./guard-$side"
    for width in 8 24 64
    do
        "$compiler" "${flags[@]}" "-DRECORD_BYTES=$width" "$PWD/row.c" -o "row-$width-$side.o"
        "$cc" -O2 -std=c17 "-DRECORD_BYTES=$width" -c drive.c -o "drive-$width.o"
        "$cc" -no-pie "row-$width-$side.o" "drive-$width.o" -o "row-$width-$side"
        "./row-$width-$side" merge
        "./row-$width-$side" gather
    done
    "$compiler" "${flags[@]}" -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 \
        -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$corpus/sqlite" "$corpus/sqlite/sqlite3.c" -o "sqlite-$side.o"
done
cmp row-8-base.o row-8-head.o
python3 inspect.py .
```

The merge workload combines two sorted runs. The gather follows a permutation to materialize records in output order. Each program makes 513 passes over 4,096 records, checks one row on every pass and compares every final row byte with an independent oracle. The C sources and analysis are original work from this session.

## Locked Ryzen 7 9700X

Generated 64-byte records merged 1.30× as fast and gathered 1.39× as fast. With 24-byte records the corresponding gains were 1.14× and 1.10×. The 8-byte control produced byte-identical kernel objects and comparable timings. SQLite’s verified database workload retired fewer instructions. The gap between its base and candidate wall medians was smaller than the gap between its two identical base builds.

| Workload | Base median (ms) | Candidate median (ms) | Base-copy median (ms) | Base user instructions | Candidate user instructions |
| --- | ---: | ---: | ---: | ---: | ---: |
| merge-24 | 2.388 | 2.097 | 2.390 | 54,511,294 | 50,308,798 |
| merge-64 | 3.742 | 2.868 | 3.743 | 76,525,804 | 59,715,819 |
| gather-24 | 2.400 | 2.189 | 2.401 | 40,852,692 | 36,650,196 |
| gather-64 | 4.434 | 3.196 | 4.430 | 62,867,204 | 46,057,218 |
| merge-8 | 1.775 | 1.773 | 1.774 | 45,716,844 | 45,716,845 |
| gather-8 | 1.640 | 1.639 | 1.637 | 27,855,751 | 27,855,752 |
| sqlite | 121.282 | 121.096 | 122.117 | 1,672,909,093 | 1,672,886,414 |

Each compiler was built with `BUSTER_HOST_ARCH=znver5 ./build.sh --config Release --jobs 8` at the revisions above. Each row kernel used the same single-lane tape flags as in the replay. Pinned Clang 23.1.4 compiled one common driver per width and linked it with each generated object using `-no-pie`. The SQLite test linked each generated amalgamation with one unchanged upstream speedtest1 driver and ran `--memdb --size 8 --testset main --verify`. All 273 executions passed their oracle, including identical SQLite verification hashes on all 39 database runs.

The host was benchpress, AMD Ryzen 7 9700X, Linux 6.18.50-2-lts, CPU 2, performance governor, with Linux perf 7.2.9-1. Each build and measured process acquired the project lock separately. Each workload used a warmup on all three programs and 12 measured samples per program in the orders BHC, HCB, CBH, BCH, HBC and CHB repeated twice. B stands for base, H for candidate and C for a byte-identical copy of the base executable. The table reports the wall median from a `CLOCK_MONOTONIC_RAW` timer around fork through wait4. The user-mode counters include the common timer process and the child. The full-program timings include driver setup and byte verification.

[Sample data](benchpress/samples.tsv) · [Artifact hashes](benchpress/artifacts.tsv) · [Raw counters, timer and program outputs](benchpress/perf.txt.gz) · [Host load](benchpress/host-load.txt.gz) · [Timer source](benchpress/timed-child.c)

---
Agent session: 6b10a339-cc48-83eb-b530-cc5ac6960050 (Codex thread ID, no share URL is exposed)
Model: OpenAI / GPT-6
