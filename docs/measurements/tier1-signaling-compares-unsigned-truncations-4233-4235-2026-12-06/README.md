# Tier 1: signaling comparisons and unsigned qword truncations' Zen 5 rows (buster#4233, buster#4235), 2026-12-06

This is the evidence for two fixes, [buster#4233](https://github.com/buster14a/buster/issues/4233) and
[buster#4235](https://github.com/buster14a/buster/issues/4235). Both came in one pull request on
`claude/cool-gates-84xla6`, with #4231, #4232 and #4234:

- **#4233:** Tier 1 now compares C's `<`, `<=`, `>` and `>=` with the signaling `comiss`, `comisd` or `fcomip`, and
  `==` and `!=` with the quiet `ucomis` or `fucomip`, as before.
- **#4235:** on targets with AVX512F, Tier 1 truncates a float or double to an unsigned 64-bit integer with
  `vcvttss2usi` or `vcvttsd2usi`. It folds a single-use load into the instruction's memory form.

Between them the two fixes add 15 rows to `x86_zen5_rows.c`. This record holds the one 9700X process that measured
those rows.

## Revisions and binaries

- **Base:** buster `main` at `591953a4e7c971b61e87f0a930bd972dced2db94`.
- **Measured tree:** `f4bc9e177a79be2e37cbd483d3bb081b75580156`. It is the branch's five fixes, with the 15 new rows
  still `U` and their masks zero, the first step of docs/x86-zen5.md's "Adding a case". The commit was squashed away
  later.
- **Head:** `d3c4a8d17aca05eed4fa0065806a9ee158e31677`, tree `2b735e86e207e129c8a9fc896e0d07566e09e109`. It is the
  measured tree with the printed rows committed, the tests switched back to their complete-row checks, and the docs.
- **The binary:** built with `BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0 ./build.sh --config Release` in a cloud
  container (CI's staged LLVM 23.1.4).
  - That container's Xeon can't run a `znver5` build: its bake step stops with SIGILL. So `compiler.link` was shipped
    compressed with zstd, its sha256 checked at both ends, and baked on the 9700X with `compiler.link bake-tables
    compiler` inside the measurement's own hold.
  - `9700x/zen5-run.log` has both files' sha256.

The run was pinned to CPU 2 under the host's lock (`exclusive.sh`), all in one hold. The log keeps only the lines the
script prints. The lock's waiting messages, which name other sessions' work, are left out.

## Zen 5 rows (`9700x/zen5-rows.sh`)

One `measure-x86-zen5 --missing --table` process measured the 15 rows that had no values (`zen5-missing-table.txt`).
It printed every other row of the table exactly as committed: the 2,150 rows outside these 15 are byte-identical
once each line's trailing backslash is dropped.

| Rows | Measured values | Same as |
| --- | --- | --- |
| `COMISS_X_XM32`, `COMISD_X_XM64`, `REGISTER` | `U, 128, 512, 1664, U, 512, 544, 0x66, 0x08, 0x11` | `UCOMISS`/`UCOMISD` and `VUCOMISS`/`VUCOMISD` `REGISTER` |
| `COMISS_X_XM32`, `COMISD_X_XM64`, `MEMORY` | `U, 132, 512, 1664, 1152, 512, 552, 0x66, 0x18, 0x01` | `UCOMISS`/`UCOMISD` `MEMORY` |
| `VCOMISS_X_XM32`, `VCOMISD_X_XM64`, `REGISTER` | `U, 128, 512, 1664, U, 512, 544, 0x66, 0x08, 0x11` | `VUCOMISS`/`VUCOMISD` `REGISTER` |
| `VCOMISS_X_XM32`, `VCOMISD_X_XM64`, `MEMORY` | `U, 132, 512, 1664, 1152, 512, 552, 0x66, 0x18, 0x01` | the legacy `UCOMIS*` `MEMORY` rows; `VUCOMIS*` `MEMORY` has throughput 140 |
| `FCOMIP_ST0_ST`, `REGISTER` | `U, 256, 512, U, U, 512, 768, 0x40, 0x26, 0x19` | `FUCOMIP_ST0_ST` |
| `VCVTTSS2USI_R64_XM32`, `VCVTTSD2USI_R64_XM64`, `REGISTER` | `1920, 128, 512, U, U, 512, 544, 0x66, 0x01, 0x18` | `VCVTTSS2SI`/`VCVTTSD2SI` `REGISTER` |
| `VCVTTSS2USI_R64_XM32`, `VCVTTSD2USI_R64_XM64`, `MEMORY` | `3072, 140, 512, U, 1152, 512, 552, 0x66, 0x11, 0x08` | `VCVTTSS2SI_R64`/`VCVTTSD2SI_R64` `MEMORY` |
| `VCVTTSS2USI_R64_XM32`, `VCVTTSD2USI_R64_XM64`, `MEMORY_INDEX` | `3328, 148, 512, U, 1408, 512, 552, 0x66, 0x11, 0x08` | new (the signed truncations have no indexed rows) |

#4233 asked whether the signaling comparisons cost what the quiet ones do. On Zen 5 they do. Each signaling row
matches its quiet twin. The one difference is that the VEX forms' memory kinds have the legacy memory rows'
throughput, 132/256 of a cycle, where the `vucomis*` memory rows have 140/256.

The unsigned truncations cost what the signed ones do:

- 7.5 cycles from a register, 12 from memory and 13 indexed;
- 4.5 (5.5 indexed) of those cycles are the load's;
- two macro-ops each.

The 2,165 rows share 222 IDs. Of the new rows, only the indexed truncation's values had no row before.

No run-time or compile-time timing was taken:

- These rows feed only the post-allocation scheduler's weights and the tests' complete-row checks.
- #4233 swaps one compare for another of the same cost.
- #4235's code is the 7-byte form clang emits, in place of a 61-byte sequence.
