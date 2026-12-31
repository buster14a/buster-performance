# PR #7154 (`#7013` + `#6500`): Refreshed 9700X placement sweeps on `6c8ecaa0`

- **PR**: https://github.com/buster14a/buster/pull/7154 (`agy/jumps-7013`)
- **Base**: `6c8ecaa0a0b2cf7beaddca238058d9b3d29cd009` (tree `0031f6b79aa4d0ddbaca9b5a115f9531252d1c9d`)
- **Head**: `440b5f2aac5e09d8a000215dc29891fb37b9ae7b` (tree `90344706664cbca8a392c9a2efe5b0f66888fe27`)
- **Host**: AMD Ryzen 7 9700X (`benchpress`, exclusive lock via `wf_bench --sweep`)
- **Toolchain**: Clang 23.1.4 (`llvm-23.1.4`), Release znver5 sweep builds (8 placements `p0..p3696`).

## Summary

| driver | corpus | mean | slowest | main again | main spread | verdict |
| --- | --- | --- | --- | --- | --- | --- |
| `buster-cc` | `sqlite3` | **1.0000** | 1.0037 | 0.9993 | 1.18% | PASS (within 1%) |
| `buster-cc` | `shell` | **0.9996** | 1.0026 | 1.0051 | 1.22% | PASS (within 1%) |
| `buster-opt -O2` | `sqlite3` | **1.0004** | 1.0083 | 1.0005 | 0.35% | PASS (within 1%) |
| `buster-opt -O2` | `shell` | **1.0000** | 1.0063 | 0.9996 | 0.71% | PASS (within 1%) |
| `buster-cxx` | `headers` | **0.9997** | 1.0015 | 1.0011 | 1.11% | PASS (within 1%) |

## Runtime object identity (`same-objects.txt`)

- Result: **74 same, 0 different** (`speedtest1.c` `b5eaf4bbcbb320fd8eb3f3e6c4cd5f51a64dd0cd70efe969634d1785e3419675`, `sqlite3.c`, `lua/*.c`, `radbin/radbin_main.c`, both `-O2` and `-O2 --wf-opt`).
- Build recipe & full SHA-256 identity (`clang -O3 -fno-strict-aliasing -march=x86-64-v3 -maes -I<src>/src <src>/src/buster/app/opt.c`, Clang 23.1.4, built directly from the exact sweep source checkouts; host ISA tier `v3` vs `znver5` does not alter emitted x86-64 object bytes):
  - base `6c8ecaa0a0b2cf7beaddca238058d9b3d29cd009` (tree `0031f6b79aa4d0ddbaca9b5a115f9531252d1c9d`): `d518a1fb4125b30ba393506c8b08302a602119750d32fc83d9e200e7ca085f20`
  - head `440b5f2aac5e09d8a000215dc29891fb37b9ae7b` (tree `90344706664cbca8a392c9a2efe5b0f66888fe27`): `4f6b842a2cf55c959fee880742faa186213011b127100af6fd51f1bd93458a53`
