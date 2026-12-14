# matmul_f32's registers before the allocator (#3479)

The last of [buster#3479](https://github.com/buster14a/buster/issues/3479): `matmul_f32`'s short calls ran 1.02 to 1.05 times the scalar loop at znver5 (the record [`short-trip-loop-room-3479-2026-11-30`](../short-trip-loop-room-3479-2026-11-30)). Its vector guard runs inside its two outer loops, and the function saved six callee-saved registers where the scalar control saves four. The candidate is buster's branch `claude/affectionate-keller-a4uq3o` on main `7764f117` (`main` below).

## The causes

At its widest, the guard with the outer loops' values held 16 general values, past the 14 registers Tier 1 allocates (r11 is the selector's scratch). It saved six, spilled `a` at the entry and reloaded it every outer iteration, and spilled `i * n` in the guard. Three causes, none in the allocator:

- **Two registers for each pointer** (`tier1_select.c`). The guard computes each pointer's start with a `lea` from the pointer parameter's conversion (`inttoptr`), which the vector loop's accesses read too. #1217's rule kept the conversion for the `lea`, so it was a value of its own across the vector loop beside the parameter: `mov r12, rdi`, `mov r13, rdx`. A kept address or conversion over a conversion of a value no walk computes (a parameter, a phi, a load) no longer keeps it; the kept node's own walk takes it and reads the value's register.
- **Two registers for `i * n`** (`ir_optimize_licm.c`). `a[i * n + k]` and `c[i * n + j]` compute it in the middle loop and the inner one. Value numbering under its pressure policy keeps them apart, and LICM moves both to the outer body. LICM now merges equal values it moves to one preheader (`ir_licm_merge`). This also takes a register from the scalar control's loops.
- **The guard's order** (`ir_vectorize_loops.c`). Its bound test came first and lived to its end, and each pair's clearance came before the distance compared with it: five values of its own at once. The guard now emits each pair's starts, distance, lengths and clearance, then the bound's test: three.

The vectorized function then saves four, as main's scalar control does, and spills nothing. Its inner loop's entry moves two values where it moved six. The candidate's scalar control saves three (`objects/sha256.txt`; the kernels' code from the final compiler is the same, its objects differ only in the source path in the symbol table).

## Short calls (`results/`)

The matched-entry harness of the earlier records (`harness/`), four variants per image, each kernel's entry at the same residue modulo 64 in every variant:

- `scalar`: main's scalar control (`--tier1-passes=-vectorize`), the ratios' reference.
- `main`.
- `cand`.
- `cscalar`: the candidate's scalar control.

Objects by `--tier1 --tier1-strict -O2 -ffp-contract=off -march=TARGET -ffreestanding` (`objects/sha256.txt`); the candidate's also compile with `--verify`. Eight rounds at four residues, both targets, each image one locked run on CPU 2 of the 9700X. Every digest agreed across the variants.

`matmul_f32` over residues (`results/matmul-r1.txt`), the ratio to main's scalar control:

| n | znver5 `main` | znver5 `cand` | x86-64 `main` | x86-64 `cand` |
| --- | ---: | ---: | ---: | ---: |
| 0 | 1.03 | 1.00 | 1.03 | 1.00 |
| 1 | 1.01 | 1.00 | 1.01 | 1.00 |
| 2 | 1.02..1.05 | 0.96..1.00 | 1.01..1.04 | 0.97..0.99 |
| 3 | 0.99..1.08 | 0.94..0.98 | 1.01..1.09 | 0.96..0.98 |
| 4 | 0.94..1.17 | 0.97..1.00 | 0.86..0.96 | 0.78..0.85 |
| 8 | 0.82..1.34 | 0.99..1.01 | 0.54..0.71 | 0.50..0.70 |
| 15 | 0.74..1.44 | 0.91..1.00 | 0.43..0.65 | 0.43..0.56 |

(At znver5 the 16-lane vector loop runs from n = 16; at x86-64 the 4-lane one from n = 4.) The candidate's own scalar control reads within 0.02 of its vector function at n = 0 to 3.

`harness/versus.py` compares two variants per kernel and trip count up to 17 (`results/versus-r1.txt`): `cand` is 3% slower than `main` at every residue in no case at either target, and faster in 9 (znver5) and 6 (x86-64); `cand` is 3% slower than `cscalar` in no case. The 19-loop geometric means over scalar (`results/summary-r1.txt`) are `main`'s at every trip count, within each one's range over residues. `cscalar`, whose 24 other kernels are main's scalar code byte for byte, reads 0.97 to 1.02 of `scalar` from n = 7: the harness's own spread from code addresses.

## 8 KB (`full/`)

`full/build-full.sh` links #3762's 8 KB harness (`../short-trip-scalar-path-3479-2026-11-29/full/harness.c`, clang -O2) with the kernels' object 0, 16, 32 and 48 bytes past a 64-byte boundary, for `main`, `cand` and clang -O2 (`-ffp-contract=off -ffreestanding`, whose objects are the earlier records' byte for byte). Three rounds, each one locked run of all 24 images; every output agreed with clang's (`full/summary.txt`):

| 19 loops / clang | 0 | 16 | 32 | 48 | median over placements |
| --- | ---: | ---: | ---: | ---: | ---: |
| znver5 `main` | 1.3020 | 1.2736 | 1.2636 | 1.2879 | 1.2673 |
| znver5 `cand` | 1.2319 | 1.2719 | 1.2633 | 1.2767 | 1.2385 |
| x86-64 `main` | 1.9816 | 1.9584 | 2.0238 | 1.9717 | 1.9921 |
| x86-64 `cand` | 1.9997 | 1.9633 | 2.0286 | 2.0021 | 2.0017 |

