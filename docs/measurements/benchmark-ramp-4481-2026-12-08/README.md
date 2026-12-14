# benchmark-executable's first row and the core's clock (#4481)

[buster14a/buster#4481](https://github.com/buster14a/buster/issues/4481): `benchmark-executable --only references`' first
row, blocks of plain symbols alone, read about 11.7 ns a block in some processes and about 17 in others. Measured on
the 9700X (`benchpress`), Release builds by CI's Clang 23.1.4, each process under its own hold of the host's lock,
pinned to CPU 2 (`taskset -c 2`). `amd-pstate-epp`, governor and EPP `performance`, `cpuinfo_max_freq` 5,582,301 kHz.

## Builds

| Name | Source | SHA-256 |
| --- | --- | --- |
| `main` | `3611296b` | `compiler-main.sha256` |
| `diag` | `3611296b` + `patches/diag.patch` | `compiler-diag.sha256` |
| `base` | `9347ead1` (main when the fix was written) | `compiler-base.sha256` |
| `fix` | `9347ead1` + `patches/fix.patch` (ramp before the rows' code) | `compiler-fix.sha256` |
| `fix2` | `9347ead1` + `patches/fix2.patch` (the ramp after the rows' code, the test) | `compiler-fix2.sha256` |
| `final` | `9347ead1` + `patches/final.patch` (the PR's commit) | `compiler-final.sha256` |

`scripts/mk.sh NAME [PATCH]` builds one (`mk-NAME.log`).

## What separates the modes

`diag.patch` (not for merging) prints the first row's 11 runs one by one, its columns' addresses and their mappings'
`AnonHugePages`, and can spin for `BUSTER_DIAG_SPIN_MS` ms before the row or repeat it `BUSTER_DIAG_REPEAT` times.

- `runs/a1` (16 processes, the row four times each): the first instance's runs read about 18.5 (the first, with its
  page faults), then a plateau of 16.6 to 16.8, then 11.3 to 11.5 from a run that differs by process (the 2nd to past
  the 11th); the 2nd to 4th instances read 11.3 to 11.6 in every run. Addresses and huge pages (none) are the same in
  both modes. 16.65 / 11.4 = 1.46 = 5.58 GHz / 3.8 GHz, the 9700X's base clock: the core runs a process's first 0.1 to
  over 0.8 ms at its base clock. The row's median is high when the step comes after its sixth run.
- `runs/s0`, `runs/s2`, `runs/s5` (12 processes each, a spin of 0, 2 and 5 ms of `clock_gettime` before the row): 5 of
  12 high without the spin, 0 of 24 with it.

## The fix against main

`benchmark-executable` keeps the core busy for 10 ms before its first row, by slices of 20,000 dependent multiplies,
and prints a slice's time at the start and the end (21.1 to 21.4 us, then 14.4 us).

- `runs/g1` (`scripts/ab.sh`, 20 rounds, `base` and `fix` alternating first): the first row read the high mode in 12
  of 20 `base` processes, 0 of 20 `fix` (11.28 to 11.44). `g1-rows.txt`: every row's sum agrees; the other rows' pairs'
  medians are 0.991 to 1.058, the linker's names' rows the highest (1.024 to 1.058) and the IFUNC rows' 1.009 to 1.013.
  The source of those rows' functions is unchanged; the test's added code in an earlier unit moved the benchmark
  unit's code by 1,056 bytes, 32 within its 64-byte lines (`executable_resolve_symbols` 0x4ebe730 to 0x4ebeb50).
- `runs/g2` (`scripts/sh.sh`, `./build.sh shifts` of `executable_benchmark.c` by 0, 16, 32 and 48 bytes for `base`
  and `fix2`, six rounds, 48 processes; `shift-*.log`): the first row high in 6 of 24 `base` processes, 0 of 24
  `fix2`. `g2-rows.txt` (`scripts/g2.py`): the other 72 rows' pairs' medians are 0.988 to 1.013 at the same padding,
  and 0.996 to 1.005 with `fix2` at the padding 32 bytes on, which puts the rows' code at `base`'s place within its
  lines. Each `.load` file has `/proc/loadavg` and the busiest processes as the lock was taken: kworkers alone.

Over both gates: 18 of 44 `base` processes in the high mode, 0 of 44 with the ramp.

`final` (the PR's commit): `test-executable` passes (`benchmark-executable's ramp before its first row: 2 checks, 0
failed`), 0.461 s against `base`'s 0.351 s.
