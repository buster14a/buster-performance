# Zen 5 rows for the unsigned dword truncations (buster#4271), 2026-12-07

[buster#4278](https://github.com/buster14a/buster/pull/4278) made Tier 0 and Tier 1 truncate a float or double to an
unsigned 32-bit integer with `vcvttss2usi` or `vcvttsd2usi` into a dword (`VCVTTSS2USI_R32_XM32`,
`VCVTTSD2USI_R32_XM64`) on targets with AVX512F, folding a single-use load in Tier 1. Those forms had no rows in
`x86_zen5_rows.c`. This record holds the one 9700X process that measured their register, memory and indexed memory
kinds, the remaining scope of [buster#4271](https://github.com/buster14a/buster/issues/4271).

## Revisions and binary

- **Base:** buster `main` at `98df3d5a33b45e00cb0b930572672d06455f597f`.
- **Measured tree:** the base with `9700x/placeholder-rows.patch` applied: the six new rows with `U` values and zero
  masks, the first step of docs/x86-zen5.md's "Adding a case" (buster commit
  `98802a7c26e6a9c0941eb939925eeebd686ac45a` on `claude/modest-pasteur-rgedwp`).
- **The binary:** built on the 9700X with `BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0 ./build.sh --config Release`
  (the host's staged toolchain; `9700x/build.log`), sha256
  `cdc9aa40e6a90c0e3743dbcf29f59ead78d42343057383bc67639500d6610918`.

`9700x/run.sh` is the script: the build and the measurement each took the host's lock (`exclusive.sh`) separately,
and the measurement was pinned to CPU 2. `exclusive.sh` listed no other busy processes for either hold. The lock's
waiting messages, which name another session's work, are left out of the logs.

## Zen 5 rows

One `measure-x86-zen5 --missing --table` process measured the six rows that had no values
(`9700x/zen5-missing-table.txt`: each case's loops, then the whole table). It printed every other row exactly as
committed: the 2,165 rows outside these six are byte-identical once each line's trailing backslash is dropped.

| Rows | Measured values | Same as |
| --- | --- | --- |
| `VCVTTSS2USI_R32_XM32`, `VCVTTSD2USI_R32_XM64` / `REGISTER` | `1920, 128, 512, U, U, 512, 544, 0x66, 0x01, 0x18` | the `R64` forms' and signed `vcvtts*2si`'s register rows |
| the same / `MEMORY` | `3072, 140, 512, U, 1152, 512, 552, 0x66, 0x11, 0x08` | the `R64` forms' memory rows |
| the same / `MEMORY_INDEX` | `3328, 148, 512, U, 1408, 512, 552, 0x66, 0x11, 0x08` | the `R64` forms' indexed rows |

So the dword truncation costs what the qword one does: a latency of 7.5 cycles from a register, 12 from memory and 13 indexed, 4.5 (5.5) of them the load's, two macro-ops at half a cycle's
throughput from a register and 140/256 (148/256) of a cycle from memory.
