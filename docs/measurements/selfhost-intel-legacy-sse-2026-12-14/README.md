# Stage 2's self-host smoke on Intel Sapphire/Emerald/Granite Rapids: legacy SSE under a dirty upper state

Why `selfhost.yml`'s stage 2 (Buster built by the Clang-built Buster, default path, `--lanes 1`) runs its smoke commands
4 to 10 times slower on Azure's Emerald Rapids (8573C) and Granite Rapids (6973P-C) runners than on Zen 5 (9V45),
when the Clang-built stage 1 shows no such gap. Measured 2026-12-14 at buster `4e46189e` (and the merge-queue revision
`72c4848f` for the revision check), in a cloud session's VM: **Intel family 6 model 207 (Emerald Rapids), 4 vCPUs,
2.1 GHz, kernel 6.18**, no hardware counters (perf `cpu-clock` sampling only). Not run on the 9700X: the Zen comparison is
CI's (`ci/stage2-smoke.tsv`). Filed as [buster#5118](https://github.com/buster14a/buster/issues/5118).

## Cause: legacy SSE while ymm/zmm0-15's upper halves are dirty

The tape path (the default C path, `c_tape*`) writes legacy (non-VEX) SSE between AVX-512 instructions, and nothing
before them clears the upper state. On this CPU **each legacy SSE instruction then costs about 37 ns (~100 cycles)**,
even a register-to-register `movdqa` (`harness/legacy_state.c`):

| State before 4 register moves | legacy `movdqa` | VEX `vmovdqa` |
| --- | ---: | ---: |
| zmm0 written (dirty) | 147-155 ns | 0.69 ns |
| ymm0 written (dirty) | 147-151 ns | |
| only zmm16 written | 0.66 ns | |
| after `vzeroupper` | 0.67 ns | |

That is an assist-sized cost per instruction, not the one-uop blend/false dependency that Intel documents for Skylake and
Ice Lake (and CI's Ice Lake 8370C runs stage 2 at 1.3x the 9V45's time, as its clock explains).

The two hot sites in stage 2:

- `tape_cc_copy_record` (`c_tape_values.c`): a record or vector value copied in 16-byte `movdqu` chunks through a free
  xmm register. In stage 2, a 64-byte `__m512i` passes through four legacy `movdqu` load/store pairs between `vmovdqu64`s
  (`compute_fields`, `encode_group`).
- `tape_v_move` (`c_tape_vector.c`), 16-byte vector moves: the intrinsic wrappers, for example
  `_mm512_castsi256_si512`'s body is `vmovdqu %ymm0` then eight legacy `movdqu` then `vmovdqu64 ... %zmm0`.
  `tape_v_encoding` picks `TAPE_V_LEGACY` for every 16-byte vector operation as well.

Stage 2 holds 276,432 legacy `movdqu/movups/movaps/movdqa` against 91,688 VEX ones. In `test-link`'s profile 42% of the
samples sit on a legacy `movdqu`, and most of the rest on the `vmovdqu64` or `leave` just after one (skid).

`harness/legacy_copy.c` reproduces stage 2's copy (a `vmovdqu64` store, then four 16-byte reload/store pairs, then a
64-byte reload): **160-170 ns with legacy `movdqu`, 11.6-12.0 ns with VEX `vmovdqu`**. A `vzeroupper` at the top of
the iteration doesn't help, because the zmm writes re-dirty the state before the copy.

It isn't `-march=native`'s feature choice. A stage 2 built with `-march=icelake-server` on this machine is as slow
(`test-link` 2.16 s, against 2.24 s native). The same code just runs slowly on this microarchitecture.

### What VEX-encoding the two sites recovers (stage 2 built with `-g`)

`experimental-tape-vex-copies.diff` adds a VEX head to the tape's instruction writer (`BUSTER_TAPE_X_VEX`: a C5/C4
prefix with vvvv unused, L=0) and uses it for those two `movdqu` sites only. It **isn't gated on the target having AVX**,
so it isn't mergeable as it stands. Stage 2 rebuilt with it (`harness/stage2.sh`) keeps 436 legacy `movdqu`. The
smoke outputs are byte-identical to the base stage 2's for test-link, test-bindings, test-dataflow, test-types, test-ir,
test-calling-convention and test-diagnostics (test-lanes prints timing ticks, which vary between runs). Wall times
(`ab-long-commands.txt`, `harness/ab.sh`; single runs):

| Command | stage 2 | stage 2, VEX copies | stage 1 (Clang) |
| --- | ---: | ---: | ---: |
| test-link | 2.17-2.32 s | 0.31 s | 0.09 s |
| test-bindings | 0.57-0.62 s | 0.18 s | 0.09 s |
| test-branch-sizing | 78.4 s | 11.9 s | 2.2 s |
| test-x86-encoder | 73.8 s | 15.5 s | 3.9 s |
| test-refinement src | 90.8 s | 25.1 s | 4.4 s |
| test-x86-semantics | 3.1 s | 3.5 s | 1.0 s |
| test-lexer | 59.4 s | 58.3 s | 7.0 s |
| test-baked-tables | 20.3 s | 19.7 s | 0.6 s |

