# Full-width comparisons on the direct path

In an offline interval lookup built by Buster’s default direct compiler, the base returned the wrong answer for 212,099 of 212,104 queries against RIPE NCC’s archived IPv6 allocations. The candidate, Clang 23.1.4 and both full Buster tiers answered all queries correctly. A small reproducer returns true for zero on the base.

```c
int matches_high_bit(int x)
{
    return x == ((unsigned __int128)1 << 64);
}
```

The base direct emitter used a narrow comparison for 128-bit values and assigned a single general-purpose argument location to a value that occupies two eightbytes. The candidate uses both halves for all six predicates and for truth in branches and logical expressions. Ordered comparisons propagate the low-half borrow into the high-half subtraction. Equality combines the two XORs. The call, return and variadic paths share the existing SysV argument-placement machinery for two INTEGER eightbytes. Stack-passed wide objects get 16-byte alignment. [Compiler revision](https://github.com/buster14a/buster/commit/b02c75cf52cc002b2e17f8cb0b0ca45d49f57d66)

## Independent checks

- The archived December 31, 2024 allocation snapshot contained 26,513 assigned or allocated IPv6 rows. Every interval was disjoint. The input builder sorted the ranges, generated eight query types per range and shuffled them. Cases include the first and last addresses, midpoint, immediate neighbors, randomized interior values, unrelated global values and a shared upper limb. A separate binary search compares unsigned 64-bit limbs and checks both endpoints. It found 134,697 hits. The verified index checksum was 1,768,696,033. The direct base produced 5,623,513,352. The native and cloud runs reproduced both checksums. [Archived data](https://ftp.ripe.net/pub/stats/ripencc/2024/delegated-ripencc-20241231.bz2) · [Input builder and oracle](prep.c) · [Compiled lookup](range.c)
- A second 64-bit-limb oracle checked 1,901,241 direct calls across nine categories. It found 854,351 mismatches on base and zero on the candidate. It covered all six signed and unsigned predicates, mixed widths and signedness, equal high or low words, sign boundaries, truth, constants, packed unaligned members, addressed array elements and pointer side effects. The same replay passed with the candidate compiler instrumented by ASan, UBSan and bounds checks. [Predicate source](wide.c) · [Limb oracle](wide-driver.c)
- Each combination of Clang and direct callers and callees passed 86,016 scalar ABI checks and 8,192 aligned-record checks. The cases occupy zero through eight general-purpose locations before a wide argument and mix doubles, register rollback, overflow alignment, variadic values, indirect calls, signed and unsigned returns, and hidden return pointers. [Scalar callers](abi-callers.c) · [Scalar callees](abi-callees.c) · [Aligned records](block-recv.c)
- Both ordinary and instrumented candidate builds passed all 298 direct tests, the calling-convention cross-check with 64 signatures per compiled configuration and all nine upstream SQLite CLI scripts plus four repository scripts. The default direct emitter also passed the independent 796,864-call bounded-memory oracle that originally exposed the incorrect wide comparison. [Memory oracle](https://github.com/buster14a/buster-performance/tree/2e122b0d5dd1938d6b3cbd35255bdbc8363289cb/docs/measurements/bounded-memcmp-equality-2026-12-03)

## Locked Ryzen 7 9700X

The incorrect base-direct lookup was run for correctness only. The lookup timing below uses the correct full Tier 0 base as its reference and the corrected direct candidate. The Tier 1 control uses Tier 1 on both revisions. The active-scan and compilation rows compare direct builds on both revisions. Every timed program checked its answer and each SQLite compilation reproduced its expected raw ELF hash.

| Workload | Base median (ms) | Candidate median (ms) | Base-copy median (ms) | Base user instructions | Candidate user instructions |
| --- | ---: | ---: | ---: | ---: | ---: |
| active | 8.620 | 10.867 | 8.424 | 285,352,576 | 285,352,601 |
| active-layout | 11.032 | 11.042 | 10.847 | 285,352,103 | 285,352,111 |
| lookup | 15.422 | 20.961 | 15.557 | 110,568,402 | 95,239,028 |
| tier1 | 11.335 | 11.382 | 11.305 | 83,095,790 | 83,095,788 |
| compile | 17.711 | 17.830 | 17.695 | 233,213,660 | 233,467,056 |

The corrected direct lookup retired 15.33 million fewer user instructions than full Tier 0 and took 20.961 ms against 15.422 ms. Tier 1 produced identical kernels on both revisions. SQLite’s standalone direct compilation produced the same object and took 17.711 and 17.830 ms. The candidate’s direct lookup function is 241 bytes, compared with 264 bytes for full Tier 0 and 145 bytes for Tier 1. The incorrect direct version was 221 bytes.

The active scan visits the interval table 512 times, after replacing every fifth lower bound with zero. It checked a sum of 10,859,520 on both revisions. The first candidate changed the active scan from 115 to 112 bytes and reduced its dynamic instructions, but the executable took 10.852 ms compared with 8.599 ms. The final implementation retains independent loads for a wide truth test. Both compilers now produce byte-identical 115-byte scan functions and identical complete scan objects. Linking the changed lookup function before that object still produced 8.620 versus 10.867 ms. [First-revision samples](benchpress/first-revision/samples.tsv) · [First-revision counters](benchpress/first-revision/perf.txt.gz)

With the active scan linked first at the same address on both revisions, its medians were 11.032 and 11.042 ms. In the original order it moved from 0x4014d0 to 0x4014f0. Each of the final 195 executions verified its output. [Linked addresses](benchpress/active-addresses.txt)

Both native compilers were built with `BUSTER_HOST_ARCH=znver5 ./build.sh --config Release --jobs 8`. The driver and input builder used pinned Clang 23.1.4 at `-O2`. The timer measured fork through wait4 with CLOCK_MONOTONIC_RAW on benchpress, CPU 2, performance governor, Linux 6.18.50-2-lts. Each build and each run acquired the repository’s host lock. Each series used a warmup and 12 observations per executable, in six counterbalanced orders repeated twice. The control was a byte-identical copy of the base executable. Measured user-mode cycles and instructions include the common timer and its child. The 12 native lookup and scan objects matched the cloud replay after normalizing their ELF file-name metadata. [Samples](benchpress/samples.tsv) · [Raw counters and results](benchpress/perf.txt.gz) · [Artifact hashes](benchpress/artifacts.tsv) · [Host load](benchpress/host-load.txt.gz) · [Timer](benchpress/timed-child.c)

## Replay

Build base `a86d7d8aaef9a7c14763f084865cd48491c21cd7` and candidate `b02c75cf52cc002b2e17f8cb0b0ca45d49f57d66` with `BUSTER_HOST_ARCH=vector ./build.sh --config Debug --jobs 2`. Download the archived RIPE NCC snapshot linked above. Its SHA-256 is `8a49ddb265bbc2788ba245a38fed4f263b5aa6755f38d0e8c680bb32b68d076e`. The packed offline workload SHA-256 is `b03cd9b167dfd9a65623d21ec5c2edc93a54a700d3e841b72bf354a21db48eb2`. The compiler changes, drivers and lookup are original to this session.

```sh
BASE=/absolute/base/build/compiler \
HEAD_COMPILER=/absolute/candidate/build/compiler \
CLANG=/absolute/toolchain/bin/clang \
RIPE_SNAPSHOT=/absolute/delegated-ripencc-20241231.bz2 \
OUTPUT_DIR=/tmp/buster-wide-replay bash replay.sh
```

[Replay script](replay.sh) · [Interval driver](range-driver.c) · [Scalar ABI driver](abi-driver.c)

---
Agent session: 6b10a339-cc48-83eb-b530-cc5ac6960050 (Codex thread ID, no share URL is exposed)
Model: OpenAI / GPT-6
