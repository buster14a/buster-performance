# Bounded memcmp equality in the full compiler pipeline

Tier 1 took 1.125 ms to compare a set of 128-CPU affinity masks with glibc’s public `CPU_EQUAL_S` macro, down from 1.461 ms on the locked Ryzen 7 9700X. A mixed comparison of Git object IDs improved in full Tier 0 (2.366 to 2.049 ms) and slowed in Tier 1 (1.458 to 1.488 ms). The native runs verified every probe batch. [Compiler revision](https://github.com/buster14a/buster/commit/918b547baa486f54ca650e412689cfe340812ee1)

The existing full pipeline inlines constant-length `memcmp` for up to 32 bytes. When two words differ it locates the first unequal byte, shifts both words and returns its signed byte difference. Equality, inequality and direct truth tests can instead compare one word or reduce XORs of at most four word pairs. For an odd size the last word ends exactly at the length. Each pointer expression runs once in the existing argument order. The matcher requires a checked builtin and an integer zero whose evaluation has no side effects. The full value remains available to ordering comparisons, casts and other consumers. [Changed lowering](https://github.com/buster14a/buster/blob/918b547baa486f54ca650e412689cfe340812ee1/src/buster/compiler/c_check_program_lower.c)

| Complete function or section | Base bytes | Candidate bytes |
| --- | ---: | ---: |
| Git 2.47.1 object-ID equality, Tier 1 | 94 | 51 |
| Git object-ID equality helper, full Tier 0 | 177 | 109 |
| glibc 128-CPU affinity-mask comparison, Tier 1 | 68 | 29 |
| SQLite 3.53.2 amalgamation, Tier 1 .text | 1,398,312 | 1,397,784 |

Nine of SQLite’s 1,388 text symbols changed length, all shrinking. They include the URI parser (2,871 to 2,742 bytes), WAL frame decoder (413 to 343) and transaction entry (3,484 to 3,383). The Git ordering control produced byte-identical objects. Git’s `oideq` and `oidcmp` came directly from its public source header. In the mixed workload, half the queries matched, one quarter took another real object ID, and one quarter changed one byte. The first-miss workload compared distinct real IDs. The 4,096 IDs are the lexicographically first distinct blob IDs in Buster’s pinned base tree, zero-padded according to Git’s SHA-1 representation. [Git source](https://github.com/git/git/blob/v2.47.1/hash.h) · [Git client](git-work.c) · [Git driver](git-driver.c)

The affinity client used the frozen glibc headers through `<sched.h>`. Its 1,024 masks were compared 1,024 times in changing order. One third matched, and the other two thirds had a single changed bit. The first-word run always changed CPU zero. SQLite opened 384 private in-memory database URIs and checked numeric conversion and query results. The separate speedtest1 control used `--memdb --size 8 --testset main --verify`. [Affinity client](cpu-work.c) · [Affinity driver](cpu-driver.c) · [SQLite client](sqlite-uri.c)

## Locked Ryzen 7 9700X

| Workload | Base median (ms) | Candidate median (ms) | Base-copy median (ms) | Base user instructions | Candidate user instructions |
| --- | ---: | ---: | ---: | ---: | ---: |
| git | 1.458 | 1.488 | 1.453 | 34,383,716 | 28,858,982 |
| first | 1.562 | 1.453 | 1.561 | 30,338,992 | 28,241,842 |
| order | 1.779 | 1.781 | 1.773 | 36,236,055 | 36,236,054 |
| git-tier0 | 2.366 | 2.049 | 2.341 | 66,122,848 | 60,316,256 |
| cpu | 1.461 | 1.125 | 1.462 | 31,357,656 | 22,663,898 |
| cpu-first | 1.660 | 1.147 | 1.651 | 29,998,046 | 22,660,062 |
| sqlite | 2.422 | 2.446 | 2.438 | 39,305,086 | 39,298,559 |
| speedtest | 69.942 | 70.260 | 69.827 | 1,180,242,292 | 1,180,208,562 |

The mixed Git Tier 1 workload retired 5.52 million fewer user instructions and ran 2.1% slower in this series. The first-miss Git case ran 1.08× as fast. Full Tier 0 ran the mixed Git case 1.15× as fast. The two affinity cases ran 1.30× and 1.45× as fast. SQLite’s URI and speedtest1 runtimes both increased slightly. The kernel hashes for the Git ordering control matched exactly.

All 312 application executions, including warmups, checked their outputs. The normalized native objects matched the cloud replay on all eight workloads. The raw ELF STT_FILE records contain the absolute source paths on their respective machines. Removing debug/file-name metadata for this cross-host check yielded identical ELF sections, relocations and symbols. The native raw hashes remain in the artifact table.

Both native compilers were built with `BUSTER_HOST_ARCH=znver5 ./build.sh --config Release --jobs 8`. Pinned Clang 23.1.4 compiled the shared client driver and linked with `-no-pie`. Host benchpress used Linux 6.18.50-2-lts, CPU 2, the performance governor and perf 7.2.9-1. Each build and each run acquired the project lock separately. Each workload used a warmup per executable, then 12 observations per executable in the orders BHC, HCB, CBH, BCH, HBC and CHB repeated twice. B is base, H is candidate and C is a byte-identical copy of the base executable. The wall timer measured fork through wait4 with CLOCK_MONOTONIC_RAW. The user-mode perf counters include the common timer and child. [Sample data](benchpress/samples.tsv) · [Raw artifact hashes](benchpress/artifacts.tsv) · [Perf, timer and program output](benchpress/perf.txt.gz) · [Host load](benchpress/host-load.txt.gz) · [Timer source](benchpress/timed-child.c)

The full Tier 1 SQLite compiler control took 567.286 ms on base, 567.239 ms on the candidate and 567.735 ms on the base copy. It retired 6,979,805,308 and 6,977,003,372 median user instructions respectively. Each of the 39 compilations used a fresh tmpfs output directory and reproduced the native reference object for its revision. [Compiler samples](benchpress/compiler.tsv) · [Compiler perf and hashes](benchpress/compiler-perf.txt.gz) · [Compiler host load](benchpress/compiler-host-load.txt.gz)

## Correctness and replay

The guard-page oracle checked 796,864 calls at 37 widths in each build. Both revisions passed plain and debug builds in full Tier 0 and Tier 1, eight successful runs. It exercised differing bytes in every position, overlapping last words, unaligned inputs, either end of a readable page, identical pointers, evaluated pointer side effects, ordering, narrowing, a nonzero comparand and a 128-bit constant whose low half is zero. Clang also passed. Separate tests observed both calls to substituted implementations with an asm label, `-fno-builtin-memcmp` and `-ffreestanding` on both revisions and both tiers. Ordinary and sanitizer builds passed all 1,968 library checker checks, 2,202,117 builtin lowering checks, and the nine upstream SQLite CLI scripts plus four repository scripts. The default direct emitter has a separate pre-existing 128-bit comparison defect which the independent wide-integer work investigates. This change runs in the full pipeline. [Oracle](oracle.c) · [Routing cases](routed.c)

Build base `a86d7d8aaef9a7c14763f084865cd48491c21cd7` and candidate `918b547baa486f54ca650e412689cfe340812ee1` with `BUSTER_HOST_ARCH=vector ./build.sh --config Debug --jobs 3`. Use the frozen `preprocessor-391e729af658` corpus. Git’s 2.47.1 archive SHA-256 is `30654cc6c0142fa68050cc7b0ee6a2a65944288b907821781112efaf24293b23` and zlib’s 1.3.1 tarball SHA-256 is `9a93b2b7dfdac77ceba5a558a580e74667dd6fede4585b91eefb60f03b72df23`. Only zlib’s declaration headers are included. The Git workload’s source uses the unmodified upstream headers. All new compiler code, oracle and drivers are original. [Git archive](https://codeload.github.com/git/git/tar.gz/refs/tags/v2.47.1) · [zlib archive](https://zlib.net/fossils/zlib-1.3.1.tar.gz)

```sh
BASE=/absolute/base/build/compiler \
HEAD_COMPILER=/absolute/candidate/build/compiler \
CLANG=/absolute/llvm-23.1.4/bin/clang \
BUSTER_REPO=/absolute/buster-checkout \
BUSTER_FROZEN_CORPUS=/absolute/preprocessor-391e729af658 \
GIT_SOURCE=/absolute/git-2.47.1 ZLIB_SOURCE=/absolute/zlib-1.3.1 \
OUTPUT_DIR=/tmp/buster-memory-equality bash replay.sh
```

[Compiler commands](compile.sh) · [Workload commands](workload.sh) · [Replay](replay.sh) · [Normalized object hashes](objects.sha256) · [Driver results](results.tsv)

---
Agent session: 6b10a339-cc48-83eb-b530-cc5ac6960050 (Codex thread ID, no share URL is exposed)
Model: OpenAI / GPT-6