The issue's bounds are 1.32 and 2.04. Kernels that move by more than 3% (cand / main, median over placements, and per placement):

- znver5: `saxpy_f32` 0.729 (0.714 to 0.741), `matmul_f32` 0.959, `blend_u8` 0.951 (0.891 to 1.070), `sum_u8` 0.955 (0.920 to 1.032), `copy_u8` 1.050 (1.033 to 1.156).
- x86-64: `matmul_f32` 0.924 (0.836 to 1.034), `add_i32` 0.959 (0.877 to 1.131), `copy_u8` 1.057 (0.993 to 1.161), `i32_to_f32` 1.057 (0.936 to 1.200), `saxpy_f32` 1.087 (0.973 to 1.188).

`copy_u8`'s vector loop is main's instruction for instruction; the guard before it lost its pointer copies and its spill, and the loop starts 0x52 into the function where main's starts 0x66. The 16-byte placements put main's loop 22, 38, 54 and 6 bytes into a 64-byte line and the candidate's 50, 2, 18 and 34. `full/run-shift.sh` is the control: the candidate's object with `.text` aligned to 4 and a pad of 36, 52, 4 and 20 bytes, which puts its loop at main's four places (`harness-candshift-*`), run with main's and the candidate's images in each of three locked rounds (`full/shift-summary.txt`, ps per element, median over rounds):

| | at main's 0 | 16 | 32 | 48 |
| --- | ---: | ---: | ---: | ---: |
| `main` | 3.013 | 3.060 | 3.216 | 3.020 |
| `cand`, its loop at main's places | 3.088 | 3.107 | 3.188 | 3.103 |
| `cand` at main's placements | 3.171 | 3.103 | 3.688 | 3.107 |

At main's places the candidate reads 0.99 to 1.03 of main; its 1.147 at placement 32 is its loop's place (18 bytes into a line). The rest, under 3%, is within what the other placements of identical loops show (`main`'s own 3.01 to 3.22).

## Callgrind (`callgrind/`)

#1189's inputs at baseline x86-64, built by `--tier1 --lanes 1 -fno-asynchronous-unwind-tables -march=x86-64` and run under callgrind as in the earlier records. `b0` is main, `c4` the final candidate; every speedtest1 gives its verification hash and every Lua run main's output (`totals.txt`, `b0-vs-c4.txt`):

| Workload | main | candidate |
| --- | ---: | ---: |
| speedtest1 | 2,376.16 M | 2,375.91 M (−0.011%) |
| Lua tables | 886.87 M | 886.80 M |
| Lua arithmetic, calls, strings, closures | | within 20 instructions each |

No function grows by 0.05 M; the largest change is `sqlite3IdListAppend`'s −0.10 M. 43 of speedtest1's functions and 3 of Lua's change.

Two wider versions of the conversion rule lost (`b0-vs-c1-broad-rule.txt`, `b0-vs-c3-no-leaf-exclusion.txt`):

- Every conversion under a kept address or conversion, whatever it converts: speedtest1 −1.70 M (`walChecksumBytes` −2.34 M, `sqlite3BtreeIndexMoveto` +1.04 M) and Lua's strings +0.76 M (`str_gsub` +0.92 M). A walk past a conversion of an addition computed `p + 1` again in a memory operand while its kept users held it: two registers and a spill in `str_gsub`.
- Conversions of anything but an addition or an address: speedtest1 −0.26 M, but `walFindFrame` +0.26 M and `luaV_concat` +0.12 M. A frame object's address was then held from the entry through the function, in a callee-saved register more.

## speedtest1 and Lua at znver5 (`programs/`)

`programs/build-progs.sh` builds speedtest1 (`--size 5`, testset mix1) and Lua 5.4.8's five scripts with `--tier1 --lanes 1 -fno-asynchronous-unwind-tables -march=znver5` by `main` and the final candidate, each linked by clang after a pad object 0 to 112 bytes past a 128-byte boundary: eight placements. Both speedtest1 builds give the verification hash and every Lua script main's output (checked in the cloud container). `programs/run-progs.sh`: eight rounds, each one locked run of every placement and both sides, the side first alternating; `perf stat` counts user instructions and cycles on CPU 2 (`programs/summary.txt`):

| Workload | instructions | 100 ln(`cand` / `main`) cycles: mean | range | `cand` slower at |
| --- | ---: | ---: | ---: | ---: |
| speedtest1 | 2,328.63 M to 2,328.38 M (−0.011%) | −0.42 | −1.08..+0.62 | 1 of 8 |
| Lua tables | the same | +0.04 | −3.37..+1.70 | 6 of 8 |
| Lua arithmetic | the same | −0.08 | −0.89..+1.62 | 4 of 8 |
| Lua calls | the same | +0.14 | −2.56..+4.31 | 3 of 8 |
| Lua strings | the same | −0.30 | −5.23..+5.28 | 4 of 8 |
| Lua closures | the same | +0.55 | −1.09..+3.10 | 4 of 8 |

Lua's five changed functions at znver5 (`max_expand`, `min_expand`, `match`, `luaD_reallocstack` and `luaS_resize`, one to three instructions fewer each; 45 of speedtest1's change) leave its instructions the same to 0.01 M; its means are the setup's spread, as #3799's record found with Lua's objects the same bytes on both sides.
