# buster#5238 remaining ELF_WRITE section-copy slice on the 9700X

Remaining section-copy slice of [buster#5238](https://github.com/buster14a/buster/issues/5238) / Phase 1B of
[buster#5297](https://github.com/buster14a/buster/issues/5297). Base is `6929515dc` (`origin/main`), head is
`3b38dd3b3` (the production measurement binary is `5d1f589b8`; the second commit adds only a trace-only driver test
hook and leaves `buster-wf-cc`'s binary SHA-256 unchanged). Host: benchpress (Ryzen 7 9700X), CPU 2, Clang 23.1.4,
`-O3 -march=znver5 -fno-strict-aliasing -fno-stack-protector -mllvm -enable-ipra`. The base and head driver
binaries were built from the same toolchain; their SHA-256s are
`c5098038d42d31a9e376397fa64616b62cf04817d31b1abcd4fce211822f7809` and
`92d94420a837c650d0822c3780ede6efe4578f1662cbb01d2cd2755d49116e39`. Every build, gate and `wf_bench` run took its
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

The tmpfs `MAP_SHARED` output path is unchanged (`.text` and the ELF tail already emit in place there); this slice
covers the slab `writev` path identified by the #5238 review as still copying `.rodata`/`.tdata`.

## Object parity and gates

- **Parity (`parity.sh`, `parity.log`):** 1,594 objects byte-identical: SQLite `sqlite3.c` and `shell.c`,
  RAD `raddbg_main.c`, `radbin_main.c`, `lnk.c`, Lua 33 units, musl 1,336 units and c-testsuite 220 units; plus
  `raddbg_main.c` on the btrfs slab path. The RAD compiles pin `__TIME__`/`__DATE__` in both arms.
- **`wf_gates` default (`gates.log`):** all 10 gates PASS (`build`, `self`, `tile`, `ctest` 220/220,
  `sqlite`, `lua` 33, `musl` 1,336/1,336, `rad` 5/5 + 8/8, `skip` C3 censuses, `san` ASan+UBSan+label check),
  34.92 s.
- **Style / one-return / call graph:** `style check` 0 failures, `single_return check` 0 violations,
  `./build.sh check-call-graph --config Release` PASS.

## 9700X paired measurements (`measure_5238.sh`, `measure.log`)

`wf_bench --pair` after-itself medians; fresh copies in `/dev/shm`.

| case | reps / copies | base | head | head/base | note |
| --- | --- | ---: | ---: | ---: | --- |
| `sections_big` (4 MiB `.rodata`, 64 KiB `.data`, 64 KiB `.tdata`, slab path) | 31 / 4 | 1.213 ms | 0.790 ms | **0.6514** | base spread 0.34%, head 0.22%; recorded head sample faults 1,217 |
| `raddbg_main.c` on btrfs (slab path, 256,708 B `.rodata`) | 21 / 4 | 34.564 ms | 34.425 ms | 0.9960 | base spread 2.57%, head 0.39% |
| `raddbg_main.c` on tmpfs (mapped path) | 21 / 1 | 33.015 ms | 33.006 ms | 0.9997 | unchanged path |
| `radbin_main.c` on tmpfs | 21 / 1 | 9.399 ms | 9.409 ms | 1.0010 | |
| `lnk.c` on tmpfs | 21 / 1 | 12.155 ms | 12.162 ms | 1.0006 | |
| `sqlite3.c` on tmpfs | 21 / 1 | 8.902 ms | 8.881 ms | 0.9976 | |
| `lua33` batch | 21 / 1 | 7.914 ms | 7.856 ms | 0.9927 | |
| `ctest220` batch | 21 / 1 | 2.502 ms | 2.496 ms | 0.9977 | |

The large-section fixture saves the 4 MiB `.rodata` and 64 KiB `.tdata` copies into `elf_out` and the page faults
that touched those pages, giving a 34.9% wall-time reduction. On the raddbg btrfs slab path the 256 KiB `.rodata`
copy is saved, but the gain is within the base copies' spread; the tmpfs mapped path and the standard corpora are
unchanged within noise.

## Files

- `gen_sections_big.py`, `sections_big.c`: fixture generator and main unit; `sections_big.h` is generated (4 MiB,
  omitted under the 1 MiB record-file limit).
- `measure_5238.sh`, `parity.sh`, `scan_secs2.sh`: benchpress scripts.
- `measure.log`, `gates.log`, `parity.log`: logs.
- `change.patch`: diff from base `6929515dc` to head `3b38dd3b3`.
