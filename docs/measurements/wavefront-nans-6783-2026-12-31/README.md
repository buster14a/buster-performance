# PR #7169 (`#6783`): Refreshed 9700X placement sweeps and runtime object comparison

- **PR**: https://github.com/buster14a/buster/pull/7169 (`agy/nans-6783`)
- **Base**: `8525940699526326696df5d6b7d620a9ca5e2d2c` (tree `ad07b1dd2593846c94f51604fbe8ab9c9b94e23b`)
- **Head**: `a55ed8053bc5a5961b445a7ad58060e18ef7bea2` (tree `6f5848f3c43517b5691291076562b56bbacdbfef`)
- **Host**: AMD Ryzen 7 9700X (`benchpress`, exclusive lock via `wf_bench --sweep`)
- **Toolchain**: Clang 23.1.4 (`llvm-23.1.4`), Release znver5 sweep builds (8 placements `p0..p3696`).

## Summary

| driver | corpus | mean | slowest | main again | main spread | verdict |
| --- | --- | --- | --- | --- | --- | --- |
| `buster-cc` | `sqlite3` | **0.9978** | 1.0013 | 1.0008 | 0.84% | PASS (within 1%) |
| `buster-cc` | `shell` | **0.9998** | 1.0040 | 1.0033 | 0.94% | PASS (within 1%) |
| `buster-opt -O2` | `sqlite3` | **1.0009** | 1.0069 | 1.0004 | 0.52% | PASS (within 1%) |
| `buster-opt -O2` | `shell` | **0.9992** | 1.0063 | 1.0010 | 0.76% | PASS (within 1%) |
| `buster-cxx` | `headers` | **1.0013** | 1.0046 | 1.0005 | 0.53% | PASS (within 1%) |

## Runtime object identity (`same-objects.txt`)

- Result: **74 same, 0 different** (`speedtest1.c` `b5eaf4bbcbb320fd8eb3f3e6c4cd5f51a64dd0cd70efe969634d1785e3419675`, `sqlite3.c`, `lua/*.c`, `radbin/radbin_main.c`, both `-O2` and `-O2 --wf-opt`).
- Build recipe & full SHA-256 identity: this VM lacks AVX-512, so `same-objects.txt` was run locally with `samerun.sh` using `clang -O3 -fno-strict-aliasing -march=x86-64-v3 -maes -I<src>/src <src>/src/buster/app/opt.c` (Clang 23.1.4) built directly from the exact sweep source checkouts:
  - base `8525940699526326696df5d6b7d620a9ca5e2d2c` (tree `ad07b1dd2593846c94f51604fbe8ab9c9b94e23b`): `3fe4d3aee427060a74ddc9b7d2b5af79efee195d8d43e5f913c81684dfa2e51a`
  - head `a55ed8053bc5a5961b445a7ad58060e18ef7bea2` (tree `6f5848f3c43517b5691291076562b56bbacdbfef`): `24b2f448b0792f3461843dfe699bf95bc2feef9729fcdf6b69eb6dca8f4e89f2`
- Host ISA tier (`v3` vs `znver5`) does not change emitted x86-64 object bytes.
