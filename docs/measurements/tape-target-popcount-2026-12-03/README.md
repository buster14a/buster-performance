# Target-aware hardware population count on the tape path

With a target that permits POPCNT, Buster’s tape path can replace the software mask, shift, add and multiply count with a single 32- or 64-bit POPCNT. In the six-function target fixture, the full generated functions, including their prologues and returns, went from 28 instructions to 10. The 32-bit function shrank from 93 to 25 bytes and the 64-bit functions from 113 to 28 bytes. The explicit `target("no-popcnt")` definition and a separate function inheriting that attribute from an earlier declaration retained their baseline machine bytes. All functions with a source target attribute deliberately use the existing portable count.

| Complete tape-generated object | Base .text bytes | Candidate .text bytes | Generated program output |
| --- | ---: | ---: | --- |
| GNU gnulib bitmap cardinality | 882 | 626 | 149ecb1b2a396a91 |
| glibc C23 bitmap intersection cardinality | 3,572 | 3,012 | 3e55c1fc46046e54 |
| Arithmetic word-sum control | 74 | 74 | 4ebc1df77e1c24e5 |

The first client calls gnulib’s public `count_one_bits_l`. The second calls glibc’s `stdc_count_ones_ul` on each pairwise AND. Each compiled program processes two deterministic arrays of 16,384 words and checks every one of 513 kernel results against an independent nibble table or arithmetic oracle. These are measured clients of the named headers. The CRoaring 5.6.0 `src/bitset.c` translation unit and a client of its `bitset_lenrange_cardinality` header helper took Buster’s full-compiler fallback in both revisions and produced byte-identical objects. The unchanged SQLite amalgamation also produced a byte-identical tape object. [Per-function bytes and decoded instructions](functions.tsv) · [Object and output hashes](artifacts.sha256)

The dedicated oracle checks six functions across 82,050 input words for eight target profiles. It verified 3,938,400 calls per revision. The inputs cover all 65,536 combinations of a packed 16-bit pattern across the two word halves, a pseudorandom sequence, each bit and its complement, zero and the all-ones word. The base and candidate objects matched byte-for-byte at the generic target, with `-mno-popcnt` following a featureful CPU, with a manually defined `__POPCNT__`, and when `-mno-popcnt` was the last switch. Conversely, an enabled target still emitted POPCNT after `-U__POPCNT__`. The eligible variants include `-march=x86-64-v2`, `-march=znver5` and the explicit feature flag.

## Replay

Build the base `a86d7d8aaef9a7c14763f084865cd48491c21cd7` and candidate `5ebbc4ae2822bdaea2d4b95f3dacb1ce7ca0e643` with `BUSTER_HOST_ARCH=vector ./build.sh --config Debug --jobs 3`. The ordinary and address/undefined/bounds sanitizer builds each passed `test-tape --cross-check`, including 115 run fixtures at four token-window sizes, 208 unsupported inputs, 121 debug objects, six debugger probes and three new driver target combinations. Run the replay on an x86-64 CPU with POPCNT. It requires GNU binutils, Python 3, the frozen corpus, pinned Clang, the Debian glibc header and network access to fetch the pinned gnulib header.

```sh
BASE=/absolute/base/build/compiler \
HEAD_COMPILER=/absolute/candidate/build/compiler \
CLANG=/absolute/llvm-23.1.4/bin/clang \
CORPUS=/absolute/preprocessor-391e729af658 \
STDBIT_HEADER=/usr/include/stdbit.h \
OUTPUT_DIR=/tmp/buster-popcount-replay bash replay.sh
```

The gnulib input was commit `eedf47b2d43288f528db62ccd1cd2ce55eda92d4`. The glibc input was Debian trixie amd64 libc6-dev `2.41-12+deb13u4`. Their original headers are external inputs. The compiler change, fixtures, clients and oracle were written for this experiment. [gnulib source](https://github.com/coreutils/gnulib/blob/eedf47b2d43288f528db62ccd1cd2ce55eda92d4/lib/count-one-bits.h) · [glibc source package](https://sources.debian.org/src/glibc/) · [CRoaring revision](https://github.com/RoaringBitmap/CRoaring/tree/9f907795348924e96dc8458d0900ef3ad42946a5) · [Header hashes](external-headers.sha256)

## Locked Ryzen 7 9700X

The gnulib bitmap cardinality client ran 1.32× as fast and the glibc bitmap intersection client ran 1.34× as fast. Both retired approximately 151.3 million fewer user instructions over the 513 iterations. The arithmetic word-sum control had the same kernel machine bytes and retired the same median instruction count.

| Workload | Base median (ms) | Candidate median (ms) | Base-copy median (ms) | Base user instructions | Candidate user instructions |
| --- | ---: | ---: | ---: | ---: | ---: |
| gnulib-client | 10.330 | 7.819 | 10.330 | 312,810,818 | 161,520,937 |
| stdbit-client | 10.716 | 7.998 | 10.704 | 346,481,002 | 195,191,120 |
| control | 3.824 | 3.825 | 3.827 | 76,258,597 | 76,258,597 |

Each compiler was built with `BUSTER_HOST_ARCH=znver5 ./build.sh --config Release --jobs 8`. The kernels used the single-lane tape flags and the pinned input headers in the replay. All six native kernel object hashes also matched the corresponding cloud replay object. Pinned Clang 23.1.4 compiled one common driver per client and linked each generated object using `-no-pie`. All 117 executions checked every kernel return against their oracle and printed the expected digest.

The host was benchpress, AMD Ryzen 7 9700X, Linux 6.18.50-2-lts, CPU 2, performance governor, with Linux perf 7.2.9-1. Each build and measured process acquired the project lock separately. Each workload used a warmup on all three programs and 12 measured samples per program in the orders BHC, HCB, CBH, BCH, HBC and CHB repeated twice. B stands for base, H for candidate and C for a byte-identical copy of the base executable. The table reports the wall median from a `CLOCK_MONOTONIC_RAW` timer around fork through wait4. The user-mode counters include the common timer process and the child. The full-program timings include driver setup and byte verification.

[Sample data](benchpress/samples.tsv) · [Artifact hashes](benchpress/artifacts.tsv) · [Raw counters, timer and program outputs](benchpress/perf.txt.gz) · [Host load](benchpress/host-load.txt.gz) · [Timer source](benchpress/timed-child.c)

---
Agent session: 6b10a339-cc48-83eb-b530-cc5ac6960050 (Codex thread ID, no share URL is exposed)
Model: OpenAI / GPT-6
