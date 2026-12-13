# Assembler fixup fields: memset, masked store, two stores (buster#4820), 2026-12-13

[buster#4820](https://github.com/buster14a/buster/issues/4820) asked to replace the per-fixup `memset` of a
1-8 byte field with exact-width stores, in `link_add_code_fixups` (link.c) and per data fragment in the assembler.
The link.c half was already done on main: 088fc8710 (#3393, 2026-11-23) clears the field with one masked store,
after the revision the issue was read on (0d79975f, 2026-11-01). Two `memset`s remained, both in assembler.c and
both inlined into `asm_assemble`: `asm_data_value`'s data field and `asm_instruction_fixups`'s instruction field,
each 4 or 8 bytes at that point.

## Result

Four Release compilers built on the 9700X (benchpress, kernel 6.18.50-2-lts) with CI's toolchain (clang 23.1.4),
from buster main 1ef268151 and three versions of the change:

| build | the field cleared by |
|---|---|
| base | `memset(bytes, 0, width)`, a call into libc (main) |
| masked | link.c's masked store, inline: `_mm_mask_storeu_epi8` under `_bzhi_u32(0xffff, width)` ([masked.patch](scripts/masked.patch)) |
| v2 | two 4-byte zero stores, at the field and 4 bytes before its end, inline ([v2.patch](scripts/v2.patch), on masked) |
| v3 | the same two stores in a `noinline` helper, `asm_clear_field` (v2 with `__attribute__((noinline))`) |

`compiler assemble` of sqlite3.c 3.53.2 compiled by `gcc -O2 -S` (GCC 16.2.1; 5,465,296 bytes, 216,703
instructions, 11,119 relocations in the object), 11 interleaved rounds on CPU 2 under one lock hold
([measure2.sh](scripts/measure2.sh), raw: [variants-perf.txt](raw/variants-perf.txt)). Medians:

| build | instructions:u | vs base | cycles:u | vs base | task-clock | vs base |
|---|---:|---:|---:|---:|---:|---:|
| base | 931,114,908 | | 399.02 M | | 80.64 ms | |
| masked | 931,418,830 | +303,922 | 399.42 M | 1.0010 | 80.63 ms | 0.9999 |
| v2 | 931,393,669 | +278,761 | 398.97 M | 0.9999 | 80.57 ms | 0.9991 |
| v3 | 931,017,136 | −97,772 | 398.60 M | 0.9989 | 80.57 ms | 0.9991 |

Every build wrote base's object byte for byte. Instructions repeat to within 1 K a build, except one run of 42.5 K
more in base, v2 and v3 (their first round). Cycles and time are within noise for all four; the difference the issue predicted
is about 0.01% of this workload. `test-assembler --cross-check` (GNU as 2.47) passed on base, masked and v3:
2,003,865 checks, 0 failures ([cross-check-tails.txt](raw/cross-check-tails.txt)).

The first pair, base and masked alone ([first-pair-perf.txt](raw/first-pair-perf.txt)), read the same +303,911
instructions; `benchmark-assembler` on the default workload and on the sqlite3.c input
([benchmark-assembler.txt](raw/benchmark-assembler.txt)) showed encode/link, the phase of both sites, at 9.19 and
9.20 ms for base against 9.18 and 9.02 ms for masked, and totals within 0.7%.

## Why inline stores retire more instructions

Removing the call changes `asm_assemble`'s register allocation; nothing else in the unit changes. Compiled with
clang 23.1.8 (the container's) at `-O3 -march=znver5`, the function has these instructions and spill or reload
lines ([perline.py](scripts/perline.py) attributes them by line):

| build | instructions | spills and reloads | `call memset` in the unit |
|---|---:|---:|---:|
| base | 11,068 | 898 | 180 |
| masked | 11,110 | 917 | 178 |
| v2 | 11,105 | 917 | 178 |
| v3 | 11,081 | 901 | 178 |

v2 has the same allocation as masked, so the mask register and vector were not the cost. Most changed lines are
cold (`asm_fail`), but the loop that gathers up to 256 instructions into an encoder batch reloads a value from the
stack once an instruction in masked and v2 (`movq 80(%rsp), %r12` after each record copy:
[inline-stores-gather-loop.txt](listings/inline-stores-gather-loop.txt) against
[main-gather-loop.txt](listings/main-gather-loop.txt)), about 217 K instructions on this input. With the helper kept
out of line the loop is base's ([out-of-line-gather-loop.txt](listings/out-of-line-gather-loop.txt)), and each
fixup's call runs three instructions and a return instead of libc's `memset` dispatch: 8.8 fewer instructions a
relocation here.

## Reproducing

[build.sh](scripts/build.sh) builds base and the masked tree (each a `git archive` of 1ef268151, the second with
masked.patch) and writes the input: `gcc -O2 -S -o sqlite3-gcc-O2.s sqlite3.c`. [after.sh](scripts/after.sh) runs
each tree's cross-check and [measure.sh](scripts/measure.sh); [variants.sh](scripts/variants.sh) rebuilds the
second tree incrementally as v2 and v3 and runs [measure2.sh](scripts/measure2.sh) and v3's cross-check. Every
build, test and measurement took the 9700X's lock separately, except each measure script's runs, which took one
hold of under a minute. SHA-256 of the four compilers, the input and sqlite3.c: [inputs.txt](raw/inputs.txt).