## Correction: there is no environmental residual; the fix's qualification

This record first reported test-lexer, test-baked-tables and test-diagnostics as 3-11x slower on Azure's Intel runners
than on this VM at the same revision, and so as an open cause beyond the generated code. That was wrong. The stage 2
binaries above (`harness/stage2.sh`) were built with `build.sh print-compile-flags --config Release`'s default `-g`.
`selfhost.yml` exports the flags without debug information, and `tools/ci/selfhost.c` refuses `-g`. Run exactly as CI
runs it (`BUSTER_DEBUG_INFO=0 ./build.sh print-compile-flags --config Release`, `qualification/flags.txt`, then
`selfhost STAGE1 sources.argv flags.argv DIR 900`), the base stage 2 on this VM reproduces the 8573C runner. The split-lock,
SSBD and glibc checks of the first version stand as measured, but there was nothing left for them to explain.

Not investigated: why the `-g` build was so much faster on the base's lexer and baked-tables (59 s and 20 s, against
303 s and 89 s without `-g`), and why VEX copies didn't change them there. `-g` is compiled by a separate tape unit
(`c_tape_g.c`), and its code evidently passes those functions' vectors through fewer legacy copies.

The fix ([buster#5118](https://github.com/buster14a/buster/issues/5118)'s pull request) VEX-encodes both 16-byte
move sites where the function's target has AVX. Both runs PASS, with 45 units, 14 smokes, 5 probes and 10 byte comparisons
(`qualification/base`, `qualification/fixed`):

| Smoke command | base | fixed | | 8573C runner (base) | 9V45 runner (base) |
| --- | ---: | ---: | ---: | ---: | ---: |
| test-baked-tables | 89.29 s | 9.41 s | 9.5x | 72.80 s | 7.82 s |
| test-lexer | 302.63 s | 43.44 s | 7.0x | 276.67 s | 34.73 s |
| test-x86-encoder | 81.34 s | 17.56 s | 4.6x | 66.46 s | 12.24 s |
| test-branch-sizing | 82.66 s | 12.29 s | 6.7x | 70.24 s | 7.86 s |
| test-dataflow | 5.05 s | 0.99 s | 5.1x | 4.27 s | 0.58 s |
| test-link | 2.42 s | 0.36 s | 6.7x | 1.99 s | 0.26 s |
| test-types | 3.02 s | 2.85 s | 1.1x | 2.17 s | 1.75 s |
| test-refinement src | 113.60 s | 22.94 s | 5.0x | 100.50 s | 15.04 s |
| test-lanes | 4.01 s | 3.60 s | 1.1x | 2.24 s | 2.30 s |
| test-ir | 0.64 s | 0.62 s | 1.0x | 0.58 s | 0.51 s |
| test-calling-convention | 1.44 s | 1.22 s | 1.2x | 1.17 s | 1.03 s |
| test-diagnostics | 4.82 s | 0.28 s | 17.2x | 4.11 s | 0.36 s |
| test-bindings | 0.58 s | 0.20 s | 2.9x | 0.54 s | 0.13 s |
| test-x86-semantics | 12.24 s | 3.18 s | 3.8x | 9.77 s | 2.67 s |
| **Stage 2 smoke** | **703.75 s** | **118.95 s** | **5.9x** | 613.5 s | 87.3 s |

The CI columns are runs 49324264206 and 49315830366, at other revisions (`ci/stage2-smoke.tsv`). The base and fixed runs
here are at buster `4e46189e`, without and with the fix, each with its own stage 1.

## CI data

`ci/stage2-smoke.tsv`: every smoke command's time in the five bootstrap runs, from each run's
`selfhost-native-SHA-ATTEMPT` artifact (`timings.tsv`, `metadata.txt`):
49315830366 (9V45), 49285051300 (8370C), 49324386732 (9V74), 49327922599 (6973P-C), 49324264206 (8573C, merge queue).
On the 6973P-C and 8573C, test-types, test-lanes, test-ir and test-calling-convention are no slower than on the 9V45. The
commands that slow down are the ones whose hot code passes vector values through the tape's copies.

## Files

- `harness/`: the microbenchmarks (C with inline asm, `clang -O2`, run pinned with `taskset -c 3`), `stage2.sh` (stage 2
  as `tools/ci/selfhost.c` builds it, with a `-march` argument), `ab.sh` (the long-command A/B) and `ssbd.c`.
- `harness-results.txt`: the microbenchmarks' output.
- `ab-long-commands.txt`: the A/B's output (exit status, seconds).
- `experimental-tape-vex-copies.diff`: the experiment, against buster `4e46189e`.
- `qualification/`: `tools/ci/selfhost.c`'s summary and `timings.tsv` for the base and fixed stage 1, and the flags
  both used.
- `stage2-binaries.sha256` (built with `-g`; see the correction): the stage 2 binaries measured (native, VEX copies, icelake-server, revision `72c4848f`).
- `local-cpuinfo.txt`: this VM's CPU.
