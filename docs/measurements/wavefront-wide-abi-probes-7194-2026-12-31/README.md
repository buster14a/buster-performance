# Wavefront `wide_abi.c` explicit `-DWIDE` switch and SysV ABI location probes (`buster#7194`)

Pre-review correctness and ABI-probe verification record for `buster14a/buster#7194` (part of `#7187`). No compiler or compiler driver sources changed, and no benchmark timing was run (timing is not requested for this test-only issue).

## Revisions and environment

- **Base (`origin/main`)**: `9459439deaad18ab904ef396ead54a6827fd42f2` (`Merge pull request #7205`, `#7193`)
- **Branch**: `neon/astra-7187-7194`
- **Head**: `66603ae13e9c02b2dac49b0550269f3805d59042`
- **Changed files**:
  - `src/samples/compiler/opt/exec/wide_abi.c`
  - `src/samples/compiler/opt/exec/abi_main.c`
  - `src/tests/compiler/gates_opt.c`
  - `docs/commands/wavefront-wide.md`
- **Host hardware**: Linux x86-64 with AVX-512 (`minipc`, `__builtin_cpu_supports("x86-64-v4") == 1`)
- **CPU-limited non-AVX-512 emulation (clearly distinguished from hardware)**: `qemu-x86_64 -cpu Haswell` (`v3=1, v4=0, avx512f=0`) against a baseline x86-64 Arch Linux glibc sysroot (since the host's CachyOS `libc.so.6`/`crt1.o` carries `x86-64-v4` ELF ISA requirements)
- **Toolchains**: pinned Clang `23.1.4` (`7a941dfb2877a0b8cf30323fefa85ad019e0b0f5`) and user-local cached GCC `16.2.1 20260810`

## Summary of checks

1. **Full `wf_gates` on AVX-512 hardware (`wf_gates_summary.log`)**:
   - **16/16 gates PASS** (`build`, `self`, `tile`, `ctest`, `sqlite`, `lua`, `musl`, `rad`, `libraries`, `skip`, `tokfuzz`, `objcheck`, `opt`, `san`, `cxx`, `calls`; exit `0`, total `429.28s`).
   - `wf_opt_wide_abi`: `40 pairings (40 run)` of `clang`, `gcc`, `buster-opt -O0`, and `buster-opt -O2` at `x86-64-v3` (`-DWIDE=32`) and `x86-64-v4` (`-DWIDE=64`), including `8` `-DPSABI` GCC pairings, `-DCLEAN`, and `--opt-verify`; `18` positive SysV location probe runs and `30` flipped-expectation refusals PASS.
   - `wf_opt_abi` (`abi.c` with plain `abi_main.c`, no `-DWIDE_PROBE`): `12 pairings` PASS.
   - `wf_dr_march_macros`: PASS (independent of `wide_abi.c`).
   - `wf_calls`: `base` 1468 right / 32 listed / 0 unexpected; `v3` 591 right / 9 listed / 0 unexpected; `v4` 591 right / 9 listed / 0 unexpected.

2. **SysV assembly location probes, controls, and negative flips (`probes_v3_and_v4.log`, `negative_flips.log`)**:
   - Core 6-row table verified across all 4 gate compilers (both `a` and `b` sides, all 4 directions: `callee-arg`, `caller-arg`, `callee-ret`, `caller-ret`):
     - `V32`, `One32`, `WithFloat`: v3 `register(ymm0)` / `register(ymm0)`, v4 `register(ymm0)` / `register(ymm0)`.
     - `V64`: v3 `memory` / `memory` (clang result exception explicitly named: `split-registers(ymm0+ymm1)`), v4 `register(zmm0)` / `register(zmm0)`.
     - `One64`: v3 `memory` / `memory`, v4 `register(zmm0)` / `register(zmm0)`.
     - `WithInts`: v3 `memory` / `memory`, v4 `memory` / `memory` (clang exception explicitly named: `register(ymm0)`).
   - Documented clang exceptions (`WithNothing`, `NoneFirst`, `NamedVarV32`, plus clang v3 `V64` split-register return) verified and named explicitly; GCC unnamed-wide-union exception kept separate in `wide_abi.c`.
   - Independent assembly controls PASS (`20/20` at v3, `23/23` at v4): register stubs report `register`, memory stubs (with deliberate scratch-register copies modeling `buster-cc` and GCC) report `memory`, split-register stubs report `split-registers`, and malformed/partial/wrong-reg/bad-rax/mismatch stubs report `invalid`.
   - Turning-round negative tests (`--flip-row` × `arg`/`ret` for all 6 core rows at v3 and v4, plus `--flip-control reg`/`mem` and clang `WithInts` flips): every single flip exited `1` with exact `FAIL` expected-vs-observed diagnostics.

3. **Manual `buster-cc` vs `buster-opt` at `-march=x86-64-v4 -DWIDE=64` (`manual_buster_cc_v4.log`)**:
   - Compiled with Release `buster-cc` and Release `buster-opt` (`-O0` and `-O2`) using `-DWIDE=64` and zero forced feature macros (`__AVX512F__` untouched).
   - Linked cleanly (`rc=0`) in both directions (`cc_a + opt0_b`, `opt0_a + cc_b`, `cc_a + opt2_b`, `opt2_a + cc_b`).
   - Probed independently without crashing: `buster-cc` reported `34/34 observed=memory` on both side `a` and side `b` (`--mode report`, `rc=0`) and failed `--mode psabi` cleanly (`rc=1`, 30 `FAIL`, 4 `PASS` on `WithInts`); contrasting `buster-opt -O0` and `buster-opt -O2` passed `--mode psabi` (`rc=0`, 34/34 `PASS`).

4. **Non-AVX-512 CPU guard: hardware vs QEMU Haswell emulation (`non_avx512_emulation.log`)**:
   - **Direct Haswell emulation (`qemu-x86_64 -cpu Haswell`, `v4=0`)**: all v3 pairings, v3 controls (`20/20`), all 4 compilers' v3 probes (`34/34` each), and all 12 v3 row flips (`rc=1`) ran cleanly with zero AVX-512 instructions executed; v4 `--probe --width 64` hit the CPU guard cleanly (`rc=2`, no `SIGILL`), while raw v4 execution hit `SIGILL` (`rc=132`).
   - **Unmodified `wf_gates --only self` under `qemu-x86_64 -cpu Haswell` + `strace -f -e trace=execve`**: `wf_opt_wide_abi` printed `40 pairings (20 run) ... (x86-64-v4 runs SKIPPED: this CPU has no AVX-512); ... 9 positive runs and 15 flipped-expectation refusals PASS`. Raw counts: `14` v4 `.o` built, `20` v4 executables linked (`20` `buster-ld` links), `0` v4 pairing `execve`s, `0` v4 probe `execve`s, `0` v4 probe logs (`20` v3 pairing `execve`s and `24` v3 probe `execve`s). (Only unrelated `PR_SET_THP_DISABLE` in `wf_opt_arena_reuse` is unsupported by QEMU user-mode.)

5. **Policy, style, and DCO checks (`policy_and_dco.log`)**:
   - `style self-test` (18/18), `style check` (0 failures), `single_return check` (0 failures), `source-checks` (51 passed), `inventory check` (192 entries, 0 problems), `guide-size` (pass; `wavefront-wide.md` 28,034 B), `changes --self-test` (1,104 checks, 0 failures), `.githooks/test-sign-off.c` (pass), `build/dco audit` (2 signed, 0 missing), `queue-conflicts --local` (clean merge).

## Files

- `wf_gates_summary.log` — full `wf_gates` run log
- `probes_v3_and_v4.log` — all positive control and compiler probe outputs at v3 and v4
- `negative_flips.log` — all turning-round negative commands, exit statuses, and `FAIL` diagnostics
- `manual_buster_cc_v4.log` — manual `buster-cc` vs `buster-opt` v4 compile/link commands and probe outputs
- `non_avx512_emulation.log` — QEMU Haswell direct and `strace`-counted non-AVX-512 evidence
- `policy_and_dco.log` — policy, style, single-return, inventory, DCO, and queue-conflicts logs
- `SHA256SUMS.txt` — hashes of the built Release binaries (not committed) and archived text logs
