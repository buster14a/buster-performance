# Wavefront Wide-Union ABI Diagnosis (#7234-#7237, #7240-#7241)

Evidence record for the ABI diagnosis of `buster14a/buster` issues `#7234`, `#7235`, `#7236`, `#7237`, `#7240`, and `#7241` (all filed from hosted search `#5715` G1 on base commit `886c9a1408d7c34f16e556ddbc3d32ce63b24ddb`, profile `v3/v3/plain`).

## Summary and Root-Cause Map

All six issues are caused by **one shared ABI classification defect** in `wf_opt_wide_class_cold` (`src/buster/compiler/opt/capture.c:652-829`), called from `wf_sysv_classify_struct_cold` (`src/buster/compiler/lower_c17.c:458, 482`). Both `-O0` lowering (`src/buster/compiler/lower.c`, `src/buster/compiler/lower_c17.c`) and `-O2` (`src/buster/compiler/opt/b1.c`, `src/buster/compiler/opt/b2_soa.c`, `src/buster/compiler/opt/x86_64/emit.c`) consume the same classification, so `buster-opt -O0` and `buster-opt -O2` agree with each other while both disagree with Clang 23.1.4, GCC 13.3.0, and the System V AMD64 psABI.

### Violated psABI §3.2.3 Rule

- **Step 4**: Each field of an aggregate is classified **recursively** (including post-merger cleanup on that nested aggregate) before merging into the enclosing aggregate.
- **Step 5(c)**: If an aggregate's size exceeds two eightbytes (`> 16` bytes) and its first eightbyte is not `SSE` or **any other eightbyte is not `SSEUP`**, the aggregate classifies as **`MEMORY`**.
- **Step 5(a)**: If any merged field/eightbyte has class **`MEMORY`**, the enclosing aggregate classifies as **`MEMORY`**.

Applied to both reported tokens:

1. **Group A (`#7234-#7237`)** — `struct S0_2 { double m1; } __attribute__((aligned(32)));` inside `union S0_5 { struct S0_2 m3[1]; Char32 m4; };`:
   - `sizeof(struct S0_2) == 32 > 16`, eightbytes `[SSE, NO_CLASS, NO_CLASS, NO_CLASS]` -> Step 5(c) => **`MEMORY`** -> Step 5(a) => `union S0_5` = **`MEMORY`**.
2. **Group B (`#7240-#7241`; sibling `#7238-#7239`)** — `struct S0_5 { UChar16 m4; } __attribute__((aligned(32)));` inside `union S0_8 { struct S0_5 m6[1]; ULong32 m7; };`:
   - `sizeof(struct S0_5) == 32 > 16`, eightbytes `[SSE, SSEUP, NO_CLASS, NO_CLASS]` -> Step 5(c) => **`MEMORY`** -> Step 5(a) => `union S0_8` = **`MEMORY`**.

### Defect Mechanism in `wf_opt_wide_class_cold`

1. At `capture.c:728-733` (`ai.elem_count == 1u`) and `capture.c:754-812` (nested struct/union), `wf_opt_wide_class_cold` flattens every nested aggregate onto its single worklist without checking whether a nested aggregate with `si.size > 16u` recursively classifies as `MEMORY`.
2. At `capture.c:785` (`else if (si.first_field != 0u)`), a nested `si.size > 16u` aggregate with zero named fields in `struct_fields` (such as `struct { int : 1; } __attribute__((aligned(32)))` of size 32) is silently skipped instead of returning `WF_SYSV_MEMORY`.
3. Any future compiler fix must check nested aggregates with `si.size > 16u` **before** checking `si.first_field != 0u`, rejecting any nested `> 16`-byte aggregate that does not itself recursively classify as `WF_SYSV_WIDE`.

## Machine-Code Explanation of Reported Symptoms

- **`#7234-#7237` (`clang/gcc > O0/O2`: `from byte 16 0000000000000000, not 81088109810a810b`)**:
  - Clang (`caller.0.o`) and GCC (`caller.1.o`) store `union S0_5` to `(%rsp)` via `%ymm0`, then emit `vzeroupper` before `callq f0`. Bytes `0..15` coincidentally remain in `%xmm0` while `vzeroupper` clears bytes `16..31` to zero. Buster's `-O0`/`-O2` callee reads `%ymm0`, matches bytes `0..15` by scratch-register coincidence, and fails at byte 16.
- **`#7240-#7241` (`O2 > clang/gcc`: `argument 18 (union S0_8): from byte 0 5b5b5b5b5b5b5b5b, not 1280128112821283`)**:
  - `buster-opt -O2` (`caller.3.o`) passes `a18` in `%ymm1` and shifts `a19` (`struct S0_11`) 48 bytes early to `0x50(%rsp)` (while aligning `%rsp` to 32 via `andq $-0x20, %rsp` for local stack layout). Clang/GCC read `a18` from the stack with aligned `vmovaps`/`vmovdqa` without faulting and observe `0x5b` stack poison.
  - *(Sibling `#7238-#7239` `O0 > clang/gcc: signal 11`)*: `caller.2.o` (`-O0`) leaves `%rsp % 32 == 16` because it does not know `a18` is a 32-byte-aligned memory argument, so Clang/GCC's aligned load raises `SIGSEGV`.
  - *(Reverse Replay B `clang/gcc > O0/O2` failing on `argument 19`)*: Clang/GCC copy `a18` to the stack through `%ymm1` without emitting `vzeroupper` (because `a9` is in `%ymm0`), so Buster's callee reads all 32 bytes of `a18` from `%ymm1` by coincidence and fails on `a19` by reading the `0x5b`-filled alignment gap at `0x50(%rsp)`.

