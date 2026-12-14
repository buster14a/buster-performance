# Stage 2's self-host smoke on Intel Sapphire/Emerald/Granite Rapids: legacy SSE under a dirty upper state

Why `selfhost.yml`'s stage 2 (Buster built by the Clang-built Buster, default path, `--lanes 1`) runs its smoke commands
4 to 10 times slower on Azure's Emerald Rapids (8573C) and Granite Rapids (6973P-C) runners than on Zen 5 (9V45),
when the Clang-built stage 1 shows no such gap. Measured 2026-12-14 at buster `4e46189e` (and the merge-queue revision
`72c4848f` for the revision check), in a cloud session's VM: **Intel family 6 model 207 (Emerald Rapids), 4 vCPUs,
2.1 GHz, kernel 6.18**, no hardware counters (perf `cpu-clock` sampling only). Not run on the 9700X: the Zen comparison is
CI's (`ci/stage2-smoke.tsv`). Filed as [buster#5118](https://github.com/buster14a/buster/issues/5118).

## Cause 1, generated code: legacy SSE while ymm/zmm0-15's upper halves are dirty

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

### What VEX-encoding the two sites recovers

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

## Cause 2, environment: lexer, baked-tables and diagnostics on Azure's Intel runners (open)

The same revision as merge-queue run 49324264206 (`72c4848f`), built here: `test-lexer` takes 70.1 s and
`test-baked-tables` 20.8 s, against 276.7 s and 72.8 s on that run's 8573C, which is the same model (Emerald Rapids). Yet
`test-link` agrees (2.42 s here, 1.99 s there). `test-diagnostics` takes 0.36 s here and on the 9V45, but 4.1 s on
the 8573C and 3.6 s on the 6973P-C. VEX copies don't change lexer or baked-tables here. Their profiles hold no legacy SSE:
lexer is `tokenize_chunks` (53%), dominated by `vmovdqu64` reloads, and baked-tables is `x86_decode_lanes` and
`x86_decode_lengths` (72%), behind 64-byte reloads of vectors built by 16 or 64 single-byte stores, which are
store-forwarding failures. On this CPU those cost only 6 ns over the stores (`harness/forwarding.c`,
`harness/byte_built_vectors.c`), so they don't explain a 4x gap.

Ruled out here:

- **Split-lock or bus-lock traps:** no locked instruction in any function sampled in lexer or baked-tables. This VM
  doesn't expose `split_lock_detect` anyway.
- **SSBD:** `harness/ssbd.c` (prctl `PR_SPEC_STORE_BYPASS` disable, then exec) changes nothing. test-link went from 2.17
  to 2.38 s and baked-tables from 20.7 to 21.2 s.
- **glibc's SSE2 string variants under a dirty state:** `GLIBC_TUNABLES=glibc.cpu.hwcaps=-AVX2,-AVX512F,-AVX512VL,-AVX512BW,-AVX,-ERMS,-FSRM`
  changes nothing. libc is 0.2-1.7% of the samples.
- **The revision:** see above.

What differs from CI is the host. Here it is kernel 6.18 under this VM's hypervisor. The CI runners use the
`7.0.0-1020-azure` kernel, under Hyper-V. The next step is `perf record` on stage 2's test-lexer on a drawn Azure Intel
runner.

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
- `stage2-binaries.sha256`: the stage 2 binaries measured (native, VEX copies, icelake-server, revision `72c4848f`).
- `local-cpuinfo.txt`: this VM's CPU.
