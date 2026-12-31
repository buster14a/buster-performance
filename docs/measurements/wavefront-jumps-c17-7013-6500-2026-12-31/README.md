# PR #7154 (`#7013` + `#6500`): Refreshed 9700X placement sweeps and runtime object comparison

- **PR**: https://github.com/buster14a/buster/pull/7154 (`agy/jumps-7013`)
- **Base**: `8525940699526326696df5d6b7d620a9ca5e2d2c` (tree `ad07b1dd2593846c94f51604fbe8ab9c9b94e23b`)
- **Head**: `6119989fc454129e33d9782ee12c39d664826943` (tree `fb78cf97c14e051d5ef49984bb1d7d131d5d1544`)
- **Host**: AMD Ryzen 7 9700X (`benchpress`, exclusive lock via `wf_bench --sweep`)
- **Toolchain**: Clang 23.1.4 (`llvm-23.1.4`), Release znver5 sweep builds (8 placements `p0..p3696`).

## Summary

| driver | corpus | mean | slowest | main again | main spread | verdict |
| --- | --- | --- | --- | --- | --- | --- |
| `buster-cc` | `sqlite3` | **1.0007** | 1.0074 | 0.9996 | 0.54% | PASS (within 1%) |
| `buster-cc` | `shell` | **1.0003** | 1.0021 | 1.0042 | 1.05% | PASS (within 1%) |
| `buster-opt -O2` | `sqlite3` | **1.0008** | 1.0040 | 0.9999 | 0.67% | PASS (within 1%) |
| `buster-opt -O2` | `shell` | **0.9992** | 1.0016 | 1.0017 | 2.15% | PASS (within 1%) |
| `buster-cxx` | `headers` | **1.0003** | 1.0052 | 1.0016 | 2.44% | PASS (within 1%) |

## Runtime object identity (`same-objects.txt`)

- Result: **74 same, 0 different** (`speedtest1.c` `b5eaf4bbcbb320fd8eb3f3e6c4cd5f51a64dd0cd70efe969634d1785e3419675`, `sqlite3.c`, `lua/*.c`, `radbin/radbin_main.c`, both `-O2` and `-O2 --wf-opt`).
- Build recipe & full SHA-256 identity: this VM lacks AVX-512, so `same-objects.txt` was run locally with `samerun.sh` using `clang -O3 -fno-strict-aliasing -march=x86-64-v3 -maes -I<src>/src <src>/src/buster/app/opt.c` (Clang 23.1.4) built directly from the exact sweep source checkouts:
  - base `8525940699526326696df5d6b7d620a9ca5e2d2c` (tree `ad07b1dd2593846c94f51604fbe8ab9c9b94e23b`): `3fe4d3aee427060a74ddc9b7d2b5af79efee195d8d43e5f913c81684dfa2e51a`
  - head `6119989fc454129e33d9782ee12c39d664826943` (tree `fb78cf97c14e051d5ef49984bb1d7d131d5d1544`): `afe085c92f4557d9189620a48d50d590ddf5ba48321dee4ddf1826150dcc619c`
- Host ISA tier (`v3` vs `znver5`) does not change emitted x86-64 object bytes.
