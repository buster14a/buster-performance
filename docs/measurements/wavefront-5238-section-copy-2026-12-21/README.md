# buster#5238 remaining ELF_WRITE section-copy slice on the 9700X

Remaining section-copy slice of [buster#5238](https://github.com/buster14a/buster/issues/5238) / Phase 1B of
[buster#5297](https://github.com/buster14a/buster/issues/5297). Base is `a68851fd6` (`origin/main`), head is
`a1c9a56c1`. Host: benchpress (Ryzen 7 9700X), CPU 2, Clang 23.1.4, `-O3 -march=znver5
-fno-strict-aliasing -fno-stack-protector -mllvm -enable-ipra`. The base and head driver binaries were built from
the same toolchain; their SHA-256s are `aeb468c7f0fd62cef2d10311c079188c9cfa47f1553d838387465847cd93acaf` and
`d20f3855a95f18c4adb1e7ee288c44039976b17da6df41493ac366db00ef1346`. Every build, gate, `perf stat` and `wf_bench`
run took its own `~/buster-fast-bench/exclusive.sh` grant.

## Change

`change.patch`:

- `wf_build_elf` keeps large `.rodata` and `.tdata` sections (at least 4 KiB, the same threshold as the existing
  `.data` direct path) out of the contiguous output image on the slab file path.
- `wf_write_elf_file` builds up to seven `iovec` spans from the `.rodata`, `.data` and `.tdata` slabs plus the
  intervening `elf_out` spans; `.text` stays in place as before and the memory consumers still get a contiguous
  object. On a short write, all direct slabs are materialized into `elf_out` before the remaining contiguous write.
- Shared section-offset helpers keep the layout in `wf_build_elf` and the writev emitter identical.
- The driver fixture compiles a unit with 6,000-byte `.rodata`, 5,000-byte `.data` and 5,000-byte `.tdata` through
  the file, stdout and batch paths and compares the bytes against `buster-wf`'s object.

The tmpfs `MAP_SHARED` output path is unchanged (`.text` and the ELF tail already emit in place there); this slice
covers the slab `writev` path identified by the #5238 review as still copying `.rodata`/`.tdata`.

## Object parity and gates

- **Parity (`parity.sh`, `parity_5238.log`):** 1,594 objects byte-identical: SQLite `sqlite3.c` and `shell.c`,
  RAD `raddbg_main.c`, `radbin_main.c`, `lnk.c`, Lua 33 units, musl 1,336 units and c-testsuite 220 units; plus
  `raddbg_main.c` on the btrfs slab path. The RAD compiles pin `__TIME__`/`__DATE__` in both arms.
- **`wf_gates` default (`wf_gates_5238.log`):** all 10 gates PASS (`build`, `self`, `tile`, `ctest` 220/220,
  `sqlite`, `lua` 33, `musl` 1,336/1,336, `rad` 5/5 + 8/8, `skip` C3 censuses, `san` ASan+UBSan+label check),
  34.92 s.
- **Style / one-return / call graph:** `style check` 0 failures, `single_return check` 0 violations,
  `./build.sh check-call-graph --config Release` PASS.
- **Short-write fallback:** a temporary variant that returned 100 bytes from its first `writev` and resumed through
  the contiguous `elf_out` path produced the same object as the full-writev build on the large-section fixture.

## 9700X paired measurements (`measure_5238.sh`, `remeasure_*.sh`, `measure_5238.log`)

`wf_bench --pair` after-itself medians; fresh copies in `/dev/shm`.

| case | reps / copies | base | head | head/base | note |
| --- | --- | ---: | ---: | ---: | --- |
| `sections_big` (4 MiB `.rodata`, 64 KiB `.data`, 64 KiB `.tdata`, slab path) | 31 / 4 | 1.291 ms | 0.850 ms | **0.6582** | faults 2,304 -> 1,266; base spread 0.61%, head 0.72% |
| `raddbg_main.c` on btrfs (slab path, 256,708 B `.rodata`) | 21 / 4 | 34.711 ms | 34.538 ms | 0.9950 | base spread 1.19%, head 0.13% |
| `raddbg_main.c` on tmpfs (mapped path) | 21 / 1 | 33.157 ms | 33.117 ms | 0.9988 | unchanged path |
| `radbin_main.c` on tmpfs | 31 / 4 | 9.497 ms | 9.503 ms | 1.0007 | base spread 0.52%, head 0.75% |
| `lnk.c` on tmpfs | 21 / 1 | 11.975 ms | 11.974 ms | 0.9999 | |
| `sqlite3.c` on tmpfs | 21 / 1 | 8.913 ms | 8.908 ms | 0.9994 | |
| `lua33` batch, `/dev/shm` cwd | 31 / 4 | 7.729 ms | 7.751 ms | 1.0029 | base spread 0.55%, head 0.52% |
| `ctest220` batch | 21 / 1 | 2.490 ms | 2.490 ms | 1.0000 | |

The large-section fixture saves the 4 MiB `.rodata` and 64 KiB `.tdata` copies into `elf_out` and the page faults
that touched those pages (faults 2,304 -> 1,266), giving a 34.2% wall-time reduction. On the raddbg btrfs slab path
the 256 KiB `.rodata` copy is saved, but the gain is within the base copies' spread; the tmpfs mapped path and the
standard corpora are unchanged within copy spread.

## Files

- `gen_sections_big.py`, `sections_big.c`: fixture generator and main unit; `sections_big.h` is generated (4 MiB,
  omitted under the 1 MiB record-file limit).
- `measure_5238.sh`, `remeasure_5238.sh`, `remeasure_lua_shm.sh`, `parity.sh`, `scan_secs2.sh`: benchpress scripts.
- `measure_5238.log`, `wf_gates_5238.log`, `parity_5238.log`: logs.
