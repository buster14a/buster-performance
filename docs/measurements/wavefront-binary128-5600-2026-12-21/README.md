# Wavefront IEEE binary128 (#5600): main vs head on the 9700X

[buster14a/buster#5600](https://github.com/buster14a/buster/issues/5600): `__float128`/`_Float128` through libgcc's
soft-float routines. The change removes the refusal's AVX-512 scan from `wf_structure_tile` and adds code on cold
paths only, so the hot path should not slow down. This record checks that on the two SQLite units.

- Base: `5616f659c3d37660f3fec929406b6a52f88330fc` (`origin/main`); head: `fd4aaa57ad830ce8ce53086727c3b13e479df2e1`
  (the PR branch with that main merged).
- Both `buster-wf-cc` built in a cloud container with clang 23.1.8:
  `clang -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start -Isrc tools/wavefront/wf_cc.c`.
  SHA-256: base `743ce193c4d2b4ff6a37669fa9965e0b0577a051c805e4978b77a0987e49b6da`, head
  `3f003e73532828d5ecb66cb6bc74f1b82c90fa59f59e3767391fdeb80310d5af`.
- Inputs: SQLite 3.53 `sqlite3.c` and `shell.c` from `tools/ci/fetch-corpus.sh`.
- Each unit one `exclusive.sh` hold: `pair.sh UNIT` (here), `wf_bench --cpu 2 --reps 31 --pair` (two runs of each
  arm a round), then `perf stat -r 5` of each arm. Logs: `run-*.log`; samples: `pair-*.raw`.

| unit | base after itself | head after itself | head/base (after itself) | after other | instructions base → head |
| --- | --- | --- | --- | --- | --- |
| `sqlite3.c` | 9.022 ms | 8.982 ms | 0.9956 | 0.9944 | 110,241,746 → 110,143,978 (-0.09%) |
| `shell.c` | 3.267 ms | 3.234 ms | 0.9898 | 0.9911 | 40,069,976 → 40,017,336 (-0.13%) |

The objects differ only in the variadic prologue: each of `xmm0`-`xmm7` is now saved whole (`movupd`, 8 bytes, where
`movsd` was), so `va_arg` reads a binary128 or 16-byte vector argument whole (19 variadic functions in `sqlite3.c`).
The instruction counts fall by the removed scan; the timing ratios are within this host's placement spread and are
not claimed as a speedup.
