# RAD's programs and a sort: `main`, the inliner, `always_inline` in full, and clang (buster#6090)

2026-12-24, Ryzen 7 9700X. **RAD's own tools run 3.6 to 5.7 times as many cycles as clang's code, and `always_inline` has little to do with it any more.** Small ordinary functions, which clang inlines and
`buster-wf-opt` calls, are worth 11% to 30%. The largest part of the rest is a stall in copies of small structures (buster#6086).

## Run time

M user cycles, mean of three placements (0, 16 and 32 bytes in front of the code), medians of 7, 15 and 9 rounds (`tables-programs.txt`, `tables-sort.txt`):

| | `main` | PR 1 | PR 2 | PR 2 again | clang -O2 |
| --- | ---: | ---: | ---: | ---: | ---: |
| `radlink`, 241 Windows objects | 5,101 | 4,919 | 4,803 | 4,819 | 1,324 |
| `radbin --rdi` on its own debug information | 641 | 636 | 619 | 617 | 109 |
| Sort, 8-byte integers | 413 | 401 | 277 | | 230 |
| Sort, 24-byte structures | 352 | 338 | 270 | | 199 |

- **PR 1** is buster#6251 (`always_inline` bodies of one block), **PR 2** its follow-up, which inlines every `always_inline` body and drops what the arguments rule out: `always-inline-in-full.patch`, on buster's
  `20f2e6ae9`.
- **The link:** `scripts/coff-objects.py 240` writes the C sources, and clang compiles them with `--target=x86_64-pc-windows-msvc -c -O0 -g -gcodeview -fno-builtin -fno-stack-protector`: 59 MB with 400 types that all units share. All
  four `radlink`s write the same `.exe`, `.pdb` and `.rdi`. One worker (`/RAD_WORKERS:1`).
- **The sort** is buster's `tests/wavefront/opt_bench/inline_sort.c` from PR 2: one body for both kinds of elements, which gets their size and the comparison as arguments.

**By function** (`profile/`, `scripts/profrun.sh`), M cycles, PR 2's code:

| `radlink` | Ours | clang | `radbin` | Ours | clang |
| --- | ---: | ---: | --- | ---: | ---: |
| `str8` | 606 | inlined | `str8_deserial_read_uleb128` | 195 | inlined |
| `bit_array_get_bit32` | 263 | inlined | `dw2_read_form_val` | 93 | 52 |
| `str8_deserial_get_raw_ptr` | 202 | inlined | `str8_deserial_read` | 86 | inlined |
| `cv_rec_next` | 178 | 31 | `dw2_read_tag` | 36 | 15 |
| `rdim_bake` | 171 | 187 | `str8` | 35 | inlined |
| `dim_1u64` | 171 | inlined | `temp_end` | 28 | inlined |

## Small functions, an experiment

`small-functions-experiment.patch`, on buster's `4ad14cd0d` (PR 2 on `main`), lets PR 2's inliner take any function of the unit with up to 24 or 64 rows. M user cycles, one placement, medians of 5 and 11 rounds
(`tables-small-functions.txt`):

| | PR 2 | Up to 24 rows | Up to 64 rows | clang -O2 |
| --- | ---: | ---: | ---: | ---: |
| `radlink` | 4,821 | 3,928 | 3,627 | 1,337 |
| `radbin --rdi` | 614 | 544 | 430 | 108 |
| `lnk.c`, bytes of code and constants | 1,544,728 | 1,607,258 | 1,853,494 | |
| `radbin_main.c` | 716,244 | 745,316 | 818,796 | |

All outputs are the same. **What is left:** with 64 rows, 185 of `radbin`'s 430 M cycles are one instruction in `str8_deserial_read_uleb128` (`profile/rad.y.txt`): a `String8` parameter is stored in two halves of 8 bytes and
copied with one load of 16, which waits for both stores (buster#6086).

## Compile time, memory and code

`buster-wf-opt -O2`, M cycles of user and kernel, mean of two placements, 11 or 15 rounds (`tables-compile.txt`). `main` is buster's `07992c42d`, PR 1 `415a62edc`:

| | `main` | PR 1 | PR 2 | PR 2 to `main` | PR 2 again |
| --- | ---: | ---: | ---: | ---: | ---: |
| `lnk.c` | 241.7 | 239.8 | 298.4 | **1.233** | 1.230 |
| `radbin_main.c` | 162.4 | 159.5 | 169.7 | **1.045** | 1.044 |
| `raddbg_server_main.c` | 90.2 | 88.2 | 90.1 | 0.999 | 0.996 |
| `raddbg_main.c` | 631.4 | 619.6 | 630.1 | 0.997 | 1.001 |
| Lua | 155.4 | 154.1 | 154.7 | 0.996 | 0.991 |
| `sqlite3.c` | 225.5 | 221.8 | 222.8 | 0.989 | 0.989 |
| `metagen_main.c` | 71.3 | 69.4 | 70.0 | 0.982 | 0.986 |

- **Peak memory,** MiB: `lnk.c` 75.2 on `main`, 66.9 with PR 1 and 70.9 with PR 2; `radbin_main.c` 72.9, 63.8 and 68.2; `raddbg_main.c` 183.3, 156.0 and 156.5.
- **Code,** bytes of `.text`: `lnk.c` 1,047,984 on `main`, 1,058,272 with PR 1, 1,455,776 with PR 2 and 940,170 from clang. `radbin_main.c` 645,263, 633,011 and 669,699. `raddbg_main.c` 3,550,784, 3,539,968 and 3,566,176.
- **Half of what `lnk.c` gains is sorts.** RAD's `radsort` is one `always_inline` body, and each of the unit's 44 uses becomes a sort of its own, in clang as well. Ours are 2 to 2.5 times the size of clang's, because copies of
  small structures go through the frame (buster#6086).

## The pull request's timings (buster#6267)

**The code changed under it twice:** `main` got buster#6294 (structures go straight to where they are needed) and buster#6285 and #6324. The pull request's own lines are the same before and after each merge.

`buster-wf-opt -O2`, head to base, user and kernel cycles:

| Head over base | Placements | `lnk.c` | `radbin_main.c` | `raddbg_main.c` | `sqlite3.c` | Lua | `shell.c` |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `4ad14cd0d` over `a4b4b48fd` (`sweeps/1-*`) | 8 | 1.2385 | 1.0667 | 1.0127 | 1.0000 | 1.0004 | 0.9988 |
| `f3ed300e2` over `9a0f9ad5b` (`sweeps/2-*`) | 8 | 1.2442 | 1.0699 | 1.0169 | 1.0044 | 1.0002 | 1.0020 |
| `7ea2ce4df` over `12ccc1079`, the final one (`raw/merged`, `tables-merged.txt`) | 2 | 1.2406 | 1.0641 | 1.0188 | 1.0014 | 1.0033 | |

The sweeps are `wf_bench --sweep`. The last row is `scripts/hold.sh` at 0 and 2,112 bytes in front of the code, 11 to 21 rounds, where a second copy of `main` reads 0.998 to 1.007.

**Run time of the final one** (medians at two placements, `../wavefront-small-functions-6090-2026-12-24/raw/5-final/merged`), M cycles:

| | `main` | #6267 | clang -O2 |
| --- | ---: | ---: | ---: |
| `radlink` | 2,852 | 2,760 | 1,323 |
| `radbin --rdi` | 299 | 286 | 108 |
| Sort, 8-byte integers | 395 | 272 | 231 |
| Sort, 24-byte structures | 332 | 272 | 201 |

## How it was run

`scripts/hold.sh` under the host's lock, holds of 8 to 34 seconds, the arms in turn and every second round backwards, each from a fresh copy of its executable, on CPU 2 under `perf stat`. `plan-o`, `plan-s` and `plan-t` have
the comparisons, `scripts/build-link.sh` builds RAD's programs, and `med2.py` and `uk.py` make the tables from `raw/`. In `raw/`: `m` and `b` are `main` (`626b6db2c` for the programs, `07992c42d` for the compiles), `f` and `v` PR 1,
`n` PR 2, `g` and `w` a second copy of PR 2, `c` clang 23.1.8.
