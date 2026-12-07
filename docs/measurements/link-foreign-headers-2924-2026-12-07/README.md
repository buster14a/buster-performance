# link-foreign's header pass against its `--scalar` twin (buster#2924, Phase C)

`link-foreign` keeps a second path, `--scalar` (`FOREIGN_PATH_EXACT`), beside its vector one.
[buster#2924](https://github.com/buster14a/buster/issues/2924) deletes a twin once the vector path is at least as fast
at every size. This record gates the two paths on the command itself, phase by phase, finds the first phase that loses
(the resolution's header pass, `foreign_headers_vector`), and has the measurements behind the change that takes two
fifths of its time on small objects (`hp.patch`). The twin stays: the header pass still loses on small objects, and so
do other phases (below).

Everything ran on the Ryzen 7 9700X (`benchpress`, Linux 6.18.50, clang 23.1.4), Release builds, each turn under the
host's lock. `base.commit` is the commit `main`, `a`, `ab`, `h1` and `h2` were built from (`mk2.sh`); `m2` is main
`75a8ad93544e94f9e6d452107be17cd2bed01ca0` and `hp` is that commit with `hp.patch` (`mk3.sh`, `hp.sh`).
`compilers.sha256` has each compiler's hash.

## The gate

`argsgate.sh` (and `linkgate.sh`, `hello.sh`, its first forms) links with `link-foreign [--scalar] --lanes 1 --time` on
CPUs 2–9, by each compiler on each path, 11 links a turn, the turns interleaved, 5 turns (55 links; `g9-hello` 10
turns). `linkgate.py` prints each phase's median in microseconds and the default path's over `--scalar`'s. Three inputs
(`inputs.sh`):

- **small:** the 4,097 objects `benchmark-foreign-gc --directory DIR --keep` leaves (912 bytes each: 9 sections, 3
  symbols, 1 global), a static link;
- **hello:** a static `hello` against this system's `libc.a`, as GCC's driver links it (`inputs/hello.args`);
- **many:** four objects of 10,013 sections each (`gcc -O1 -ffunction-sections`, 10,000 functions a unit;
  `inputs/many.txt`).

`benchmark-foreign-gc`'s own figures were no gate: `perf stat`'s instruction counts over it varied by 1.5% between runs
of one binary (its calibration loops), more than the differences sought.

## Main, before (`tables/lg1.txt`, `tables/g7-*.txt`; µs, default path / `--scalar`)

| Phase | small | hello | many |
| --- | ---: | ---: | ---: |
| total | 12,032 / 10,829 (1.11) | 1,395 / 1,867 (0.75) | 7,630 / 8,931 (0.85) |
| resolve.headers | 822 / 341 (2.41) | 154 / 148 (1.04) | 588 / 251 (2.34) |
| resolve.symbols | 332 / 209 (1.59) | 85 / 127 (0.67) | 539 / 727 (0.74) |
| resolve.exchange | 84 / 51 (1.65) | 26 / 28 (0.93) | 171 / 204 (0.84) |
| resolve.winners | 86 / 75 (1.15) | 41 / 37 (1.11) | 779 / 809 (0.96) |
| convert.sections | 988 / 505 (1.96) | 164 / 172 (0.95) | 970 / 1,144 (0.85) |
| convert.relocations | 150 / 318 (0.47) | 94 / 280 (0.34) | 130 / 1,325 (0.10) |

The vector header pass reads each section's name for the section pass (buster#4273), which the `--scalar` path reads
in `convert.sections`: on `many` the two phases together are what compares (1,558 against 1,395 µs).

## What the header pass's time was

- **Loads masked to no lanes read their lines.** A batch of eight section headers loads eight rows, the rows past an
  object's last masked to no lanes, each at the address a row would have: past the section table, in the next file's
  pages. `mask/chase.c` (`mask/out-16.txt`, `mask/out-2048.txt`): a batch of one row and seven empty-mask loads
  takes 135.6 ns where those seven address lines in memory, 111.3 ns where they address the row's own (20.7 against
  19.5 ns in L3). `rows.patch` (compiler `a`) gives a row past the last the first row's address: the pass 796 → 602 µs
  on `small`, `convert.sections` 952 → 877 µs, L3 demand fills 9.3 M → 7.5 M over the run (`p6`).
- **The pattern compare was built for one name.** Each of five patterns took a `vpternlogq` over two vectors of four
  names each and a test of each, after a 2 KB copy of the patterns and masks made for each object.
  `rows-patterns.patch` (`ab`) makes the copies constants alone: no gain over `a` (`tw1`). `h1.patch` permutes the
  eight names' first words into one vector and their second into another, and compares each pattern with an AND and a
  `vpcmpeqq` of each, the second only for a pattern longer than eight bytes: 602 → 501–511 µs on `small`
  (`tables/lg-h1.txt`, `tables/lg-h2.txt`).
- **Not the masked stores.** `mask/forward.c` (`mask/forward.txt`): a load after a masked store of what it reads
  takes 4.33 ns a store and load against 3.25 ns after a whole store; the store forwards.
- **Not unrolling.** `h2.patch` adds `#pragma clang loop unroll(full)` to the pattern loops: 504 against 504 µs on
  `small`, 152 against 146 on `hello`, 633 against 570 on `many` (`tables/g7-*.txt`). It is not in `hp.patch`.

Counters over 200 links of `small` by `h2` (`p9`, `p10`; per object, default path against `--scalar`): 21.9 k against
22.1 k instructions, 21.0 k against 19.9 k retired µops, 600–900 more user cycles, 36 against 22 L3 demand fills, and
2,778 more dispatch-stall slots (the FP scheduler full 133 against 4, the retire queue 239 against 73, the load queue
94 against 26).

## Main against the change (`tables/g8-*.txt`, `tables/g9-hello.txt`; `m2` and `hp`)

| Phase, default path (µs) | small, main | small, change | hello, main | hello, change | many, main | many, change |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| total | 11,904 | 11,400 | 1,314 / 1,332 | 1,385 / 1,263 | 5,985 | 5,975 |
| resolve.headers | 829 | 496 | 148 / 142 | 145 / 130 | 675 | 651 |
| resolve.symbols | 366 | 287 | 52 / 48 | 52 / 47 | 356 | 358 |
| convert.sections | 936 | 786 | 179 / 180 | 179 / 178 | 911 | 910 |

`hello`'s two figures are `g8-hello` (main's links first in each turn) and `g9-hello` (the change's first): the
compiler that links first in a turn has the faster `resolve` there, by about 5% of the link.

Against `--scalar` by the same compiler:

| Phase (default / `--scalar`) | small, main | small, change | hello, change | many, change |
| --- | ---: | ---: | ---: | ---: |
| total | 1.083 | 1.032 | 0.868 / 0.788 | 0.803 |
| resolve.headers | 2.44 | 1.52 | 1.04 / 0.95 | 1.61 |
| resolve.symbols | 1.29 | 1.36 | 0.51 / 0.46 | 0.59 |
| resolve.exchange | 2.57 | 2.52 | | 0.78 |
| resolve.winners | 1.16 | 1.21 | 1.13 / 1.10 | 0.95 |
| convert.sections | 1.92 | 1.73 | 0.91 / 0.90 | 0.89 |

So on 4,097 objects of nine sections the default path is still 3% behind `--scalar` in all, in the header pass
(1.5×), the symbol pass, the exchange, the winners and the section pass; on four objects of 10,013 sections the header
pass and the section pass together are 1,561 against 1,428 µs. `--scalar` stays until those are at least as fast.

## Files

- `rows.patch`, `rows-patterns.patch`, `h1.patch`, `h2.patch`: the variants, against `base.commit`; `hp.patch`: the
  change, against main `75a8ad935`.
- `mk2.sh`, `mk3.sh`, `tw1.sh`–`tw4.sh`, `hp.sh`, `argsgate.sh`, `linkgate.sh`, `hello.sh`, `inputs.sh`: the builds and
  gates; `linkgate.py`, `gc.py`: their tables; `perf5.sh`, `perf6.sh`, `perf9.sh`, `perf10.sh`: the counters.
- `tables/`: `linkgate.py`'s table of each gate.
- `mask/`: the micro-benchmarks (`chase.c`, `maskload.c`, `forward.c`), their scripts and output.
- `raw.tar.xz`: each gate's `link-foreign --time` output (`lg1`, `lg-h1`, `lg-h2`, `hl-h1`, `hl-h2`, `g7-*`, `g8-*`,
  `g9-hello`), `benchmark-foreign-gc`'s rounds (`tw1`) and the `perf stat` output (`p5`, `p6`, `p9`, `p10`).
