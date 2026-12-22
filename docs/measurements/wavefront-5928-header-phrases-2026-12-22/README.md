# Header declarations by the phrase in front of their name (buster#5928, 2026-12-22)

Ryzen 7 9700X, CPU 2, clang 23.1.4. Part of [buster#4961](https://github.com/buster14a/buster/issues/4961); answers
[buster#5928](https://github.com/buster14a/buster/issues/5928): what do header declarations cost, and can ordinary ones
be bound for less?

**Answer: 1.3% of a cold compile, on average.** Over eight code placements the head is 0.9871 of main (`e54ca6b4`), and
faster at each one (0.986 to 0.989). musl's batch gains 3.5%, Lua's 3.4%, `radbin` 1.0%, `lnk` 0.7%; `sqlite3.c`, `shell.c`
and `raddbg` have few header declarations and gain 0.1% to 0.2%, within the noise. All 1,374 objects are byte-identical.

| pad | `sqlite3.c` | `shell.c` | `radbin` | `lnk` | Lua | musl | `raddbg` | mean |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 0 (shipping) | 0.9971 | 0.9977 | 0.9923 | 0.9925 | 0.9666 | 0.9601 | 0.9956 | 0.9860 |
| mean of eight | 0.9993 | 0.9983 | 0.9901 | 0.9935 | 0.9658 | 0.9647 | 0.9981 | **0.9871** |
| slowest | 1.0012 | 1.0016 | 0.9923 | 0.9975 | 0.9733 | 0.9699 | 1.0004 | 0.9894 |

[`sweep.txt`](sweep.txt) has every pad and the times, [`pairs/`](pairs) the raw runs.

## What headers cost before

Cycles, instructions and mispredicts around every file-scope declaration, read with `rdpmc`
([`census-main.txt`](census-main.txt)): file scope is 5% (`sqlite3.c`) to 15% (musl) of user cycles, 9.7% on average, and 59%
to 98% of the prototypes that main keeps unparsed are never used.

| declaration | instructions | cycles | mispredicts |
| --- | ---: | ---: | ---: |
| a plain prototype, main's fast path | 340 | 64 to 106 | 0.3 to 1.4 |
| with an attribute list behind it | 690 to 760 | 170 to 210 | 1.0 to 1.4 |
| with anything unusual in front (`hidden int f`, `int (f)`) | 1,250 to 1,500 | 250 to 320 | 1.0 |
| `typedef unsigned long size_t;` | 780 to 830 | 180 to 200 | 1.0 to 1.4 |
| an object, mean over musl (most are `extern hidden T x;`) | 3,500 | 1,050 | 7 |
| an unused `static inline` intrinsic | 1,830 | 340 | 0.8 |

## What was built

`c_wavefront_decl_phrase.c`. Headers spell few phrases: the kinds of the tokens in front of a name, with what is bound to the
type's name among them, take 398 values in musl's 1,336 units. The phrase's meaning (type, binding, where the name and the
parameters stand) and an attribute list's are remembered by their tokens, and the declaration is bound without a branch on what
it says: 172 instructions for every common form, 219 with an attribute list behind it ([`instructions.txt`](instructions.txt)).
The guide's section "Header declarations are read by the phrase in front of their name" describes it.

## How it got there

[`versions.txt`](versions.txt), means of three placements against main `fc7aeebe`:

| version | change | mean |
| --- | --- | ---: |
| 2 | vector steps over the specifiers, position from the reading itself | 0.999 |
| 3 | the declaration's end from the tile's mask | 0.995 |
| 4 | no branch on the spelling, everything computed each time: 432 instructions | **1.004** |
| 5 | the phrase remembered: 283 instructions | 0.997 |
| 6 | positions and masks in the remembered entry: 172 | 0.996 |
| 7 | one short second path in place of a general one | 0.995 |
| 8 | that path only for declarations it can take | 0.989 |
| 9 | the same memo for definitions' parameters | 0.990, and 1.002 of version 8 |
| 10 | `volatile`, tags, arrays, structs; 256 phrases | 0.988 |
| final | lists that outlive a unit, tails hashed whole, on newer main | 0.987 |

- **Version 4 is slower than main with fewer instructions and fewer mispredicts** (musl: -3.1%, -2.5%, +1.7% cycles). At 432
  instructions, one declaration fills the core's 448-entry window, so each one's latency adds up. Branch-free code has to be
  short as well.
- **Instructions were the wrong currency.** Version 6 took 34 M instructions out of musl's 315 M and 1.9 M cycles out of
  116 M ([`counters.txt`](counters.txt)). The dispatch slots say why: 35% to 49% of them are empty for want of instructions,
  27% to 33% retire one. Mispredicts and the recovery after them set the pace, and those had hardly changed.
- **A path that fails must fail fast.** Up to version 7 the second path was tried for every struct, enum and definition. In
  version 6 that took 114 to 180 cycles and up to 2.4 mispredicts each time, 1.4% of `sqlite3.c`. A three-comparison filter
  was worth 0.5% on average.
- **Removing mispredicts from one place can move them.** Version 9 read a definition's parameters by phrase and took file scope
  on `sqlite3.c` from about 27 K sampled mispredicts (version 3) to 17 K. The exact count of the whole compile did not move (641 K against
  638 K), nor did its time. It was not kept.
- **Direct-mapped memos collide.** With 128 entries musl learned the same phrases 6,045 times over;
  [`table-shapes.txt`](table-shapes.txt) has the simulation that chose 256.

## Correctness

- Objects identical on all seven corpora for every version, on the 9700X and in a container.
- `scripts/fuzz.py` writes files of random declarations, definitions, prototypes, objects and uses, a third of them broken;
  both compilers must agree on the object, the exit status and the message. `fuzzb.py` does it six files to a process. The
  final code differs on none of 4,000 files and 220 batches. On the way they found three bugs: the last of two visibility
  lists did not win, a list behind an object's name hid the name, and a string in front of a declaration read as `short` (the
  keyword table was indexed with a kind's low six bits). A fourth, `always_inline` together with a visibility counted as
  harmless, showed in review; the generator found it once its prototypes before definitions carried lists too.
- Planted faults: six of six in the definition path were caught, three of them only after the generator learned to write
  parameter lists of plain types and arguments that need converting.
- `wf_gates` on the final head: all ten gates and MSan.
- After review: every name's binding, type extras, symbol and waiting parameters are the same with the phrase path on and off,
  425,000 names over the seven corpora ([`metadata.txt`](metadata.txt)). The tree merged with buster#5924 and buster#5944, which
  change declarator reading, passes all gates, has the same metadata and objects, and is 0.988 of the same tree without this
  change over three placements ([`combined.txt`](combined.txt)). `wf_test_decl_phrase_parity` in `buster-wf --test` keeps the
  comparison in the tree; `scripts/mutt.py` has the ten faults planted against it, all caught.

## Files

[`census-new.txt`](census-new.txt) is the census of version 10. `scripts/` has what ran: `pair.sh` and `sweep.py` (the
sweep, with `cbuild8.sh`), `fsk_make.py` with `fsk.h` (the census), `coldtop.sh` (dispatch slots), `occ.sh` with
`missites.py` (mispredicts by line, from precise IBS samples), `step2.py` and `steprun.py` (instructions by single steps),
`simcache.c` (the table's shape), and the generators.
