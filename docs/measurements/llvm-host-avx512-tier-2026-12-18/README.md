# Does an AVX-512 build of Clang/LLD pay? Kill test, staged (2026-12-18)

Issue: [buster14a/buster#5446](https://github.com/buster14a/buster/issues/5446)

**Question.** Is a separate x86-64-v4 build of the toolchain (clang + lld) worth maintaining next to an x86-64-v3 baseline, for the speed of the compiler and linker processes themselves (not of the code they generate)? The full research report, with the LLVM 23.1.8, glibc 2.44 and Linux source audit and the recipe, is in [`report.md`](report.md).

**Owner decisions (2026-12-18):**
- The baseline CPU is **x86-64-v3** and the glibc floor is **2.33+**, so the AVX-512 question is exactly v4 against v3.
- The kill test is built in a cloud container and run on the 9700X later.

**Status: built and verified in a cloud container; not yet run on the 9700X.** Nothing in this record is a timing. The timed run is `scripts/run-9700x.sh`; see "Running it" below.

## Arms

All three arms share these settings:
- LLVM `llvmorg-23.1.8` (`8bd1f7f0e77138b8a5a310dd1d74e74510aa32a3`), clang + lld, `LLVM_TARGETS_TO_BUILD=X86`.
- `Release` (`-O3`), with no PGO, no LTO and no BOLT, `-gline-tables-only`, `-mtune=generic`.
- The C++ standard library linked statically.
- Built by the same bootstrap compiler: Ubuntu 24.04's apt clang 23.1.8 (`++20261215074230+8bd1f7f0e771`, the same LLVM commit).
- Full CMake line in [`scripts/build-arm.sh`](scripts/build-arm.sh).

| Arm | Build | Purpose |
|---|---|---|
| `v3` | `-march=x86-64-v3 -mtune=generic` | shipping baseline |
| `v4` | `-march=x86-64-v4 -mtune=generic` | AVX-512 candidate. With generic tuning, 512-bit vectors are allowed. |
| `v4s` | `v4`'s objects relinked with `-Wl,--shuffle-sections='.text*=1'` ([`scripts/relink-shuffled.sh`](scripts/relink-shuffled.sh)) | same-ISA layout control: what code placement alone does |

`-mtune=generic` is explicit on purpose. When clang is given `-march` it passes no `-tune-cpu`, so `-march=x86-64-v4` alone would also switch to the SkylakeServer scheduling model and 256-bit-preferring tuning (`clang/lib/Driver/ToolChains/Clang.cpp:2234–2237`, `llvm/lib/Target/X86/X86.td:2263–2272`).

## Workloads (one core, CPU 2)

- **SQLite 3.55.0 amalgamation:** `clang-23 --target=x86_64-linux-gnu -march=x86-64 -O2 -c sqlite3.c`. The zip's SHA3-256 `d1ae05ff…824214` matches sqlite.org; its SHA-256 is `c3408626…fd782`.
- **LLD:** relinking clang-23 from the v3 arm's own objects. The input is captured with `--reproduce` (`inputs/clang-link.tar`, 725 MB: a PIE with line tables and static libstdc++), and each arm links it with `--threads=1 --build-id=none`. Ubuntu's clang passes `--build-id=sha1` by default; it is overridden here because sha1 runs BLAKE3, which is dispatched at run time and identical in every arm.

Each round runs every arm on both workloads in rotated order, inside one `exclusive.sh` hold. Every run is under `perf stat` (`task-clock, cycles:u/k, instructions:u/k`), with wall time and peak RSS from [`rusage_run.c`](scripts/rusage_run.c). Outputs go to distinct names on `/dev/shm`, and every arm's outputs are compared with `cmp` against v3's in every round: any difference voids the round. Round 0 is an uncounted warm-up, followed by 11 counted rounds. One further hold takes precise samples (`cycles:upp`, which uses IBS on AMD, falling back to `ibs_op//`) of arm v4 on both workloads. [`kt_ibs_share.c`](scripts/kt_ibs_share.c) then reports the share of samples landing on an AVX-512 instruction, or in a function containing one.

## Kill criteria (decided before the run)

The v4 build is **not worth maintaining** if either holds:
1. Under **1%** of v4's precise samples (in clang-23/lld) fall on AVX-512 instructions. That is the Amdahl ceiling: even free AVX-512 instructions could not pay.
2. The median paired ratio `v4/v3` of `cycles:u` is within the `v4s/v4` layout spread (its [min, max] across rounds), on both workloads.

Otherwise, rerun with PGO (report §4) before deciding. The report projects at most a 0–1% gain; that is a projection, not a measurement.

## What the container verified (static and correctness, not timings)

**Outputs are byte-identical across arms.** All three arms produce the same `sqlite3.o` (SHA-256 `c125bcfa…2e4d`) and the same linked clang (`e741e162…129a`). Host ISA does not change generated code.

**AVX-512 census**, from [`kt_avx512_census.c`](scripts/kt_avx512_census.c) over `objdump -d`. It counts instructions using ZMM, mask registers, xmm/ymm16–31 or an EVEX-only mnemonic.

| Binary | AVX-512 instructions | Functions | Where |
|---|---:|---:|---|
| Ubuntu apt `libLLVM.so.23.1` (same commit, its baseline build) | 2,880 | (stripped: one symbol region) | the BLAKE3 assembly only |
| v3 `clang-23` | 2,880 | 4 | `_llvm_blake3_hash_many_avx512`, `compress_xof`, `compress_in_place`, `xof_many`, which BLAKE3 selects at run time after a CPUID + XCR0 check |
| v4 `clang-23` | 118,794 | 6,280 | compiler-generated. Mnemonics: `vmovups` 44,757; `vmovdqu64` 13,198; `kxnorb` 3,522; `vpaddd` 3,327; `vpternlogq` 3,213 … ZMM in 95,538 instructions, mask registers in 22,464 (kt_avx512_census counts each instruction once). Top functions are pass-pipeline builders and `EmitX86BuiltinExpr`, i.e. object copies and zeroing, not loops. |
| v4 `lld` | 97,106 | 4,489 | compiler-generated |

The top-40 lists are in [`census/`](census/).

So the v4 build does execute AVX-512 *somewhere*; the question for the 9700X is whether any of it is hot. The v3 arm's only AVX-512 is the same runtime-dispatched BLAKE3 every baseline build has.

**ABI of the staged binaries:** each needs only `libc.so.6`, `libm.so.6` and `ld-linux-x86-64.so.2`, with highest symbol version `GLIBC_2.38`, because they were built on Ubuntu 24.04. benchpress has glibc 2.44, so they run there. They do *not* meet the product's 2.33 floor, which the report's recipe meets by building against an older sysroot.

**Shipping and hashes:**
- Binaries are shipped with `--strip-debug`; `.symtab`, `.text` and layout are unchanged.
- [`staged-SHA256SUMS`](staged-SHA256SUMS) covers every staged file.
- [`unstripped-SHA256SUMS`](unstripped-SHA256SUMS) covers the unstripped builds and the inputs.
- The binaries themselves are not in this repository (size limits).

## Running it

**Staged 2026-12-18:** the tree described by `staged-SHA256SUMS` was copied to `~/llvm-host-isa-kt` on benchpress, so steps 1–2 can be skipped while it is there. `run-9700x.sh` checks every staged file against `SHA256SUMS` before its first hold.

1. **Rebuild the binaries.** They lived only in the session's container, which is gone once the session is reclaimed. Rebuild them in any Linux container with clang 23.1.8, CMake, Ninja and zstd (about 50 min per arm on 4 CPUs):

   ```bash
   bash scripts/container-build.sh /path/to/work
   ```
2. **Copy the staged tree** to `~/llvm-host-isa-kt` on benchpress. This copies files only:

   ```bash
   bash scripts/ship.sh /path/to/work/stage
   ```
3. **Run on benchpress** (12 short holds of about 30–60 s each, plus one IBS hold and one hold to unpack the LLD input):

   ```bash
   ~/llvm-host-isa-kt/scripts/run-9700x.sh
   ```

   It prints `kt_summary`'s medians and paired ratios, then the IBS shares, and leaves everything under `~/llvm-host-isa-kt/results/<UTC time>/`. Copy that directory here as `run-<date>/`.

Whoever runs it must pass `EXCLUSIVE_OWNER`, `EXCLUSIVE_TITLE` and `EXCLUSIVE_LINK`, or accept the defaults in the script.

## Files

- [`report.md`](report.md): research report: source audit, design comparison, build recipe, the full A/B design.
- `scripts/`:
  - [`container-build.sh`](scripts/container-build.sh): clone, build both arms, relink, capture the LLD input, census, stage.
  - [`build-arm.sh`](scripts/build-arm.sh), [`relink-shuffled.sh`](scripts/relink-shuffled.sh), [`stage.sh`](scripts/stage.sh), [`ship.sh`](scripts/ship.sh)
  - [`run-9700x.sh`](scripts/run-9700x.sh), [`round.sh`](scripts/round.sh), [`ibs.sh`](scripts/ibs.sh): the locked run.
  - [`rusage_run.c`](scripts/rusage_run.c), [`kt_summary.c`](scripts/kt_summary.c), [`kt_ibs_share.c`](scripts/kt_ibs_share.c), [`kt_avx512_census.c`](scripts/kt_avx512_census.c): small C tools.
- [`census/`](census/): per-function AVX-512 counts (top 40) for v3 and v4, and the Ubuntu libLLVM census.

---
Agent session: [private session](https://claude.ai/code/session_01TiDLntYokt6yr46dLYrka6)
Model: Anthropic / claude-opus-5-5
