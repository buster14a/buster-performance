# Zero-initialized storage in tape ELF objects

The tape compiler previously emitted a file-backed writable definition even when its explicit initializer produced only zero bytes. The candidate keeps the initializer’s type checking and determines whether the part it actually wrote is zero. The implicit suffix already consists of zeros. An eligible object moves to ELF `.bss`, which records its size and alignment without file payload. Explicitly named sections, TLS, read-only objects, nonzero bytes and relocations retain their established representations.

| Ordinary compilation | Base object bytes | Candidate object bytes | Change |
| --- | ---: | ---: | ---: |
| musl pthread-key implementation | 9,160 | 8,072 | −1,088 |
| SQLite 3.53.2 amalgamation | 1,449,024 | 1,448,672 | −352 |
| 8 MiB mutable workspace initialized with `{0}` | 8,390,520 | 1,912 | −8,388,608 |
| Same workspace with a nonzero final or middle byte | 8,390,520 | 8,390,520 | Byte-identical |
| Same workspace as a tentative definition | 1,912 | 1,912 | Byte-identical |

The musl input was the unmodified `src/thread/pthread_key_create.c` in the frozen corpus, Zig’s vendored musl 1.2.5. The candidate moved the 1,024-byte main-thread key array and the 56-byte key lock. The decrease in `.data` includes alignment. The real static musl executable shrank from 51,568 to 50,480 bytes. Each version created and deleted 512 pthread keys across four rounds, checked capacity and thread-local isolation, and ran 32 thread destructors. The SQLite object moved 16 symbols. The official SQLite CLI ran its nine script fixtures and four repository scripts on the candidate, Tier 0, Tier 1 and Clang, with matching outputs. [Vendored musl source](https://github.com/ziglang/zig/blob/d03a147ea0a590ca711b3db07106effc559b0fc6/lib/libc/musl/src/thread/pthread_key_create.c) · [SQLite](https://www.sqlite.org/) · [ELF comparison counts](comparison.txt)

The ELF comparison checked names, symbol properties, sizes, initial bytes, and relocation sites and targets. Sites were compared relative to their original objects when `.data` was compacted. DWARF section-relative addresses were mapped through the corresponding object. The comparison covered all 2,674 SQLite functions and 8,501 relocations, as well as all 43 musl functions and 46 relocations. All four workspace programs checked every one of their 8,388,608 initial bytes, wrote every byte and verified the resulting hash. A mixed fixture ran 65,536 cases in plain, PIC and debug builds on both revisions and in Clang. It includes aliases, earlier and block-local section attributes, explicit alignment, designated initializers, bit-fields, strings, pointers, TLS and the sign bit of negative floating-point zero. GNU GDB checked nine addresses or values, and LLVM verified both debug objects. A 256 MiB tentative object and a separate explicitly initialized byte also retained first- and last-byte access and 4,096-byte alignment.

Both vector Debug and address/undefined/bounds sanitizer builds passed `test-tape --cross-check`, including 115 fixtures at four window sizes, 208 refusals, 121 debug objects, six debugger probes and the new zero-storage object-size and execution regression. [Compiler commit](https://github.com/buster14a/buster/commit/c27bf4c40f37fdea1ace3ec8e356467f0b7a7b16)

## Replay

Build base `a86d7d8aaef9a7c14763f084865cd48491c21cd7` and candidate `18821d8085152eea612682701b95d232f01254fa` with `BUSTER_HOST_ARCH=vector ./build.sh --config Debug --jobs 3`. Use the frozen `preprocessor-391e729af658` corpus and Clang 23.1.4. Set `MUSL_SDK` to a directory containing the extracted development package to link the pthread client, and `GDB` to GNU GDB for its nine value checks.

```sh
curl -fsSLO 'https://deb.debian.org/debian/pool/main/m/musl/musl-dev_1.2.5-3.1~deb13u1_amd64.deb'
echo 'a3f7d47e452129bb65aae201d6c115abf4d5d3efb136b38b7c6b4fa03ec065e9  musl-dev_1.2.5-3.1~deb13u1_amd64.deb' | sha256sum -c -
dpkg-deb -x musl-dev_1.2.5-3.1~deb13u1_amd64.deb sdk
BASE=/absolute/base/build/compiler \
HEAD_COMPILER=/absolute/candidate/build/compiler \
CLANG=/absolute/llvm-23.1.4/bin/clang \
BUSTER_FROZEN_CORPUS=/absolute/preprocessor-391e729af658 \
MUSL_SDK="$PWD/sdk" GDB=/absolute/gdb \
OUTPUT_DIR=/tmp/buster-zero-storage bash replay.sh
```

The compiler implementation, runtime fixtures and ELF checker are original. The frozen SQLite and musl sources and the Debian musl development package are external inputs. [Exact object hashes](expected.sha256) · [Normal compiler command lines](workload.sh)

## Final revision on the locked Ryzen 7 9700X

The final revision moves the regression away from another open PR’s test insertion. Its compiler implementation matches the first revision. The two PR heads merge cleanly in a local trial. The final Debug and sanitizer suites passed again. All nine open campaign PRs also passed the tape cross-check when applied together locally. [Final compiler revision](https://github.com/buster14a/buster/commit/18821d8085152eea612682701b95d232f01254fa)

The native builds, six workloads and measurement protocol were repeated from scratch on the final revision. All 234 objects again matched the expected SHA-256. Compiling the 8 MiB zero workspace went from 3.575 to 0.514 ms (6.96×), musl from 1.061 to 1.077 ms, and SQLite from 13.736 to 13.783 ms. The difference in file size was identical on both revisions.

| Workload | Base median (ms) | Candidate median (ms) | Base-copy median (ms) | Base user instructions | Candidate user instructions |
| --- | ---: | ---: | ---: | ---: | ---: |
| zero | 3.575 | 0.514 | 3.618 | 647,276 | 647,416 |
| last | 3.606 | 3.580 | 3.563 | 648,973 | 649,118 |
| middle | 3.594 | 3.589 | 3.576 | 649,000 | 649,160 |
| tentative | 0.504 | 0.513 | 0.502 | 647,441 | 647,534 |
| pthread | 1.061 | 1.077 | 1.064 | 6,281,710 | 6,284,401 |
| sqlite | 13.736 | 13.783 | 13.769 | 155,866,533 | 155,908,263 |

[Final sample data](benchpress-final/samples.tsv) · [Compiler hashes](benchpress-final/compilers.sha256) · [Raw perf and timer output](benchpress-final/perf.txt.gz) · [Host load](benchpress-final/host-load.txt.gz)

## First revision on the locked Ryzen 7 9700X

Fresh compilation of the explicitly zero-initialized 8 MiB workspace took 3.633 ms with the base and 0.510 ms with the candidate (7.12× as fast). It avoided writing 8 MiB and retired 156 more user instructions. Giving the same workspace a nonzero byte in its last or middle position retained its file bytes and comparable wall times. The musl and SQLite reductions are reproducible object-size improvements. Their compile medians increased by 0.009 and 0.049 ms in this series.

| Workload | Base median (ms) | Candidate median (ms) | Base-copy median (ms) | Base user instructions | Candidate user instructions |
| --- | ---: | ---: | ---: | ---: | ---: |
| zero | 3.633 | 0.510 | 3.628 | 647,239 | 647,395 |
| last | 3.588 | 3.575 | 3.572 | 648,938 | 649,094 |
| middle | 3.608 | 3.573 | 3.597 | 648,979 | 649,128 |
| tentative | 0.517 | 0.504 | 0.505 | 647,418 | 647,508 |
| pthread | 1.062 | 1.071 | 1.049 | 6,281,710 | 6,284,420 |
| sqlite | 13.642 | 13.691 | 13.639 | 155,866,522 | 155,908,213 |

The `zero`, `last`, `middle` and `tentative` rows use the same workspace source with the four initializers in the table above. `pthread` and `sqlite` compile the exact frozen sources with their flags in the replay. The compiler wrote to a fresh tmpfs pathname per run. All 234 native object SHA-256 values matched their expected cloud artifact. The three controls produced byte-identical base and candidate objects.

Each exact compiler used `BUSTER_HOST_ARCH=znver5 ./build.sh --config Release --jobs 8`. All builds and measured invocations acquired the project lock on benchpress, AMD Ryzen 7 9700X, Linux 6.18.50-2-lts, CPU 2, performance governor, perf 7.2.9-1. There was a warmup for each side, then 12 samples each in the orders BHC, HCB, CBH, BCH, HBC, CHB repeated twice. B is base, H candidate and C a byte-identical copy of the base compiler. A common `CLOCK_MONOTONIC_RAW` timer covers fork through wait4, with file creation included and digest verification after the timer. User-mode counters include the common timer.

[Individual samples](benchpress/samples.tsv) · [Compiler hashes](benchpress/compilers.sha256) · [Raw perf and timer output](benchpress/perf.txt.gz) · [Host load](benchpress/host-load.txt.gz) · [Timer source](benchpress/timed-child.c)

---
Agent session: 6b10a339-cc48-83eb-b530-cc5ac6960050 (Codex thread ID, no share URL is exposed)
Model: OpenAI / GPT-6
