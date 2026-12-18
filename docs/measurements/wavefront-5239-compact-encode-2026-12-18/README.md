# Wavefront #5239: Compact AVX-512 x86-64 Encodings in `wf_encode_flush`

Measurement and verification record for [buster14a/buster#5239](https://github.com/buster14a/buster/issues/5239) (Part of [#4961](https://github.com/buster14a/buster/issues/4961)).

## Scope & Implementation Summary (V4)

Branch-free 16-wide AVX-512 compact encoding in `src/buster/compiler/c_wavefront_encode.c` (`wf_encode_flush` and `wf_encode_flush_sib_cold`) driven by a 64-byte static `wf_enc_flags` LUT (`enum WfEncFlag`, single 1-cycle `VPERMB` lookup per 16 mops):

1. **`disp0` (`Mod=00`) and `disp8` (`Mod=01`, `[-128, 127]`)** on `MEM_DS`, `0F_DS`, and `STORE_DISP16` (excluding RIP-relative ops, `CTRL` JCC, and `ADD_MI8`). Mandatory x86-64 rules preserved: `base & 7 == 5` (`rbp`/`r13`) uses `Mod=01 + disp8=0` instead of `Mod=00`, and `base & 7 == 4` (`rsp`/`r12`) routes through `wf_encode_flush_sib_cold` with mandatory SIB `0x24`.
2. **`imm8` sign-extended ALU/CMP (`0x81 -> 0x83`) and IMUL (`0x69 -> 0x6B`)**: flushed-prologue `sub rsp, initial_stack` (`>= 256`) stays `0x81` (`imm32`) so direct prologue patching stays invariant.
3. **`MOV_RI32(0) -> xor r32, r32` (`0x31`, `W=0`)**: 2 B (`eax..edi`) or 3 B (`r8d..r15d`). Audited across all Wavefront lowering and cold emitters that EFLAGS is never live across `WF_MOP_MOV_RI32`.
4. **Bare REX `0x40` omission** via `VPCOMPRESSB` mask bit-0 clearing (`_mm_mask_subs_epu8` on `mask16` and `len_b16`), guarded by a single `reg_b16`-aligned `vptestmb` preserving `0x40` on `PUSH_R`/`POP_R` (flushed-prologue `patch_off`), `WF_FMT_RARE`, `RAW`, `NOP`/`LABEL`, and `spl`/`bpl`/`sil`/`dil` byte-register accesses (`STORE_DISP8` dst 4..7, `MOVZX8`/`MOVSX8_RR` src 4..7).
5. **Variable-length relocation offset sync**: `inc_b16 - 4` in the fast path and `insn_off + emit_len - 4` in `wf_encode_flush_sib_cold`.

### Zen 5 Ablation (`V3` vs `V4` vs `V5`)

Two sub-encodings tested in `V3` (`MOV_RI32` non-zero `B8+r` and `CMP_RI 0 -> TEST`) saved an extra 0.91% total `.text` (`-16.88%` vs `-15.97%`), but caused LLVM to spill 10 mask registers (`k_spills`: 2 -> 12) and widen `km_mov_b8`, inflating `ENCODE` cycles (`raddbg` 4.51M -> 6.62M, `sqlite3` 1.56M -> 2.22M). Dropping them and unifying per-opcode predicates in `wf_enc_flags[64]` (`V4`) restored baseline spill counts (`k_spills=2`, `zmm_rsp=13`), kept `.text.wf_hot_enc` inside a single 4 KiB page (`0x0db3`, 3,507 B), and cut `ENCODE` overhead in half. `V5` (replacing `reg_b16` XMM checks with ZMM `vptestmd`/`vpcmpeqd`) regressed `zmm_rsp` (`13 -> 14`) and slowed `ENCODE` (`raddbg` `+0.31M` cycles). **V4 was selected.**

| Variant | `wf_encode_flush` asm lines | `kmovw (%rsp)` spills | `zmm (%rsp)` refs | Code span (B) | Notes |
| --- | ---: | ---: | ---: | ---: | --- |
| `base` (`39565da`) | 672 | 2 | 13 | 3,232 (`0x0ca0`) | Fixed-length encoding |
| `V3` | 797 | 12 | 14 | 3,874 (`0x0f22`) | Included `B8+r` + `CMP 0 -> TEST`; heavy mask spills |
| `V4` (**shipped**) | 726 | 2 | 13 | 3,507 (`0x0db3`) | `wf_enc_flags` VPERMB LUT; baseline spills, single 4 KiB page |
| `V5` | 774 | 2 | 14 | 3,744 (`0x0ea0`) | ZMM-only REX check; extra ZMM spill, slower ENCODE |

## 1. 7-Corpus `.text` and `.o` Size Comparison (`base 39565da` vs `head V4`)

Raw receipt: `raw/sizes/text_sizes_7corpora.txt`.

| Corpus | Base `.text` (B) | Head `.text` (B) | `.text` Delta (B) | `.text` Delta (%) | Base `.o` (B) | Head `.o` (B) | `.o` Delta (%) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `sqlite3` | 1,462,515 | 1,114,431 | -348,084 | **-23.80%** | 1,800,256 | 1,452,160 | -19.34% |
| `shell` | 413,242 | 322,373 | -90,869 | **-21.99%** | 664,760 | 573,896 | -13.67% |
| `lua33` | 377,777 | 294,408 | -83,369 | **-22.07%** | 612,728 | 529,352 | -13.61% |
| `musl1336` | 1,133,615 | 936,661 | -196,954 | **-17.37%** | 3,404,504 | 3,207,368 | -5.79% |
| `radbin` | 1,016,573 | 881,751 | -134,822 | **-13.26%** | 1,205,400 | 1,070,584 | -11.18% |
| `lnk` | 1,617,448 | 1,379,515 | -237,933 | **-14.71%** | 1,859,256 | 1,621,320 | -12.80% |
| `raddbg` | 4,979,199 | 4,314,210 | -664,989 | **-13.36%** | 8,283,664 | 7,618,688 | -8.03% |
| **TOTAL (7 corpora)** | **11,000,369** | **9,243,349** | **-1,757,020** | **-15.97%** | **17,830,568** | **16,073,368** | **-9.85%** |

## 2. 3-Placement Paired Cold Compile A/B (`WF_PAD_BYTES={0,1040,2096}`)

Ryzen 7 9700X (`benchpress`), CPU 2 pinned, SMT sibling CPU 10 offline, 15 paired rounds after warm-up round 0 (2 consecutive runs per arm, after-itself medians), `exclusive.sh` per run. Raw receipts: `raw/ab/raw/*.{log,raw}` and symbol placements `raw/ab/nm/*.nm` (`wf_encode_flush` pinned at `0x4a8000` in all 6 builds).

| Corpus | `p0` base -> head (after-self) | `p1040` base -> head (after-self) | `p2096` base -> head (after-self) | 3-pad Median Ratio |
| --- | --- | --- | --- | ---: |
| `sqlite3` | 8.526 -> 8.563 ms (+0.43%) | 8.511 -> 8.538 ms (+0.32%) | 8.502 -> 8.548 ms (+0.54%) | **1.0043 (+0.43%)** |
| `shell` | 3.163 -> 3.176 ms (+0.41%) | 3.165 -> 3.177 ms (+0.36%) | 3.160 -> 3.179 ms (+0.60%) | **1.0041 (+0.41%)** |
| `lua33` | 7.844 -> 7.856 ms (+0.15%) | 7.891 -> 7.866 ms (-0.31%) | 7.816 -> 7.857 ms (+0.53%) | **1.0015 (+0.15%)** |
| `musl1336` | 25.417 -> 25.348 ms (-0.27%) | 25.540 -> 25.293 ms (-0.97%) | 25.347 -> 25.544 ms (+0.78%) | **0.9973 (-0.27%)** |
| `radbin` | 8.978 -> 8.968 ms (-0.11%) | 8.951 -> 8.983 ms (+0.36%) | 8.947 -> 8.974 ms (+0.30%) | **1.0030 (+0.30%)** |
| `lnk` | 11.555 -> 11.522 ms (-0.28%) | 11.480 -> 11.522 ms (+0.37%) | 11.482 -> 11.517 ms (+0.31%) | **1.0031 (+0.31%)** |
| `raddbg` | 33.642 -> 33.655 ms (+0.04%) | 33.572 -> 33.719 ms (+0.44%) | 33.625 -> 33.721 ms (+0.29%) | **1.0029 (+0.29%)** |
| **7-corpus geomean** | | | | **1.0023 (+0.23%)** |

## 3. Stage Profile (`--perf-stages 5`, `min_running = 100.00%`)

Raw receipts: `raw/ab/stages/*_{base,head}.txt`.

| Corpus | Uninstr. Ref (ms) | Total Cycles (M) | `ENCODE` Cycles (M) | `ENCODE` Insns (M) | `ELF_WRITE` Cycles (M) |
| --- | --- | --- | --- | --- | --- |
| `sqlite3` | 8.194 -> 8.127 | 43.442 -> 43.576 (+0.31%) | 1.572 -> 1.843 (+0.271M) | 5.217 -> 5.876 | 0.297 -> 0.295 |
| `shell` | 2.799 -> 2.736 | 14.558 -> 14.662 (+0.71%) | 0.488 -> 0.559 (+0.071M) | 1.553 -> 1.726 | 0.185 -> 0.187 |
| `radbin` | 7.572 -> 7.529 | 41.184 -> 41.361 (+0.43%) | 0.840 -> 1.031 (+0.191M) | 3.122 -> 3.524 | 0.142 -> 0.143 |
| `lnk` | 9.935 -> 9.909 | 53.808 -> 54.125 (+0.59%) | 1.432 -> 1.736 (+0.304M) | 5.135 -> 5.808 | 0.237 -> 0.238 |
| `raddbg` | 27.961 -> 28.068 | 150.490 -> 151.295 (+0.53%) | 4.516 -> 5.458 (+0.942M) | 15.837 -> 17.733 | 1.644 -> 1.576 (-0.068M) |

## 4. Paired Runtime Benchmarks & Frontend PMU (CPU 2, 11 rounds after warm-up)

Both linked binaries (`base` vs `head`) produced byte-identical stdout (`raw/runtime/parity.txt`: `RUNTIME_OUTPUT_PARITY_PASS`). Raw receipts: `raw/runtime/*.{log,raw,perf.json}`.

| Benchmark | Linked `.text` (B) | Wall base -> head (after-self) | After-other | Cycles (`:u`) | Insns (`:u`) | `L1-icache-load-misses:u` | Zen 5 Op-Cache Miss (`r20000048f:u`) |
| --- | --- | --- | ---: | --- | --- | --- | --- |
| `sqlite3` `speedtest1 --size 15 --memdb` | 1,554,977 -> 1,188,836 (-23.55%) | 392.236 -> 382.884 ms (**-2.38%**) | -2.11% | 2.142B -> 2.106B (**-1.71%**) | 8.377B -> 8.377B (+0.00%) | 23.35M -> 26.55M (+13.68%) | 319.43M -> 275.13M (**-13.87%**) |
| `Lua 5.4.8` 5-script suite ×200 | 378,279 -> 294,906 (-22.04%) | 214.335 -> 221.825 ms (+3.49%) | +3.44% | 1.168B -> 1.210B (+3.64%) | 6.572B -> 6.571B (-0.01%) | 1.874M -> 1.742M (**-7.01%**) | 97.86M -> 107.75M (+10.11%) |

Per-script Lua 5.4.8 ×200 breakdown (after-self medians):
- `strings`: 9.283 -> 8.957 ms (**-3.52%**)
- `closures`: 5.025 -> 5.008 ms (**-0.34%**)
- `tables`: 53.333 -> 53.275 ms (**-0.11%**)
- `calls`: 78.277 -> 79.261 ms (+1.26%)
- `arithmetic`: 68.176 -> 74.977 ms (+9.98%, hot `luaV_execute` loop alignment shift)

## 5. Correctness & Gate Receipts

- **Full 9/9 `wf_gates` on base `39565da` + V4 (`raw/gates/final_gates_base39565da.log`)**: ALL 9/9 PASS (`build`, `self` incl. `compact_encode` + 65 tile targets 16..80, `tile`, `ctest` 220/220, `sqlite`, `lua` 33×3×5, `musl` 1336/1336, `rad` 5/5+8/8, `san` ASan+UBSan+`BUSTER_WF_CHECK_LABELS=1`).
- **Post-rebase verification on `9b43b6b` (`raw/gates/rebased_gates_9b43b6b.log`, `raw/gates/rebased_san_9b43b6b.log`)**: `build` PASS, `self` PASS (including `compact_encode`, `brace_depth`, `pragma_pack_body`, and 65 tile targets 16..80). Note: both `tile` and `san` on `9b43b6b` hit pre-existing upstream `#5432` regression (`d25cfc833` in `c_wavefront_lower.c`: `fatal error: wavefront compile failed (../src/raddbg/raddbg_main.c): braces nested 255 or more levels deep`, also reported on stock `d25cfc833` in PR #5435, unrelated to `#5239`).
- **Compiler & linker checks**: `./build.sh --config Release`, `test-call-graph` (38/38), `check-call-graph` (0 cycles, 14 allowed, 0 split vars), `single_return` (0 failures), `style` (0 failures), `nm -u wf_cc.o` (exact 15 gated glibc symbols).
- **`objdump -d` decode audit (`raw/disasm/v4_disasm_verify.txt`)**: 0 `(bad)` instructions across all 7 corpora (`sqlite3` 264,340 insns, `shell` 74,013 insns, `radbin` 170,976 insns, `lnk` 279,983 insns, `raddbg` 821,821 insns, `lua33`, `musl1336`).
- **External linker parity**: `ld.lld` and `ld.bfd` (`-no-pie`) link-and-run PASS on `sqlite3_shell` and `Lua 33`.
