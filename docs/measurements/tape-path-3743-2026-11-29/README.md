# The tape path (buster#3743): what was measured for its design on the 9700X

**[`second-round/`](second-round/README.md)** has what [buster#3747](https://github.com/buster14a/buster/pull/3747) took out after the path merged (13.07 ms a product compile for 14.2 ms), each change's reading, and the front end's counters that say what bounds it now.

The owner asked on 2026-11-29 for a redesign of a plain `-c` of one C file with one goal: several GB/s of source on
one core for `sqlite3.c`, or the nearest to it that can be reached.
[buster#3743](https://github.com/buster14a/buster/issues/3743) has the claim and
[buster#3745](https://github.com/buster14a/buster/pull/3745) the work. This record is what was measured before the
path was built: today's compile, what the operating system charges for the source, for memory, for headers, for
the object and for a process, and what a token's dispatch costs the branch predictor.

**The path as built** is in [`fused/`](fused/README.md): the product run both ways (16.92 ms by the direct path,
14.2 ms by the tape path), the harness build by build, what bounds it, and the two stages' own harnesses and logs
([`front/`](front), [`generator/`](generator)).

- **Host:** `benchpress` (Ryzen 7 9700X), every run under `~/buster-fast-bench/exclusive.sh` by itself
  (`scripts/lock.sh`), pinned to CPU 2. The lock's lines that name other sessions are removed from the files.
- **Unit:** the frozen `sqlite3.c` (9,507,037 bytes) with the corpus's headers and predefines and the 9700X job's
  options (`-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE`).
- **buster:** main `e7f9c792`, built there with the job's toolchain (clang 23.1.4), Release,
  `BUSTER_HOST_ARCH=znver5`. The harness is [the direct redesign's record's](../direct-redesign-2850-2026-11-28)
  `direct_main.c`, `mk.sh` and `features.txt`, copied here unchanged.
- **The small programs** (`scripts/iobench.c`, `scripts/outbench.c`, `dispatch/`) were built there with the same
  clang, `-O2` or `-O3 -march=znver5`.
- Kernel 6.18.50 LTS; transparent huge pages `always`; the corpus and the home directory on btrfs
  (`compress=zstd:3`), `/dev/shm` tmpfs.

## Today's compile

`scripts/base.sh`; `results/base.log`.

| | time | user cycles | instructions | mispredicted |
| --- | ---: | ---: | ---: | ---: |
| a whole process (`perf stat -r 30`) | 17.51 ms, 0.543 GB/s | 87.12 M, and 10.03 M the kernel's | 242.24 M | 894 K |
| the front (the harness, 31 compiles in a process, medians) | 7.29 ms | 36.92 M | 122.52 M | 329 K |
| the generator | 8.71 ms | 47.04 M | 119.40 M | 555 K |
| the object's write | 0.15 ms | 0.09 M | 0.29 M | |
| a compile in the harness | 16.52 ms | | | |

The object: 2,056,632 bytes; `.text` 1,253,275, `.rela.text` 384,264 (16,011 relocations).

## The source: read or map

`scripts/iobench.c`; `results/iobench.log`. Each trial is a fresh process (fork), so its mappings and page tables
start cold while the page cache is hot; it is timed from `open` to `close`, every byte seen once by an AVX-512 scan
that counts newlines. 41 trials; median and minimum.

| | median µs | min µs | GB/s |
| --- | ---: | ---: | ---: |
| mmap, plain faults | 182.6 | 179.7 | 52.06 |
| mmap, `MADV_SEQUENTIAL` | 178.0 | 176.2 | 53.42 |
| mmap, `MAP_POPULATE` | 186.0 | 184.9 | 51.12 |
| mmap, `MADV_POPULATE_READ` | 186.3 | 185.2 | 51.04 |
| mmap, `MADV_WILLNEED` | 185.1 | 182.6 | 51.35 |
| read in 256 KB chunks into one populated buffer | 222.9 | 209.1 | 42.65 |
| read in 64 KB chunks | 245.4 | 228.7 | 38.74 |
| read in 1 MB chunks | 295.3 | 288.8 | 32.20 |
| read whole into a buffer mapped with `MAP_POPULATE` | 398.5 | 378.4 | 23.86 |
| read whole into a huge-page buffer | 521.3 | 503.2 | 18.24 |
| read whole into base pages | 1,391.8 | 1,376.4 | 6.83 |

## Fresh anonymous memory

The same program: megabytes mapped and written a page at a time, in a fresh process.

| | 2 MB | 8 MB | 32 MB | a 4 KB page |
| --- | ---: | ---: | ---: | ---: |
| base pages (`MADV_NOHUGEPAGE`), a fault each | 162.4 µs | 641.2 µs | 3,243.2 µs | 313 to 396 ns |
| base pages, `MADV_POPULATE_WRITE` | 97.7 µs | 386.2 µs | 2,304.5 µs | 189 to 281 ns |
| huge pages (`MADV_HUGEPAGE`), a fault each | 20.0 µs | 73.1 µs | 486.7 µs | 36 to 59 ns |
| `MAP_POPULATE` at the mapping | 34.3 µs | 87.7 µs | 649.7 µs | 43 to 79 ns |

The last row's mapping was populated before its `MADV_NOHUGEPAGE`, with transparent huge pages `always`: it reads
as huge pages do and is not a row for base pages.

## The headers

The same program, on the 158 files the unit reads beside its main file (`scripts/headers-bp.txt`, from clang's
`-M`; 712,197 bytes): each opened, read whole and closed, in a fresh process.

| | µs | a file |
| --- | ---: | ---: |
| open, read into one buffer, close | 124.2 | 0.79 µs |
| open, fstat, mmap with `MAP_POPULATE`, scan, munmap, close | 320.1 | 2.03 µs |

## The object's write

`scripts/outbench.c`; `results/outbench.log`. 2 MB from memory to a file, a fresh process a trial, timed from
`open` to `close`; 41 trials, medians.

| | tmpfs, no file | tmpfs, the file exists | btrfs, no file | btrfs, the file exists |
| --- | ---: | ---: | ---: | ---: |
| `O_TRUNC`, one write | 130.4 µs | 169.9 µs | 228.3 µs | 1,699.6 µs |
| `O_TRUNC`, 64 KB writes | 131.8 µs | 172.0 µs | 231.9 µs | 1,697.9 µs |
| `O_TRUNC`, `fallocate`, one write | 154.6 µs | 195.2 µs | 281.7 µs | 1,652.9 µs |
| `O_TRUNC`, `ftruncate`, a shared mapping, memcpy | 267.5 µs | 307.5 µs | 467.2 µs | 1,578.6 µs |
| no `O_TRUNC`: one write, then `ftruncate` to the length | 129.6 µs | 56.9 µs | 230.0 µs | 233.8 µs |

The btrfs column with the file there has minima of 507 to 1,129 µs for the `O_TRUNC` rows: its medians are the
filesystem's work on the truncated extents, which varies.

## A process

`scripts/tiny.sh`; `results/tiny.log`. `perf stat -r 200`.

| | elapsed | user cycles | kernel cycles | page faults |
| --- | ---: | ---: | ---: | ---: |
| the product, `-c` of a one-function unit | 0.295 ms | 318 K | 650 K | 126 |
| `/bin/true` | 0.159 ms | 189 K | 239 K | 55 |
| a static program that returns 0 | 0.100 ms | 56 K | 112 K | 26 |

## What a token's dispatch costs

`dispatch/`: `tokstats.py` tokenizes clang's `-E -P` output of the unit (716,157 tokens; 89 kinds when each
punctuator and keyword is its own and identifiers, numbers, strings and characters are one each), `gen2.py` and
`gen3.py` generate the programs, `dispatch.sh` and `dispatch3.sh` run them; `results/dispatch.log`,
`results/dispatch3.log`. Each kind has a handler of a few instructions (a counter in memory, three operations on an
accumulator) that ends by going to the next token's handler. A process sees each token once; `perf stat -r 20`,
user mode. The process's own, with no tokens: 195 K cycles, 2.5 K mispredicted.

| the jump | cycles | mispredicted | a token | cycles a token |
| --- | ---: | ---: | ---: | ---: |
| one central indirect jump (computed goto) | 13.21 M | 299.7 K | 0.415 | 18.2 |
| a jump at each handler's end (`musttail` functions; `gen2.py`'s program) | 11.66 M | 312.7 K | 0.433 | 16.0 |
| the same, two tables chosen by whether the last token ended an operand | 12.16 M | 307.7 K | 0.426 | 16.7 |
| a jump at each handler's end (`gen3.py`'s program) | 11.22 M | 313.6 K | 0.434 | 15.4 |
| kinds merged into 35 classes | 11.24 M | 314.0 K | 0.435 | 15.4 |
| a jump for each pair of tokens (274 pairs of classes) | 7.75 M | 217.2 K | 0.300 | 10.5 |
| a token a jump, its target loaded one handler ahead and jumped to from a register | 9.30 M | 312.3 K | 0.433 | 12.7 |
| classes, target one handler ahead | 9.29 M | 311.9 K | 0.432 | 12.7 |
| pairs, target one handler ahead | 5.96 M | 217.1 K | 0.300 | 8.1 |

With about 3 cycles a token of work, a miss costs about 28 cycles where the jump loads its kind and its target
after the flush, and about 22 where the target is already in a register. Fewer targets do not make the jump more
predictable; fewer jumps do.

`sim.py` is an offline check of the same question: an online predictor that remembers the last successor of each
context of up to k tokens (the longest known context wins) mispredicts 0.42 to 0.46 a token at k = 2 and 0.27 to
0.29 at k = 8 or 16, for raw kinds, for the 35 classes, and with operands, operators and terminators each merged.
