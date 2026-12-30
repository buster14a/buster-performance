# PR #7143 (`#6724` + `#6731`): 9700X placement sweeps and runtime object comparison

- **PR**: https://github.com/buster14a/buster/pull/7143 (`agy/diag-6724-6731`)
- **Base**: `ed29710851ee2d33127c63477395af17dc99eb8c` (tree `b3ec09dadbd6acad0be9b60431aec4851e8a56e4`)
- **Head**: `554e0d225fd9f5240c2ed57ce8648e2d6a1a97a9` (tree `3e720cee2fc12180216162c337403dfdd0cd0d34`)
- **Host**: AMD Ryzen 7 9700X (`benchpress`, exclusive lock via `wf_bench --sweep`)
- **Toolchain**: Clang 23.1.4 (`llvm-23.1.4`), Release znver5 sweep builds (`--config Release`, 8 placements `p0..p3696`).

## Summary

| driver | corpus | mean | slowest | main again | main spread | verdict |
| --- | --- | --- | --- | --- | --- | --- |
| `buster-cc` | `sqlite3` | **0.9989** | 1.0033 | 0.9998 | 1.00% | PASS (within 1%) |
| `buster-cc` | `shell` | **0.9999** | 1.0060 | 1.0050 | 1.25% | PASS (within 1%) |
| `buster-opt -O2` | `sqlite3` | **0.9998** | 1.0029 | 1.0004 | 0.91% | PASS (within 1%) |
| `buster-opt -O2` | `shell` | **0.9989** | 1.0022 | 0.9994 | 1.01% | PASS (within 1%) |
| `buster-cxx` | `headers` | **0.9986** | 1.0024 | 1.0014 | 0.96% | PASS (within 1%) |

## Runtime object identity (`same-objects.txt`)

- Result: **74 same, 0 different** (`speedtest1.c`, `sqlite3.c`, `lua/*.c`, `radbin/radbin_main.c`, both `-O2` and `-O2 --wf-opt`).
- Note on binary hash prefixes (`base df8802a99acbafab`, `head ca3d841c7debd5c1`): this Antigravity VM lacks AVX-512, so `same-objects.txt` was run locally via `src/buster/tools/dev/samerun.sh` using Release `BUSTER_WF_HOST_TIER=v3` (`clang` 23.1.4) builds compiled directly from exact commits `ed29710851ee2d33127c63477395af17dc99eb8c` and `554e0d225fd9f5240c2ed57ce8648e2d6a1a97a9` (`--target buster-opt` via `./build.sh --config Release`). The host ISA tier (`v3` vs `znver5`) does not change emitted x86-64 object bytes, and the 9700X sweeps above used the `znver5` builds whose hashes are recorded in `{cc,opt,cxx}/manifest`.
