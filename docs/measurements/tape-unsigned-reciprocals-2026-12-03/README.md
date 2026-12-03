# Unsigned constant divisors on tape

The four static unsigned division sites in the complete GNU gnulib `umaxtostr.c` translation unit became four high products. Formatting and independently checking 262,144 decimal strings improved from 12.073 to 4.572 ms on the locked Ryzen 7 9700X. The tape emitter now shares Tier 1’s existing Granlund–Montgomery reciprocal calculation. It handles 32- and 64-bit quotient and remainder, including multipliers requiring a correction and even divisors requiring a pre-shift. The existing fixed-register dividend setup serves the hardware and reciprocal paths. [Compiler revision](https://github.com/buster14a/buster/commit/346ab105b54cefab2062c507876abae32ed9c879)

## Code and answers

| Complete object | Unsigned division sites, base → candidate | Signed division sites | Text bytes, base → candidate |
| --- | ---: | ---: | ---: |
| GNU gnulib umaxtostr.c | 4 → 0 | 0 | 646 → 697 |
| Git 2.47.1 encode_85 with its alphabet | 2 → 0 | 0 | 218 → 226 |
| SQLite 3.53.2 amalgamation | 85 → 60 | 283 | 959,654 → 959,894 |
| Generated quotient/remainder and mixed expressions | 3,263 → 6 | 0 | 158,784 → 187,640 |
| Variable, signed and power-of-two control | 2 → 2 | 2 | 127 → 127 |

The five base and candidate ELF files from the independent cloud replay matched all ten native reference objects byte for byte, including the SQLite amalgamations. Tape produced all ten. The 1,824-byte variable/signed/power-of-two control object is identical on both revisions. GNU gnulib’s public formatter function grew from 198 to 249 bytes. [Exact objects and instruction counts](objects.tsv) · [Disassembly counting script](objects.sh)

- GNU gnulib’s original implementation and SQLite’s public `sqlite3_snprintf` each formatted 262,144 values. Both were checked byte for byte against libc `snprintf`. Inputs include zero, values near the unsigned maximum and a mixture of short and long decimal representations. [Decimal oracle](number-driver.c)
- The complete, unmodified Git 2.47.1 base85 translation unit took Buster’s full fallback. Its output agreed with the independent encoder. The measured tape workload extracts the original `encode_85` implementation, alphabet and debug-disabled logging macros verbatim. It encoded 4,096 actual blob IDs from the Buster source tree over 16 rounds. Each side verified 1,638,400 encoded bytes. [Source extractor](extract-git.sh) · [Input and encoding oracle](git-driver.c) · [Upstream Git](https://github.com/git/git/blob/v2.47.1/base85.c)
- The oracle made 1,247,488 calls per compiler. It checked 384 divisor entries at each of two widths, quotient, remainder and a mixed multi-operand expression over 513 dividends per entry. Values cover exact multiples, their neighbors, minimum and maximum quotients and deterministic random inputs. A further 65,536 calls checked a pointer-updating compound assignment mixed with a variable divisor. The independent variable-divisor control passed 1,048,576 calls per compiler. The ordinary and instrumented candidate compilers produced identical objects on the complete replay. [Generator](generate.c) · [Divisors](divisors.h) · [Runtime oracle](oracle.c)
- Ordinary and sanitizer builds each passed 116 executable tape fixtures over four windows, 208 intentional refusals, 122 debug objects and six GDB stops. All nine upstream SQLite CLI scripts and four repository SQL scripts agreed with Clang. Tier 1 selection passed 1,523,125 checks, and Tier 1 fragment emission passed 393,251. The permanent fixture checks correction cases, pre-shifts, large immediates and live values competing for the fixed registers.

## Locked Ryzen 7 9700X

| Workload | Base median (ms) | Candidate median (ms) | Base-copy median (ms) | Base user instructions | Candidate user instructions |
| --- | ---: | ---: | ---: | ---: | ---: |
| decimal | 12.073 | 4.572 | 11.957 | 74,102,006 | 88,438,620 |
| git | 3.946 | 2.568 | 3.939 | 62,184,746 | 67,099,946 |
| sqlite-fmt | 16.679 | 16.399 | 16.583 | 157,331,548 | 157,887,608 |
| speedtest | 121.799 | 122.315 | 121.270 | 1,672,909,106 | 1,673,735,938 |
| control | 9.516 | 9.572 | 9.544 | 95,688,281 | 95,688,281 |
| compile | 13.631 | 13.658 | 13.666 | 155,868,180 | 155,876,893 |
| compile-generated | 1.269 | 1.362 | 1.319 | 17,678,341 | 18,232,118 |

Real GNU decimal formatting was 2.64× as fast and Git’s isolated base85 encoder was 1.54× as fast, despite additional retired instructions and a larger text section. SQLite’s decimal formatting took 16.679 → 16.399 ms. Its verified size-8 main speedtest took 121.799 → 122.315 ms, with a base-copy control of 121.270 ms. Compiler medians were 13.631 → 13.658 ms on SQLite and 1.269 → 1.362 ms on the generated arithmetic batch. On the latter the base copy took 1.319 ms and candidate instruction count increased by 3.1%. These are workload-specific results.

Benchpress built both compilers with `BUSTER_HOST_ARCH=znver5 ./build.sh --config Release --jobs 8`. Every build and observation acquired the host’s exclusive lock. Each workload had a warmup and 12 observations per side in six counterbalanced orders repeated twice. The third executable was a byte-identical copy of the base. The timer measures fork through wait4 using CLOCK_MONOTONIC_RAW, CPU 2 with the performance governor. Cycles and instructions cover the timer and child in user space. Every program run checked its result. Each timed compiler run wrote a fresh tmpfs object whose SHA-256 was checked against its reference. All 273 executions passed. [Samples](benchpress/samples.tsv) · [Counters and outputs](benchpress/perf.txt.gz) · [Host load](benchpress/host-load.txt.gz) · [Artifact hashes](benchpress/artifacts.tsv) · [Timer](benchpress/timed-child.c)

## Reproduce

Build Buster at base `a86d7d8aaef9a7c14763f084865cd48491c21cd7` and candidate `346ab105b54cefab2062c507876abae32ed9c879`. Use the project’s frozen preprocessor-391e729af658 corpus and Clang 23.1.4. Check out GNU gnulib at `eedf47b2d43288f528db62ccd1cd2ce55eda92d4` and Git at `v2.47.1`. The two configuration definitions supplied here satisfy gnulib’s config-header guard and optional nodiscard annotation in this standalone build. The replay verifies hashes for the upstream inputs, generated kernels and Git object-ID corpus. [gnulib source](https://github.com/coreutils/gnulib/tree/eedf47b2d43288f528db62ccd1cd2ce55eda92d4/lib) · [Input hashes](inputs.sha256) · [Replay](replay.sh)

```sh
BASE=/absolute/base/build/compiler HEAD_COMPILER=/absolute/candidate/build/compiler \
CLANG=/absolute/toolchain/bin/clang BUSTER_FROZEN_CORPUS=/absolute/corpus \
GIT_SRC=/absolute/git-2.47.1 GNULIB_DIR=/absolute/gnulib/lib BUSTER_REPO=/absolute/buster \
OUTPUT_DIR=/tmp/buster-reciprocal-replay bash replay.sh
```

---
Agent session: 6b10a339-cc48-83eb-b530-cc5ac6960050 (Codex thread ID, no share URL is exposed)
Model: OpenAI / GPT-6
