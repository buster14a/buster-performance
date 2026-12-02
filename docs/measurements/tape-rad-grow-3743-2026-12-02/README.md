# The identifier table's first growth to 65,536 slots, and fetching ahead that paid nothing (the RAD Debugger's units on the 9700X)

buster#3743's twelfth round, on #3950's tree (`eng8`, main 962a5c53f with [`eng8-src.patch`](../tape-rad-engine-3743-2026-12-02/scripts/eng8-src.patch)). Release builds for `znver5`, timed under the 9700X's lock on CPU 2, five rounds (four for the three-way sweep) at each of eight placements ([`bp-ab.sh`, `bp-shifts.sh`, `bp-build.sh`, `ab-sweep.py`](../tape-rad-directives-3743-2026-12-02/scripts/)); every sweep checks that each unit's object is the same bytes from every build.

## Where the front's time was

[`measure-prof10.sh`](scripts/measure-prof10.sh) profiles `eng8` by symbol on three units, each checked to stay on the tape path ([prof10](9700x/prof10/)). (A first form, `measure-prof9.sh`, passed the RAD flags through a `bash -c` string, lost `BUILD_GIT_HASH`'s quotes, and profiled the full pipeline: every unit left the path.) In `metagen_main.c`: `front_lex_text` 22.6%, `front_segment` 7.4% (the directives, `front_directive` inlined), `front_lex_line` 4.1%, `front_engine` 4.1%, `tape_idents_grow` 2.4%, `front_skip` 2.4%, `front_substitute` 2.2%. [`measure-srcline2.sh`](scripts/measure-srcline2.sh) gives the directives' lines ([srcline2](9700x/srcline2/)): spread thinly, the largest the identifier table's probe (`tape_intern_slot`'s first slot load) where a directive's name is looked up.

## The table's growths

A counting build gave each unit's names and growths (`eng8`, the table starting at 8,192 slots for a small main file and doubling at 60% load):

| unit | names | growths | names moved | final slots |
| --- | ---: | ---: | ---: | ---: |
| `metagen_main.c` | 23,373 | 3 | 34,401 | 65,536 |
| `raddbg_server_main.c` | 29,246 | 3 | 34,401 | 65,536 |
| `radbin_main.c` | 34,578 | 3 | 34,401 | 65,536 |
| `lnk.c` | 37,473 | 3 | 34,401 | 65,536 |
| `raddbg_main.c` | 70,772 | 4 | 73,722 | 131,072 |
| `sqlite3.c` | 16,754 | 0 | 0 | 65,536 (its main file's size) |

## Fetching ahead (no gain)

- [sweep-grow1](9700x/sweep-grow1/summary.txt): the growth pipelined (`grow1`: the next block hashed and its new slots fetched while a block is inserted, each long name's tail fetched two blocks ahead behind a test of the slot's length) against `eng8`: `eng8` 0.60% fewer user cycles on the five; 26 K more mispredictions a small unit, the length test's.
- [sweep-grow3](9700x/sweep-grow3/summary.txt): `grow3b` (no tails fetched) and `grow3c` (every slot's tail fetched, no test) against `eng8`: all three within 0.1%.
- [sweep-grow2](9700x/sweep-grow2/summary.txt): a lazy `#define` fetching the slot of the next line's `#define` name (`grow2`, on `grow1`): 0.09% more user cycles on the five, 0.6 M more instructions on a small unit.

## The first growth to 65,536 slots

[sweep-grow4](9700x/sweep-grow4/summary.txt): a table of fewer than 65,536 slots grows to that many at once (`grow4`, [`grow4-src.patch`](scripts/grow4-src.patch), the pull request's change), against `eng8`:

| unit | user cycles, `eng8` | `grow4` | | time | mispredictions |
| --- | ---: | ---: | ---: | ---: | ---: |
| `metagen_main.c` | 48.22 M | 46.60 M | -3.4% | -3.7% | 433.2 K to 402.4 K |
| `raddbg_server_main.c` | 54.90 M | 53.37 M | -2.8% | -2.8% | 505.5 K to 474.2 K |
| `radbin_main.c` | 84.32 M | 82.80 M | -1.8% | -2.1% | 764.8 K to 734.1 K |
| `lnk.c` | 103.79 M | 102.33 M | -1.4% | -1.3% | 1,036.8 K to 1,005.6 K |
| `raddbg_main.c` | 308.14 M | 306.95 M | -0.4% | -0.4% | 2,009.8 K to 1,981.1 K |
| the five | 599.37 M | 592.05 M | -1.2% | -1.3% | |
| `sqlite3.c` | 67.69 M | 67.68 M | 0.0% | 0.0% | |

A unit of eight glibc headers ([`medium.c`](units/medium.c), 40 compiles each, [counters](9700x/medium/)), which grows the table once: `eng8` 4.56 M user cycles, 3.92 M kernel cycles, 423 page faults, 1.55 ms; `grow4` 4.65 M, 3.15 M, 332, 1.43 ms (-7.7%). Its object is the same bytes.

## Files

- [scripts](scripts/): each variant's patch against main 962a5c53f (`grow1-only.patch` is the growth's pipelining alone, against `eng8`), the measurement scripts.
- [9700x](9700x/): the sweeps' `runs.tsv`, `summary.txt`, `objects.txt` and host snapshots, the profiles, the medium unit's counters, the logs.
