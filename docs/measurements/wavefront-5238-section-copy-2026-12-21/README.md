# buster#5238 remaining ELF_WRITE section-copy slice on the 9700X

Remaining section-copy slice of [buster#5238](https://github.com/buster14a/buster/issues/5238) / Phase 1B of
[buster#5297](https://github.com/buster14a/buster/issues/5297). Base is `9d04bfa19` (`origin/main`), head is
`0aa4b0248`. Host: benchpress (Ryzen 7 9700X), CPU 2, Clang 23.1.4, `-O3 -march=znver5 -fno-strict-aliasing
-fno-stack-protector -mllvm -enable-ipra`. The base and head driver binaries were built from the same toolchain;
their SHA-256s are `b5d534f932c2faa13387eeb0595dc4a7e6b9bef1719d02d5e47e11bd4add76fc` and
`351e2a77e7e94599b77c71ee16a7cb914408c449bbfdb743972fd8e86bdf55d6`. Every build, gate and `wf_bench` run took its
own `~/buster-fast-bench/exclusive.sh` grant.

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
- `buster-wf --short-write N` (trace-only; compiled out of `buster-wf-cc`) limits the first direct writev to `N`
  bytes so the checked-in driver fixture runs the short-write recovery deterministically at 128 and 8,192 bytes.
  The shim stops at a short underlying write, keeping the written prefix faithful to `writev`.

The tmpfs `MAP_SHARED` output path is unchanged (`.text` and the ELF tail already emit in place there); this slice
covers the slab `writev` path identified by the #5238 review as still copying `.rodata`/`.tdata`.

## Object parity and gates

- **Parity (`parity.sh`, `parity.log`):** 1,594 objects byte-identical: SQLite `sqlite3.c` and `shell.c`,
  RAD `raddbg_main.c`, `radbin_main.c`, `lnk.c`, Lua 33 units, musl 1,336 units and c-testsuite 220 units; plus
  `raddbg_main.c` on the btrfs slab path. The RAD compiles pin `__TIME__`/`__DATE__` in both arms.
- **`wf_gates` default (`gates.log`):** all 10 gates PASS (`build`, `self`, `tile`, `ctest` 220/220,
  `sqlite`, `lua` 33, `musl` 1,336/1,336, `rad` 5/5 + 8/8, `skip` C3 censuses, `san` ASan+UBSan+label check),
  35.60 s.
- **Style / one-return / call graph:** `style check` 0 failures, `single_return check` 0 violations,
  `./build.sh check-call-graph --config Release` PASS.

## 9700X paired measurements (`measure_5238.sh`, `measure.log`)

`wf_bench --pair` after-itself medians; fresh copies in `/dev/shm`.

| case | reps / copies | base | head | head/base | note |
| --- | --- | ---: | ---: | ---: | --- |
| `sections_big` (4 MiB `.rodata`, 64 KiB `.data`, 64 KiB `.tdata`, slab path) | 31 / 4 | 1.278 ms | 0.828 ms | **0.6474** | base spread 0.43%, head 1.03% |
| `raddbg_main.c` on btrfs (slab path, 256,708 B `.rodata`) | 21 / 4 | 34.576 ms | 34.461 ms | **0.9967** | base spread 0.08%, head 0.07% |
| `raddbg_main.c` on tmpfs (mapped path) | 21 / 1 | 33.064 ms | 33.077 ms | 1.0004 | unchanged path |
| `radbin_main.c` on tmpfs | 21 / 1 | 9.501 ms | 9.496 ms | 0.9995 | |
| `lnk.c` on tmpfs | 21 / 1 | 12.144 ms | 12.130 ms | 0.9988 | |
| `sqlite3.c` on tmpfs | 21 / 1 | 8.906 ms | 8.918 ms | 1.0014 | |
| `lua33` batch | 21 / 1 | 7.941 ms | 7.936 ms | 0.9993 | |
| `ctest220` batch | 21 / 1 | 2.512 ms | 2.492 ms | 0.9923 | |

The large-section fixture saves the 4 MiB `.rodata` and 64 KiB `.tdata` copies into `elf_out` and the page faults
that touched those pages, giving a 35.3% wall-time reduction. On the raddbg btrfs slab path the 256 KiB `.rodata`
copy is saved with both arms' four-copy spreads under 0.1% (-0.33%); the tmpfs mapped path and the standard corpora
are unchanged within noise.

## Files

- `gen_sections_big.py`, `sections_big.c`: fixture generator and main unit; `sections_big.h` is generated (4 MiB,
  omitted under the 1 MiB record-file limit).
- `measure_5238.sh`, `parity.sh`, `scan_secs2.sh`: benchpress scripts.
- `measure.log`, `gates.log`, `parity.log`: logs.
- `change.patch`: diff from base `9d04bfa19` to head `0aa4b0248`.
