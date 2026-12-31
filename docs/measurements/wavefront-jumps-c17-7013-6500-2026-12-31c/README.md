# PR #7154 (`#7013` + `#6500`): 9700X placement sweeps on `00bf3038`

- **PR**: https://github.com/buster14a/buster/pull/7154 (`agy/jumps-7013`)
- **Base**: `00bf30388af6023b859c7a0a6eb4bf7314fd1502` (tree `abf704c462eaa2d05fed518592bdcd546057c311`)
- **Head**: `d8f03ad76bea01ff4bc68838585f2d6317fc13a1` (tree `1b42b108df3ee5df8747648ad4e2e635757e85ec`)
- **Host**: AMD Ryzen 7 9700X (`benchpress`, exclusive lock via `wf_bench --sweep`)
- **Toolchain**: Clang 23.1.4 (`llvm-23.1.4`), Release znver5 sweep builds (8 placements `p0..p3696`).

## Runtime object identity (`same-objects.txt`)

- Result: **74 same, 0 different** (`speedtest1.c` `b5eaf4bbcbb320fd8eb3f3e6c4cd5f51a64dd0cd70efe969634d1785e3419675`, `sqlite3.c`, `lua/*.c`, `radbin/radbin_main.c`, both `-O2` and `-O2 --wf-opt`).
- Build recipe & full SHA-256 identity (`clang -O3 -fno-strict-aliasing -march=x86-64-v3 -maes -I<src>/src <src>/src/buster/app/opt.c`, Clang 23.1.4, directly from the exact sweep source checkouts; host ISA tier `v3` vs `znver5` does not alter emitted x86-64 object bytes):
  - base `00bf30388af6023b859c7a0a6eb4bf7314fd1502` (tree `abf704c462eaa2d05fed518592bdcd546057c311`): `7f3dd24ea251c32747b499839daa9518484cdfa511c00fb9ca20d06d12d7f07e`
  - head `d8f03ad76bea01ff4bc68838585f2d6317fc13a1` (tree `1b42b108df3ee5df8747648ad4e2e635757e85ec`): `476c7a7fa4a6398ee7acc50604ab2db52bc5445783cd7ed90fcd9f553ff8e360`
