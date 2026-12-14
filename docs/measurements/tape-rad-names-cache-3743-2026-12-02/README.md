# A cache of recent names before the identifier table: tried, not taken (the RAD Debugger's units on the 9700X)

buster#3743's twenty-third round, on round 22's tree (`num2`: main 539c558f8 with
[`fast4-src.patch`](../tape-rad-lexer-3743-2026-12-02/scripts/fast4-src.patch) and
[`num2-src.patch`](../tape-rad-numbers-3743-2026-12-02/scripts/num2-src.patch)). Release builds for `znver5`, timed
under the 9700X's lock on CPU 2, five rounds at each of eight placements.

## Why

The name lookups were about 35% of the lexer's cycles in round 21's profile, and 20% of `raddbg_main.c`'s lookups
missed their pair of slots (the walk after it mispredicted); a quarter were names of more than 16 bytes, whose rest is
compared with the table's bytes. A dump of each unit's lookups (hash and length, a census build) simulated a
direct-mapped cache of recent names: with 1,024 entries it would hit 89% of `metagen_main.c`'s 175,373 text lookups, 86%
of `lnk.c`'s 339,338 and 91% of `raddbg_main.c`'s 1,150,869; 98 to 100% of the names are 32 bytes or fewer.

## Two forms

Entries of one cache line (the name's first 32 bytes, its length, its slot's index, the table's generation, bumped
where the table grows), 1,024 of them, at bits 21-30 of the CRC hash the loop already makes 8 names ahead.

- `names1` ([`names1-src.patch`](scripts/names1-src.patch)): every lookup tests its recent entry first (prefetched with
  the pair) and goes the old way only on a miss, filling the entry. Its hit path was about 65 instructions against
  some 70: the hash made 8 names ahead stays, for the misses and for the cache's index.
- `names2` ([`names2-src.patch`](scripts/names2-src.patch)): the old way first; only a long name or one its pair doesn't
  hold tests the entry (prefetched for long names).

## The sweeps

Against `num2` ([`measure-names1.sh`](scripts/measure-names1.sh), [`measure-names2.sh`](scripts/measure-names2.sh);
summaries [names1](9700x/sweep-names1/summary.txt), [names2](9700x/sweep-names2/summary.txt)), user cycles:

| unit | `names1` | `names2` |
| --- | ---: | ---: |
| `metagen_main.c` | +0.61% | +1.33% |
| `raddbg_server_main.c` | +0.64% | +1.17% |
| `radbin_main.c` | -0.37% | +0.83% |
| `lnk.c` | -1.16% | +0.65% |
| `raddbg_main.c` | -1.15% | +0.63% |
| the five | -0.73% | +0.87% |
| Zydis alone | -0.64% | +1.56% |
| `sqlite3.c` | +1.77% | +1.59% |

Every object was the same bytes. `names1` cut mispredictions where names repeat (lnk.c 969 K to 923 K) and cost the
units whose names repeat less; `names2`'s combined branch and per-name prefetch logic added instructions everywhere
(`raddbg_main.c` +12 M). Neither went into a pull request.
