# link-foreign's vector passes on small objects against `--scalar` (buster#4359)

[buster#4359](https://github.com/buster14a/buster/issues/4359) asks that each phase of `link-foreign`'s default (vector)
path be at least as fast as its `--scalar` twin on three inputs before the twin goes (#2924). This record re-gates
`main` (`1ef268151`, which has #4273's Waves 1–7 since
[the first record](../link-foreign-headers-2924-2026-12-07)), finds why the vector header pass still lost on small
objects, and has the measurements behind the change (`patches/final.patch`, buster's PR for #4359). Everything ran on the
Ryzen 7 9700X (`benchpress`), Release builds, each turn or counted run under the host's lock.

## The gate

`gate.sh NAME INPUT TURNS COMPILER...` links with `link-foreign [--scalar] --lanes 1 --time` on CPUs 2–9, by each
compiler on each path (a compiler named `*-v` on the default path alone), 11 links a turn, the compilers' order rotated
each turn, each turn under the lock; `table.py` prints each phase's median in µs and its ratio to the first `--scalar`
column. The inputs are the first record's (`inputs.sh`):

- **small:** the 4,097 objects `benchmark-foreign-gc --counts 4096 --only all --keep` leaves (912 bytes, 9 sections,
  3 symbols, 1 global), a static link (the benchmark's default count has since become 1,024: `--counts 4096` is needed);
- **hello:** a static `hello` against this system's `libc.a` as GCC's driver links it (`hello.c`, `hello.args`);
- **many:** four objects of 10,013 sections (`gcc -O1 -ffunction-sections`, 10,000 functions a unit; `many.txt`).

`mk.sh NAME COMMIT PATCH...` builds each compiler from a clone at the commit with the patches (`patches/`);
`compilers.sha256` has their hashes, `base.commits` main's and #5007's head.

## Main and #5007, before (`tables/g1-*.txt`; µs, default / `--scalar`)

| Phase | small | hello | many |
| --- | ---: | ---: | ---: |
| `resolve.headers` | 456 / 274 (1.66) | 142 / 145 (0.98) | 309 / 411 (0.75) |
| `resolve.symbols` | 226 / 247 (0.91) | 57 / 74 (0.77) | 336 / 536 (0.63) |
| `resolve.exchange` | 46 / 23 (2.00); #5007 18 (0.78) | 12 / 15 (0.80) | 144 / 84 (1.71); #5007 50 (0.60) |
| `resolve.winners` | 45 / 47 (0.96) | 36 / 36 (1.00) | 617 / 648 (0.95) |
| `convert.sections` | 418 / 386 (1.08) | 149 / 190 (0.78) | 549 / 966 (0.57) |
| `convert.exports` | 92 / 80 (1.15) | | 103 / 78 (1.32) |

So on `main` the header pass, the section pass and the exports lost on small objects, and the exchange on small and
many; #5007 (Muse session `tulip-denebola`) deletes the staged exchange, after which the exchange wins on both. The
`hello` `arguments` and `resolve.open` rows (10 or 20 µs a link, bimodal on every column) are path-independent.

## What the header pass's time was

The variants, each gated against `main` on small (`tables/g2`–`g9`):

| Variant | Change (cumulative) | `resolve.headers`, default path |
| --- | --- | ---: |
| `main` | | 442–469 |
| `v1` | batches from section 1 (one batch for nine sections); targets bitset cleared by a whole store, not memset's masked one; symbol pass lanes built in registers; ABI note from the header pass | 461 |
| `v2` | the symbol-table lists stored whole (a load after a masked store waits for it to retire) | 447 |
| `v3` | the relocation list and name matches copied into one exact push | 455 |
| `v4` | cross-object prefetch: file header 4 objects ahead, section headers 2, names 1 | 382 |
| `v6` | the conversion's kept data in one push, no pushes in the relocation checks | 407–418 |
| `v7` | prefetch 6, 4 and 2 objects ahead | 452 (worse) |
| `v8` | `v6` and the last section header's tail line asked for | **249** (`--scalar` 256) |

`cycles` profiles (`prof.sh`, `counters/*.srcline.txt`, `bucket.py`) pointed first at a masked-store-then-load stall
(memset's), then at the symbol-table list's masked store, then at arena pushes: each fix moved the samples and not the
time. Two measurements found the cause:

- **The pass run twice per object** (`patches/x2.patch`, `gatex.sh`, `tables/gx2-small.txt`): the second run, all in
  cache, added 196 µs on the default path and 226 on `--scalar`. The vector pass computed faster; its loss was all
  waiting for memory (220 µs of its 416 cold, against 54 of 280).
- **Counters for the header pass alone** (`patches/pp.patch`, `pstat.sh`: `perf stat -D -1 --control fifo:ctl,ack`
  with the compiler writing `enable` and `disable` around the pass and reading the ack; `prctl`'s
  `PR_TASK_PERF_EVENTS_DISABLE` does not stop perf stat's counters). Per link, `counters/pp-v.pstat` against
  `counters/pp-s.pstat`: 3.02 M against 1.41 M cycles, 6.84 M against 8.03 M instructions, 1.75 M against 0.13 M
  cycles with retirement waiting on a load, and **3,156 against 40 lines from DRAM on demand**, while the scalar pass
  got more lines from DRAM in all (7,433 against 5,711 with prefetches).

Knobs in one build (`patches/pe.patch`, `counters/pe-*.pstat`) ruled out the names table's second line, the object
structs (write-prefetched ahead) and the names altogether (skipped: the demand fills stayed at 2,500–2,800); the lane
arena write-prefetched ahead (`patches/pa.patch`) changed nothing. In these objects the section table starts 16 bytes
into a line, so the nine headers span ten lines, and the prefetch asked for each header's first line only: line 14,
the last header's tail (`sh_addralign`, `sh_entsize`), was left to the core. The scalar pass reaches it last, after the
stream prefetcher has its pattern; a vector batch loads all eight rows at once. `v8` asks for it.

`m8` (`main` and only the tail line) gained nothing (435): `main` asks for headers 0 to 7, and the ninth header and its
tail line both go unasked; rows 0 to 8 and the tail together are what count.

## Which changes stay (`tables/g12-*.txt`, 77 links small and many, 55 hello)

| Phase, default path | small `f0` | small `f1` | small `f2` | many `f0` | many `f2` |
| --- | ---: | ---: | ---: | ---: | ---: |
| `resolve.headers` | 249 | 329 | 256 | 372 | 323 |
| `convert.names` | 148 | 149 | 166 | 1,391 | 1,562 |
| total | 9,854 | 10,021 | 9,981 | 6,897 | 7,151 |

`f0` is `v8` with the exact pass's ABI note left to the conversion as before (the twin unchanged); `f1` is `f0` with
`main`'s prefetch distances (2 and 1 objects, rows 0 to 8 and the tail line); `f2` is `f0` without the kept data's one
push. The deeper prefetch is needed; the one push costs `many`'s header pass about 50 µs and saves the conversion's
names step about 170, and on the small objects 18. (On #5007's tree the names gain is gone, `tables/g14-*.txt`, `c9`: a
layout effect of what the arena holds, not path work.)

Then the conversion's section pass (`v9`, `tables/g13-small.txt`): on the vector path it reloads each object's section
headers long after the header pass read them, a batch at once again; asking for the next objects' first section
headers, their tail line and their symbol table's first line two objects ahead took it from 429 to 327 µs (the exact
pass: 386).

## The change against `main` and with #5007 (`tables/g14-*.txt`; µs; `v9` is `final.patch` but for comments)

| Phase (default / main's `--scalar`) | small, `v9` | small, #5007 + `v9` | hello, `v9` | hello, #5007 + `v9` | many, `v9` | many, #5007 + `v9` |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| total | 9,860 / 10,325 (0.95) | 9,917 (0.96) | 1,328 / 1,633 (0.81) | 1,282 (0.79) | 6,933 / 9,143 (0.76) | 6,223 (0.68) |
| `resolve.headers` | 252 / 254 (0.99) | 247 (0.97) | 147 / 153 (0.96) | 149 (0.97) | 367 / 435 (0.84) | 369 (0.85) |
| `resolve.symbols` | 200 / 237 (0.84) | 201 (0.85) | 57 / 76 (0.75) | 59 (0.78) | 311 / 518 (0.60) | 301 (0.58) |
| `resolve.exchange` | 46 / 23 (2.00) | 18 (0.78) | 12 / 15 (0.80) | 11 (0.73) | 144 / 84 (1.71) | 50 (0.60) |
| `resolve.winners` | 45 / 47 (0.96) | 45 (0.96) | 36 / 36 (1.00) | 37 (1.03) | 598 / 631 (0.95) | 596 (0.94) |
| `convert.sections` | 329 / 415 (0.79) | 327 (0.79) | 148 / 192 (0.77) | 147 (0.77) | 564 / 950 (0.59) | 558 (0.59) |
| `convert.relocations` | 252 / 321 (0.79) | 252 (0.79) | 107 / 255 (0.42) | 106 (0.42) | 248 / 1,357 (0.18) | 250 (0.18) |
| `convert.exports` | 4 / 83 (0.05) | 4 (0.05) | | | 1 / 77 (0.01) | 1 (0.01) |

With #5007's exchange every phase of the issue's table is at least as fast as `--scalar` on the three inputs; `hello`'s
winners read 37 against 36 µs once, 36 against 36 by `v9` alone. Not in the issue's table, `resolve.resolve` reads 94–96
against 91 µs on small on every default-path column, `main`'s too: the phase has no path-dependent code, and its 4 µs
come from the state earlier phases leave. `many`'s header pass is bimodal from link to link (about 230 or 360 µs on every
compiler, `raw-gates.tar.xz`), so its medians move by tens of µs between gates.

## Files

- `gate.sh`, `gatex.sh`, `table.py`, `mk.sh`, `inputs.sh`: the gates, their tables, the builds and inputs.
- `prof.sh`, `profi.sh`, `fills.sh`, `faults.sh`, `stat.sh`, `mem.sh`, `pstat.sh`, `pstate.sh`, `bucket.py`: the
  profiles and counters; `counters/`: their reports (`*.pstat`: averages over 20 links of each counter for the header
  pass alone, with the number of runs in which it counted; `*.fills.txt`: demand fills by symbol; `*.srcline.txt`:
  samples by source line; `*.faults.txt`: page faults by symbol; `*.stat`: whole links).
- `patches/`: every variant against `base.commits`' first commit (`c9` against #5007's head), and `final.patch`.
- `tables/`: `table.py`'s output for every gate; `raw-gates.tar.xz`: every gate's `link-foreign --time` output.
