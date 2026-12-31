# PR #7169 (`#6783`): Refreshed 9700X placement sweeps on `6c8ecaa0`

- **PR**: https://github.com/buster14a/buster/pull/7169 (`agy/nans-6783`)
- **Base**: `6c8ecaa0a0b2cf7beaddca238058d9b3d29cd009` (tree `0031f6b79aa4d0ddbaca9b5a115f9531252d1c9d`)
- **Head**: `be7bf6d076e885741dea6159f4f5412b52326ac2` (tree `b703ed3fa42a8ea85429e54e1ac76abe4cbe4738`)
- **Host**: AMD Ryzen 7 9700X (`benchpress`, exclusive lock via `wf_bench --sweep`)
- **Toolchain**: Clang 23.1.4 (`llvm-23.1.4`), Release znver5 sweep builds (8 placements `p0..p3696`).
- See `cc/report.md`, `opt/report.md`, and `cxx/report.md` for full per-placement tables and evidence lines.

## Runtime object identity (`same-objects.txt`)

- Result: **74 same, 0 different** (`speedtest1.c` `b5eaf4bbcbb320fd8eb3f3e6c4cd5f51a64dd0cd70efe969634d1785e3419675`, `sqlite3.c`, `lua/*.c`, `radbin/radbin_main.c`, both `-O2` and `-O2 --wf-opt`).
- Build recipe & full SHA-256 identity (`clang -O3 -fno-strict-aliasing -march=x86-64-v3 -maes -I<src>/src <src>/src/buster/app/opt.c`, Clang 23.1.4, built directly from the exact sweep source checkouts; host ISA tier `v3` vs `znver5` does not alter emitted x86-64 object bytes):
  - base `6c8ecaa0a0b2cf7beaddca238058d9b3d29cd009` (tree `0031f6b79aa4d0ddbaca9b5a115f9531252d1c9d`): `d518a1fb4125b30ba393506c8b08302a602119750d32fc83d9e200e7ca085f20`
  - head `be7bf6d076e885741dea6159f4f5412b52326ac2` (tree `b703ed3fa42a8ea85429e54e1ac76abe4cbe4738`): `ff92b27720a52b4bf1784107657f8dcbb182385bff196adeb05d738a7a8d7f88`