## Separation: Wrong Values vs. Padding vs. Documented ABI Exceptions

| Category | Evidence | Verdict |
| --- | --- | --- |
| **Wrong values (Buster defect)** | Reduced defined-C `wide_overaligned_union.c` initializes/reads only active members: full-width `.m4`/`.m7` (zero padding) and small `.m3[0].m1`/`.m6[0].m4` (padding poisoned with `0xA5` and never read) with flanking `double` + stack `tail`, plus returns (`sret` vs `ymm0`/`zmm0`). | Fails 100% of defect cases in both directions (`clang/gcc <-> opt0/opt2`) at `-O0` and `-O2`, on both `v3` (`26/26`) and `v4` (`30/30`), with zero `-O2` fallbacks. |
| **Padding (not a defect)** | `struct S0_2` bytes `8..31`, `struct S0_5` bytes `16..31`, `struct S0_11 { unsigned char m9; int : 19; }` bytes `1..3` (`0xeeeeee` in raw `wf_calls`). | Excluded from reduced checks; `ctl_s11_pad` poisons bytes `1..3` with `0xA5` and `0x5A` and passes all 32 `v3`/`v4` pairings. |
| **`wide-union` exception (`known.tsv`)** | Union of 32/64B vector and multi-element array `> 16`B (`int[8]`, `double[4]`). | Does **not** apply: Clang 23 and GCC 13 both classify `[1]` of a `> 16`B over-aligned struct in a union as `MEMORY` (`OverAligned*` probe rows pass `--mode clang` and `--mode psabi` with zero exception tags). |
| **`unnamed-bits` exception (`known.tsv`)** | Unnamed bit-fields (`NO_CLASS` in Clang/psABI vs `INTEGER` in GCC). | Does **not** apply to `S0_11` (named `m9` makes eightbyte 0 `INTEGER` in both) or 24-byte `Bitfield24` (`sizeof == 24 > 16` -> `MEMORY` in both Clang and GCC; distinct from 16-byte `struct { double; long : 64; }`). |
| **`buster-cc` and `#6352` `-O2` fallback** | `buster-cc` ignores `-march` (passes all `> 16`B in `MEMORY`); Replay B's unshrunk 19-arg `f0` fell back to `-O0` (`compile.3.log`). | Orthogonal: reduced `wide_overaligned_union.c` compiles at `-O2` with **0** `--opt-report` fallbacks. |

## Environment

- Host: Linux x86-64 VM supporting both `x86-64-v3` and `x86-64-v4` (`avx2`, `avx512f`, `avx512dq`, `avx512cd`, `avx512bw`, `avx512vl`; no Benchpress run used).
- Reference compilers: staged Clang `23.1.4` (`hosted-tools.lock` toolchain), system GCC `13.3.0` (`Ubuntu 13.3.0-6ubuntu2~24.04.1`).
- Buster base: `886c9a1408d7c34f16e556ddbc3d32ce63b24ddb` (`build/v3/buster-opt`, `build/v3/buster-cc`, `build/wf_calls`; zero compiler edits).

## Files in This Record

- `replay_A_disasm.txt`: `wf_calls replay` output, generated `caller.0.c`, and disassembly of `caller.{0..3}.o` / `callee.{0..3}.o` for `#7234-#7237`.
- `replay_B_disasm.txt`: `wf_calls replay` output, `compile.3.log`, generated `caller.0.c`, and disassembly of `caller.{0..3}.o` / `callee.{0..3}.o` for `#7240-#7241`.
- `truth_table_disasm.txt`: 4-compiler (`clang 23.1.4`, `gcc 13.3.0`, `buster-opt -O0`, `buster-opt -O2`) `v3`/`v4` shape table and edge-case disassembly (including `first_field == 0`, 24B bit-field struct, and controls).
- `probe_logs_v3_v4.txt`: Complete SysV x86-64 assembly location probe outputs (`50` observations per side across `v3` and `v4`).
- `defined_c_matrix_v3_v4.txt`: Complete 32-pairing `v3`/`v4` defined-C active-member matrix (`--controls` and `--defects`), `-O2` Clang/GCC cross-check, and `buster-cc` control pairings.
- `gate_and_policy_checks.txt`: Local verification log (`guide-size`, `single_return`, `style`, `inventory`, `restructure`, `wf_opt_abi`, `wf_opt_wide_abi`, non-AVX-512 path, no-GCC path).
- `SHA256SUMS.txt`: SHA-256 checksums for all files in this record.
