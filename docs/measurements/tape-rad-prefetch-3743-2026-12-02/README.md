# The text fetched ahead of the plain loop (the RAD Debugger's units on the 9700X)

buster#3743's twenty-fourth round, on round 22's tree (`num2`: main 539c558f8 with
[`fast4-src.patch`](../tape-rad-lexer-3743-2026-12-02/scripts/fast4-src.patch) and
[`num2-src.patch`](../tape-rad-numbers-3743-2026-12-02/scripts/num2-src.patch), the code of #3958). Release builds for
`znver5`, timed under the 9700X's lock on CPU 2, five rounds at each of eight placements.

## Where the cycles were

`num2`'s profile of the five units ([`prof-num2.sh`](scripts/prof-num2.sh), [9700x/prof-num2](9700x/prof-num2/)):
`raddbg_main.c`'s lexer is `front_lex_text` 14.18%, `front_lex_plain` 10.03% and `front_lex_numbers` 3.10% of the user
cycles; `metagen_main.c`'s 18.91% and 4.23%, `lnk.c`'s 17.02% and 4.03%. A build with debug information
([`annot-num2.sh`](scripts/annot-num2.sh)) and its annotates by line ([`regions.py`](scripts/regions.py),
[`names_lines.py`](scripts/names_lines.py)): of `front_lex_text`, the name lookups are 68% in `raddbg_main.c`, 58% in
`lnk.c` and 45% in `metagen_main.c`, the general block loop 18%, 26% and 35%. Of `front_lex_plain` in
`raddbg_main.c`, 18% of the samples are on its first use of a block's bytes (the classification's `vpermi2b`) and 24%
on writing the places, with the branch at 16 places.

The text, 30.9 MB in `raddbg_main.c`, is read once, a block after another, and lies in the third-level cache after
its files are read: the hardware's prefetcher stayed too close to a loop of some 60 cycles a block.

## The change

[`fast6-src.patch`](scripts/fast6-src.patch), the pull request's: `front_lex_plain` fetches the line a kilobyte ahead
(sixteen lines) at each block, and writes a plain block's places as two stores of 16 whatever their count, with a
branch only past 32 (`front_places_append32`).

## The sweeps

Against `num2` ([`measure-fast6.sh`](scripts/measure-fast6.sh), [summary](9700x/sweep-fast6/summary.txt)), and the fetch
alone (`fast6a`, [`fast6a-src.patch`](scripts/fast6a-src.patch), [`measure-fast6a.sh`](scripts/measure-fast6a.sh),
[summary](9700x/sweep-fast6a/summary.txt)), user cycles:

| unit | `num2` | `fast6` | | instructions | `fast6a` |
| --- | ---: | ---: | ---: | ---: | ---: |
| `metagen_main.c` | 43.72 M | 43.26 M | -1.05% | +0.22% | -0.98% |
| `raddbg_server_main.c` | 49.61 M | 49.20 M | -0.83% | +0.22% | -0.51% |
| `radbin_main.c` | 78.01 M | 77.40 M | -0.78% | +0.22% | -0.54% |
| `lnk.c` | 95.73 M | 94.93 M | -0.84% | +0.23% | -0.49% |
| `raddbg_main.c` | 275.35 M | 266.13 M | -3.35% | +0.31% | -3.10% |
| the five | 618.38 M | 603.74 M | -2.37% | | -2.09% |
| Zydis alone | 75.96 M | 72.83 M | -4.12% | +0.57% | -3.69% |
| `sqlite3.c` | 66.88 M | 66.70 M | -0.27% | +0.19% | -0.34% |

(`fast6a`'s column is its own sweep against `num2`.) The same fetch in the general block loop and in the scan of
skipped groups (`fast7`, [`fast7-src.patch`](scripts/fast7-src.patch), against `fast6`:
[summary](9700x/sweep-fast7/summary.txt)) measured +0.12% on the five: those loops are slower than the stream. Every
unit's object is one hash from both builds of each sweep.

## The names' distance

The name lookups make a name's hash and fetch its pair of slots 8 names before its lookup
(`BUSTER_FRONT_NAMES_AHEAD`). With `fast6`, 16 names ahead ([`ahead16-src.patch`](scripts/ahead16-src.patch)) and 4
([`ahead4-src.patch`](scripts/ahead4-src.patch)) against 8 ([`measure-dist.sh`](scripts/measure-dist.sh),
[summary](9700x/sweep-dist/summary.txt)), user cycles: 16 ahead -0.03% on the five (`raddbg_main.c` +0.18%, Zydis alone
-0.45%, `sqlite3.c` -0.24%), 4 ahead +0.60% (every unit slower, 0.4 to 0.9%). The distance stays 8.

## Tests

- **Objects** (Develop builds, local, round 21's [`obj-local.sh`](../tape-rad-lexer-3743-2026-12-02/scripts/obj-local.sh)):
  every RAD unit, Zydis alone and `sqlite3.c`, plain and `-g`, the same bytes as main's compiler (`lnk.c` prints
  `__TIME__`: one of its compares straddled a second, and three more were the same).
- **test-tape** passes ([local/test-tape-r24.log](local/test-tape-r24.log)).
- **Fuzzing** with round 21's lexer fuzzers against main's compiler: seeds 340 and 341, 3,000 units, none different
  ([local](local/)).
- **Faults** ([`plant_r24.py`](scripts/plant_r24.py), [`faults_r24.sh`](scripts/faults_r24.sh),
  [local/faults-r24.log](local/faults-r24.log)): a block's places 17 to 32 left unwritten (Q1) fails both fuzzers;
  places 33 to 48 written only past 48 (Q2) passes them (a block with more than 32 places is rare) and hangs
  test-tape, killed at 25 minutes (the tree without it passes in four).

## The pull request's tree

CI's own step on the 9700X ([9700x/count-fast6.log](9700x/count-fast6.log)) reads 158,027,643 tape instructions for
`sqlite3.c` (`num2` 157,736,566, +0.18%), inside the band of round 21's 158,127,280. The instrumented count with rounds 21,
22 and 24 moves +0.406% against main ([local/compile-count-r24b.log](local/compile-count-r24b.log)), stated as +0.41;
`check-call-graph` passes.
