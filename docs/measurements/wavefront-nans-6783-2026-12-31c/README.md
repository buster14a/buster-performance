# PR #7169 (`#6783`): 9700X placement sweeps on `00bf3038`

- **PR**: https://github.com/buster14a/buster/pull/7169 (`agy/nans-6783`)
- **Base**: `00bf30388af6023b859c7a0a6eb4bf7314fd1502` (tree `abf704c462eaa2d05fed518592bdcd546057c311`)
- **Head**: `1d13040b816c6348b84803c6da7ae7e4459ecb25` (tree `608e8177db1315cd60e11bc15963c94dd1424b3f`)
- **Host**: AMD Ryzen 7 9700X (`benchpress`, exclusive lock via `wf_bench --sweep`)
- **Toolchain**: Clang 23.1.4 (`llvm-23.1.4`), Release znver5 sweep builds (8 placements `p0..p3696`).

## Runtime object identity (`same-objects.txt`)

- Result: **74 same, 0 different** (`speedtest1.c` `b5eaf4bbcbb320fd8eb3f3e6c4cd5f51a64dd0cd70efe969634d1785e3419675`, `sqlite3.c`, `lua/*.c`, `radbin/radbin_main.c`, both `-O2` and `-O2 --wf-opt`).
- Build recipe & full SHA-256 identity (`clang -O3 -fno-strict-aliasing -march=x86-64-v3 -maes -I<src>/src <src>/src/buster/app/opt.c`, Clang 23.1.4, directly from the exact sweep source checkouts; host ISA tier `v3` vs `znver5` does not alter emitted x86-64 object bytes):
  - base `00bf30388af6023b859c7a0a6eb4bf7314fd1502` (tree `abf704c462eaa2d05fed518592bdcd546057c311`): `7f3dd24ea251c32747b499839daa9518484cdfa511c00fb9ca20d06d12d7f07e`
  - head `1d13040b816c6348b84803c6da7ae7e4459ecb25` (tree `608e8177db1315cd60e11bc15963c94dd1424b3f`): `bd85d22e9ef810cc14e71ddadb2b439393dcbaec037556b435b10a706d22f620`
