# The identifier table's hash and growth: the RAD Debugger's units on the 9700X

[buster#3914](https://github.com/buster14a/buster/pull/3914) folds a name's bytes 16 to 31 into the identifier table's hash and lets the tape path's lexer compare names of up to 80 bytes itself, so that Zydis's names that share their first 16 bytes no longer chain in one place; and it populates a grown table's pages in one call. Over eight code placements the RAD Debugger's five units compile in 133.57 ms where they took 139.68 (-4.4%), every object the same bytes.

The units are the frozen bundle of [tape-rad-9700x-2026-12-01](../tape-rad-9700x-2026-12-01/) (raddebugger `5b0d5f6`), compiled from `raddebugger/build` with its `options.sh`. "Before" (`lazy`, `lazy3`) is the tree of [buster#3911](https://github.com/buster14a/buster/pull/3911) ([its record](../tape-rad-lazy-3743-2026-12-01/)); `ids` is that tree with the grown tables populated; `ids2` adds the fold and the lexer's compare to 80 bytes, the change as it goes; `ids3` is `ids2` with the fold made of two independent 16-byte loads, measured and not taken. Release builds for `znver5`, timed under the 9700X's lock on CPU 2.

## What the table cost

- **Names that share their first 16 bytes.** Zydis, which `raddbg_main.c` includes (11.9 MB, a quarter of that unit), has 16,475 names, and those that share their first 16 bytes and length make groups of up to 159 (`ZYDIS_MNEMONIC_V` and 8 more bytes): each group hashed to one place, and a lookup walked the group's slots in `tape_intern_slot`, a `memcmp` a step. A profile of Zydis alone (a unit of its two files with RAD's flags, [`zydis-profile`](9700x/zydis-profile/)) had `tape_intern_slot` and `memcmp` at 10% of its 103.7 M user cycles. [The counts](counts/lookups.txt): of `raddbg_main.c`'s 1,185,741 lookups by the lexer, 198,479 left it, 48,661 for new names.
- **A grown table's pages.** Every unit grows the table from 8,192 slots three times (`raddbg_main.c` four), and the rehash read each fresh slot before writing it: two faults a page. [Faults by the function that took them](9700x/faults-by-function/) (after the first part): the rest of a unit's faults are the front's heap (headers read into it, tables copied as they grow) and the generator's tables.

## On the 9700X

**The change as it goes**, `lazy` against `ids2` ([default placement](9700x/ab-ids2/), three builds in turn, twelve rounds; [eight placements](9700x/sweep-final4/), five rounds each, each figure the mean of the placements' medians):

| unit | default placement, before | after | | eight placements, before | after | |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `metagen_main.c` | 11.60 ms | 11.06 ms | -4.7% | 11.62 ms | 10.96 ms | -5.7% |
| `raddbg_server_main.c` | 13.04 ms | 12.45 ms | -4.6% | 13.10 ms | 12.45 ms | -4.9% |
| `radbin_main.c` | 20.29 ms | 19.62 ms | -3.3% | 20.33 ms | 19.54 ms | -3.9% |
| `lnk.c` | 23.45 ms | 22.86 ms | -2.5% | 23.51 ms | 22.85 ms | -2.8% |
| `raddbg_main.c` | 71.25 ms | 68.17 ms | -4.3% | 71.13 ms | 67.77 ms | -4.7% |
| the five | 139.62 ms | 134.14 ms | -3.9% | 139.68 ms | 133.57 ms | -4.4% |
| `sqlite3.c` | 13.34 ms | 13.51 ms | +1.3% | 13.48 ms | 13.53 ms | +0.4% |

User cycles over the eight placements: the five units 686.36 M to 656.22 M (-4.4%). `sqlite3.c`: 162.90 M instructions to 162.70 M (-0.12%), user cycles 68.17 M to 68.52 M (+0.5%).

**The parts:**

- **The grown tables populated** (`ids`): [default placement](9700x/ab-ids/) the five units -1.2%, [eight placements](9700x/sweep-ids/) -1.5%; page faults `metagen_main.c` 2,532 to 1,124, `raddbg_main.c` 7,556 to 4,612; `lnk.c`'s didn't change (its main file is large enough for the table's spans to be of huge pages). The `<immintrin.h>` unit 19.11 M user cycles to 18.76 M ([tiny-ids](9700x/tiny-ids/)).
- **The fold and the lexer's compare** (`ids2` against `ids`, [eight placements](9700x/sweep-ids2/)): the five units -3.2% in time and -3.6% in user cycles; `raddbg_main.c` -2.8% to -4.7% at every placement; `sqlite3.c` +0.5% user cycles, positive at six placements of eight. Zydis alone 103.6 M to 94.0 M user cycles ([tiny-ids2](9700x/tiny-ids2/)).
- **Two loads in place of the extract** (`ids3` against `ids2`, [default placement](9700x/ab-ids3/), [eight placements](9700x/sweep-ids3/)): the five units -0.2%, `sqlite3.c`'s user cycles the same (+0.03%) and 1 M more instructions (+0.6%), so it wasn't taken: `sqlite3.c`'s +0.5% isn't the extract's latency. The eight placements move the unit's code in steps of 16 bytes and leave the lexer's loop where it lies within them, so a change of the loop's own layout isn't averaged out.

**The objects are the same**: every run compiles each unit by every build first and hashes the objects (`objects.txt`); all agree but `lnk.c`'s across rounds, which embeds `__TIME__`. The five units' `-g` objects and `sqlite3.c`'s were compared apart, in a cloud container: the same.

## Tests

- `test-tape`'s "names that share their first 16, 32 or 64 bytes" ([its source](scripts/names.c)): forty enumerators of 19 bytes with the same first 16, and pairs of 32, 33, 49, 64, 80, 81 and 100 bytes, each pair the same but for its last two bytes.
- `test-tape`'s "a table of names that share their first 16 bytes, grown while they are made" ([its source](scripts/grow2.c)): six thousand enumerators of 26 bytes with the same first 16, pasted by macros, the table growing while they are made; sixty of them looked up by the lexer after.
- **Faults** ([`faults-ids.sh`](scripts/faults-ids.sh)): six planted in turn, each built and run against `test-tape`; [all six fail it](faults/faults.txt). [The first campaign](faults/faults-first.txt), before the grown table's program looked up sixty names (it looked up four), missed the near probe without the rest's compare, and two faults didn't build as written.

## Files

- `9700x/`: each comparison's runs (`runs.tsv`, `objects.txt`, the host's state, `summary.txt`), the small units' `perf stat` and profiles (`tiny-*`: Zydis alone, `<immintrin.h>` alone, an empty unit), Zydis's profile, and page faults by function.
- `counts/`: the lexer's lookups by the name's length, before and after, and the table's grows.
- `scripts/`: what ran, the throwaway counting patches, the variant patch, and the test programs' sources.
