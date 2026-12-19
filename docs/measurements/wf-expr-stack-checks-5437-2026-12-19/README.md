# #5437: wavefront expression stack checks (2026-12-19)

benchpress (Ryzen 7 9700X), under `exclusive.sh`, `buster-wf-cc` built with the documented static
`-O3 -march=znver5` line and benchpress clang. Base `655bec20f` (main), head `0a3456b9f`
(branch `issue5437_fix`, buster14a/buster).

- `gate-*.log`: `wf_gates --only GATE` for build, self, tile, ctest, sqlite, lua, musl, rad, san on head:
  all pass (the first tile/ctest/lua/rad/san attempts failed only for missing default corpus paths and were
  rerun with `--ctest`, `--lua`, `--lua-scripts`, `--rad`).
- `perf.sh`, `perf2.log`: objects of `sqlite3.c`, `shell.c` and the 34 Lua 5.4.8 units are byte-identical
  base vs head (36 of 36); `perf stat -r 31`, 5 interleaved rounds, pinned to CPU 2:
  - `sqlite3.c`: instructions 100,332,389 -> 100,499,448 (+167,059, +0.17%); cycles mean 44.05 M -> 43.98 M
    (within run-to-run noise); branch misses 647.5 K -> 651.3 K (+0.6%).
  - `shell.c`: instructions 35,635,670 -> 35,681,336 (+45,666, +0.13%); cycles 15.280 M -> 15.287 M.
- `var.sh` / `var-first.sh`: isolation variants (instructions on `sqlite3.c`, -r 21):
  - first head (room check as a preserve_most cold call): +220,659.
  - cast-stack check removed: -29 K; `&&`/`||` room check removed: -15 K; `?` room check removed: -4 K.
  - both `wf_eval_expr` changes reverted (unary check, early exit on a failed push): +49 K, same function
    size as base. With them, `wf_eval_expr` is 0x25 bytes smaller and executes about 120 K more
    instructions; other formulations of the same checks measured +203 K to +287 K.
