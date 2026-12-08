# The linker's references: a block's other symbols by masks, the one-at-a-time loop gone (#3454)

2026-12-08. [buster14a/buster#3454](https://github.com/buster14a/buster/issues/3454), Phase D of
[#2924](https://github.com/buster14a/buster/issues/2924): `executable_resolve` (`executable_impl.c`) gives each symbol
its reference and GOT slot, 16 symbols a block. Since the
[2026-12-06 record](../executable-references-3454-2026-12-06) a block's symbols in atoms that aren't thread-local have
theirs in vectors whatever the block's others are, and the others (thread-local, absolute, weak and defined nowhere,
an IFUNC, one of the linker's names) went one at a time, through `executable_resolve_others` and
`executable_reference`. This record gates on the 9700X a pass that resolves a block with any such symbol by masks of
what its symbols are, and removes the loop. It is at least as fast as the loop in every row measured: 73 rows of the
pass alone and the symbols' phase of 32 links.

## The route's reach

The earlier record's census counts it (`../executable-references-3454-2026-12-06/census`, last column of its table):
the loop took 9 symbols of a dynamic `hello`, 87 to 106 of a dynamic Lua and `sqlite3` shell, and 112 to 147 of the
static links, in a fifth of a static link's blocks. After this change the only symbols that go one at a time are the
linker's own names (and a symbol that fails the link), in the cold call `executable_resolve_rare`; each name's lookup
is a vector's. The real links below have 2 of them as dynamic PIEs and shared libraries, 10 as static executables
and 11 as static PIEs (`links-bytes/linker-names-count.txt`: the linker's names in each output's symbol table, by `nm`); the table has 20.

## The change

`patches/pr.patch` (against main `1c68f218`; `patches/rh16.patch` is the same code against `4c93cc9e`, whose tree is
main's, without the last comments and guide text):

- `executable_resolve_symbols`: the blocks' loop, a function of its own, for `executable_resolve` and for the
  benchmark's rows. A block of plain symbols alone goes to `executable_resolve_plain` as before, its branch marked as
  the expected one.
- `executable_resolve_mixed`, inlined in the loop: every lane's value plus its atom's address; a thread-local atom's
  lanes less the TLS block's end; for the lanes without an atom, the sources and flags loaded under their mask, an
  absolute one's value less the base (and its range test), 0 less the base for a weak one defined nowhere; a stub's
  symbol's reference kept; one masked store; then the stubs and GOT slots a lane at a time, as the plain block's are.
- `executable_resolve_rare`, cold and out of line: the lanes that are none of those. One of the linker's names gets
  its value (`executable_linker_value`), any other fails the link. The call's four masks travel in one 64-bit word.
- `executable_linker_index`: a name's first 32 bytes against the linker's 20 names, two a vector, in ten compares,
  in place of a `strlen` and a `memcmp` a name.
- A `__tls_get_addr` defined as an absolute symbol or in a thread-local atom is now as any other symbol. The loop
  gave it no reference (its test was the symbol's id alone), so that an `ABS64` to an absolute one held the base
  and not the value. Planted faults found this (below); the blocks test has three fixtures of it.
- `benchmark-executable --only references`: `executable_resolve_symbols` over 4,096 symbols made by hand, in 73 rows:
  blocks of plain symbols, and blocks with 1, 2, 3, 4, 8 or 16 symbols of one other kind (or a static runtime's mix),
  in every block or in one block of four, by the nanoseconds a block, with the sum of what the pass wrote.

## Method

`scripts/mkr.sh` builds a variant on the 9700X (Release, `-march=native`, the PR's toolchain) at five code placements
(the binary as built, and four with 64, 448, 1,024 and 2,560 bytes of padding before the unit, so that a row's
placement isn't one build's accident; all four are multiples of a cache line, so they move the code between lines
and pages, not within a line). `scripts/gater.sh GATE 3 rb1 HEAD` runs `benchmark-executable --only references` by
base and head at each placement, three rounds, the order turning, pinned to CPU 2, each run its own hold of
`exclusive.sh`: 15 pairs a row. `scripts/rsum.py` prints each row's medians, their ratio, the range of the pairs'
ratios and of the placements' medians' ratios, and checks that every run printed the same sums. `scripts/linkr.sh
OUT ROUNDS VARIANT...` runs `benchmark-executable --only dynamic|static|static-pie|shared` (32 links of 1, 64, 2,000
and 180,000 workers, one lane) the same way; `scripts/table.py` prints the symbols' phase and the whole write of each.

The base, `rb1` (`patches/rb1.patch`), is main with its loop moved as it is into `executable_resolve_symbols`
(inlined in `executable_resolve`) and the benchmark's rows: main's code, measurable by the same rows.

## The result: `rh16`, the PR's code

`gates/grh16-summary.txt` (the runs: `grh16/` in `gates/raw.tar.xz`), ns a block, the one-at-a-time loop first:

| Other symbols in the block | 1, every block | 2 | 4 | 8 | 16 | 1, one block in four | 4 | 16 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Thread-local | 19.1 to 14.2 (0.743) | 0.645 | 0.517 | 0.397 | 45.5 to 14.5 (0.319) | 13.2 to 12.0 (0.911) | 0.800 | 0.621 |
| Weak, defined nowhere | 18.6 to 16.0 (0.859) | 0.753 | 0.628 | 0.458 | 43.8 to 15.7 (0.359) | 13.2 to 12.6 (0.956) | 0.863 | 0.653 |
| Absolute | 19.0 to 16.3 (0.861) | 0.759 | 0.610 | 0.454 | 46.4 to 16.1 (0.347) | 13.2 to 12.6 (0.958) | 0.860 | 0.638 |
| IFUNC | 18.5 to 14.2 (0.764) | 0.692 | 0.585 | 0.410 | 39.5 to 13.1 (0.333) | 13.1 to 12.0 (0.912) | 0.813 | 0.646 |
| The linker's names | 57.5 to 38.5 (0.670) | 0.565 | 0.567 | 0.527 | 608.4 to 306.7 (0.504) | 23.0 to 18.5 (0.805) | 0.611 | 0.530 |
| A static runtime's mix | 21.0 to 16.7 (0.795) | 0.725 | 0.619 | 0.503 | 78.7 to 38.1 (0.484) | 13.1 to 12.4 (0.952) | 0.838 | 0.646 |

All 72 rows with another symbol are between 0.319 and 0.958, with every placement's median and every pair below 1
(the widest pair, 0.970, is the absolute row's of one block in four).

The row of plain blocks alone reads 11.736 to 11.386 (0.970), with pairs from 0.640 to 1.439. That row has two modes
from one run to the next by either build, about 11.7 and about 17 ns a block (`gates/plain-row-modes.txt`,
`scripts/modes.py`): base, 10 runs under 14 ns with a median of 11.706 and 5 above with 17.198; head, 11 with 11.332
and 4 with 16.682. A pair of runs in different modes reads about 0.66 or 1.43 whatever the code is. Within each mode the
head is faster (0.968 and 0.970). The gates `grh12` to `grh17` all show the two modes, with the head's median under
the base's in each; what puts a run in one mode or the other is not found
([buster#4481](https://github.com/buster14a/buster/issues/4481)).

The links, `links/lrh17-rh16.table.txt` (the runs: `lrh17/` in `links/raw.tar.xz`, five rounds): the symbols' phase is between 0.469 and 1.000
of the base's in all 32, none above it.

| Link | Symbols' phase, us, base | head | Ratio |
| --- | ---: | ---: | ---: |
| Dynamic PIE, 1 / 64 / 2,000 / 180,000 workers | 0.5 / 0.5 / 2.1 / 189.8 | 0.4 / 0.5 / 1.9 / 186.0 | 0.800 / 1.000 / 0.905 / 0.980 |
| with a control probe each | 0.5 / 0.7 / 4.9 / 520.6 | 0.4 / 0.6 / 4.6 / 513.0 | 0.800 / 0.857 / 0.939 / 0.985 |
| with a general-dynamic TLS probe each | 0.5 / 0.9 / 11.3 / 1,082.6 | 0.4 / 0.6 / 5.3 / 565.2 | 0.800 / 0.667 / 0.469 / 0.522 |
| with a local-dynamic TLS probe each | 0.5 / 0.9 / 11.3 / 1,087.3 | 0.4 / 0.6 / 5.4 / 572.2 | 0.800 / 0.667 / 0.478 / 0.526 |
| with an imported general-dynamic TLS probe each | 0.5 / 0.9 / 11.3 / 1,083.1 | 0.4 / 0.6 / 5.4 / 568.4 | 0.800 / 0.667 / 0.478 / 0.525 |
| Static executable | 3.5 / 3.5 / 4.9 / 200.1 | 3.1 / 3.1 / 4.4 / 193.8 | 0.886 / 0.886 / 0.898 / 0.969 |
| Static PIE | 3.7 / 3.6 / 5.1 / 201.8 | 3.3 / 3.2 / 4.6 / 199.6 | 0.892 / 0.889 / 0.902 / 0.989 |
| Shared library | 0.5 / 0.7 / 5.2 / 603.2 | 0.4 / 0.6 / 5.0 / 591.6 | 0.800 / 0.857 / 0.962 / 0.981 |

The whole write of each link is between 0.960 and 1.007 of the base's (the table's last columns): the phase is 2 to
9% of a write.

Main (`1c68f218`) and the head write the same bytes for `hello`, the `sqlite3` shell (3.50.4) and Lua 5.4.8 as dynamic
PIEs, static executables and static PIEs, and for `sqlite3.c` and Lua's library units as shared libraries: 11 files
(`links-bytes/cmp.sh`, `links-bytes/main.sha256`, `links-bytes/head.sha256`; Develop builds in the session's
container against glibc 2.39; the static ones run).

## The forms tried, and what each lost

The plain block's path is the hard part. Its instructions are the same in every form below (`asm/`: the loops of
`rb1`'s `executable_resolve` and `rh12`'s `executable_resolve_symbols`, compared one instruction at a time for the
gathers, the store, the slots' loop and the stubs' loop); what changes is where the compiler puts them and what it
keeps in registers around them, and the 180,000-worker links move by 2 to 10% with that.

| Form | What it is | References' rows above 1 (a placement's median) | Symbols' phase of the links | Above 1 |
| --- | --- | --- | --- | ---: |
| `rh1`, `rh2`, `rh3` (`gr1` to `gr3`, `lr1`) | the first forms, the mixed block a call from the loop; `rh2` reads the sources and flags only where a block has a symbol without an atom; `rh3` takes the slots' values from the vector's lanes | 11, 10, 11: the rows of one other symbol a block (1.01 to 1.11) | `rh1`: 0.596 to 1.025 | 4 of 32 |
| `rh4` (`gr4`) | the mixed block a call from the loop; names and failures by cold calls in its middle | 6: absolute and weak, one a block (1.005 to 1.021), and a placement each of plain blocks and the mix | | |
| `rh5` (`gr5`) | as `rh4`, the rare kinds in one cold call after the block's body | 14: the names' rows (0.99 to 1.044), absolute one in four (1.010), a placement of weak one in four | | |
| `rh6` (`gr6`) | as `rh5`, the mixed block inlined in the loop | 5: four of the names' rows (0.986 to 1.031), plain blocks by its modes | | |
| `rh7` (`gr7`, `lr2`) | as `rh6`, the names' references a vector's lanes, stored once | 8: seven of the names' rows (0.973 to 1.019), plain blocks by its modes | 0.482 to 1.020; shared 1.019 and 1.017 | 6 of 32 |
| `rh8`, `rh9`, `rh10` (`gr8` to `gr10`) | `rh7` with the rare call not cold; its masks in one word, cold; and not cold | 6, 13, 13: the names' rows (0.993 to 1.002; 1.010 to 1.045; 1.000 to 1.031), plain blocks by its modes | | |
| `rh11` (`gr11`, `lr3`) | as `rh9`, the names by `executable_linker_index` | 1: plain blocks (1.013) | 0.478 to 1.097; shared 1.077 and 1.097 | 2 of 32 |
| `rh12` (`grh12`, `lrh12`) | as `rh11`, the loop a function of its own | 0 | 0.496 to 1.068; shared 1.058 and 1.068, dynamic 180,000 1.022 | 6 of 32 |
| `rh13` (`grh13`, `lrh13`, and again in `lrh15`) | as `rh12`, the plain block's branch expected | 1: plain blocks, by its modes | 0.491 to 1.020 (0.482 to 1.020); shared 2,000 5.1 to 5.2 us both times | 1 (1) of 32 |
| `rh14` (`grh14`, `lrh14`) | as `rh11`, the mixed block a call | 2: absolute one in four (1.014), plain blocks by modes | 0.526 to 1.054; dynamic 180,000 1.054 | 3 of 32 |
| `rh15` (`grh15`, `lrh15`) | as `rh13`, a plain block's stubs written before the references' store | 2: absolute one in four (a placement at 1.004), plain blocks by modes | 0.504 to 1.026; shared 0.902 and 0.913, dynamic 180,000 1.026 | 1 of 32 |
| `rh16` (`grh16`, `lrh17`) | as `rh13`, a defined `__tls_get_addr` as any other symbol, the stub's term dropped: the PR | 1: plain blocks, by its modes (above) | 0.469 to 1.000 | 0 of 32 |
| `rh17` (`grh17`, `lrh17`) | as `rh16`, the stubs before the store in a branch marked unexpected | 1: plain blocks by modes | 0.496 to 1.016; shared 180,000 1.016, dynamic 180,000 1.014 | 2 of 32 |

A row counts as above 1 when any placement's median is (`rsum.py`'s mark), so a row whose median of all 15 pairs is
under 1 can be in the count.

What the rows say:

- **Called or inlined.** As a call (`rh4`, `rh5`, `rh14`), the mixed block left the row of one absolute symbol in one
  block of four at 1.021, 1.010 and 1.014 of the loop this replaces. Inlined, that row is at 0.958 to 0.990 in the
  eleven gates from `gr6` on that have it so.
- **The names.** With `strlen` and `memcmp` a name against 20 names, the names' rows followed the code's layout by
  3 to 5% either way while the lookup was the same code on both sides (`gr5` to `gr10`). The base's profile of the
  row of one name a block (`profiles/pr2`): `executable_linker_value` 31.3% of the samples, `__strlen_evex512` 19.2%,
  `__memcmp_evex_movbe` 4.1%. `executable_linker_index` took the rows to 0.50 to 0.80 (`gr11` and after). Each further
  name in a block costs about 18 ns (16 names: 306.7 ns a block), and `executable_linker_value` computes all 20
  values for each name ([buster#4482](https://github.com/buster14a/buster/issues/4482)).
- **Where the loop is.** With the mixed block inlined and the loop in `executable_resolve`'s body (`rh11`), a shared
  library of 180,000 workers read 1.077 to 1.097; with the loop a function of its own, 1.058 to 1.068 (`rh12`); with
  the plain block's branch expected as well, 0.990 to 0.995 (`rh13`, twice) and 0.981 (`rh16`). The counters of that
  link by `rb1` and `rh12` (`profiles/sh1`, three runs each of `--only shared`): the same instructions within
  0.02% (10,109 M and 10,112 M), the same mispredicted branches (4.44 to 4.60 M and 4.41 to 4.51 M), 1% more
  cycles (2,503 M and 2,527 M).
- **The stubs before the store** (`rh15`): a shared library's stubs each load their symbol's reference from the
  block the masked store has just written (with a mask of zeros, for a block of preemptible definitions), and wait
  for it. Writing the stubs first took the shared libraries' phase to 0.90 to 0.91, 5.1 to 4.6 us and 604.5 to 552.1.
  But the same build's links of plain blocks without stubs read 1.02 to 1.04 of `rh13`'s (`links/lrh15-13v15.table.txt`),
  and with the stubs' loop out of the way in an unexpected branch (`rh17`) the gain was gone (612.6 us). Not in the
  PR; [buster#4480](https://github.com/buster14a/buster/issues/4480) has it.

## What was thought and wasn't so

- **The reload after the masked store.** In the profiles of the rows with one other symbol a block (`profiles/pr1`)
  one address has 76 to 79% of a row's samples by the base and 48 to 62% by `rh4`: the instruction after the
  reload of `reference_of[symbol]` that follows the block's 64-byte masked store. Forms without the reload (`gr3`:
  `rb2` and `rh3`, the slots' values from the vector's lanes and the stubs' references read before the store) read as
  with it: `rb2` between 0.97 and 1.025 of `rb1` in every row, `rh3` as `rh2` (absolute, one a block: 1.112 and
  1.098). The samples mark where the pipeline waits, not what makes it wait.
- **A scalar store a name serializes the lookups** (`rh7`): building the names' references in a vector and storing
  once changed nothing (`gr7` against `gr6`).
- **The shared libraries' rise is the stubs' loop's exit mispredicted**: the counts are the same (above).
- **`lr2`'s slower chunks' phase of the 180,000-worker static link** (in place, 7,757 to 7,851 us by `rb1` and
  8,554 to 8,665 by `rh7`, in `lr2`'s runs): `profiles/ck1` ran that link by both builds at the five placements, two rounds: the
  chunks' phase 7,512 to 7,759 us by `rb1` and 7,525 to 7,663 by `rh7`, and the next links' gate (`lr3`) had the
  link's whole write at 1.003. The machine's, not the code's.

## Instructions

`profiles/pr3` (one row at a time, `BUSTER_TEST_REFERENCES_ROW` of `scripts/prof.patch`; 400 repeats of the
4,096-symbol pass; `rb1` and `rh11`, whose blocks' bodies are the PR's but for `rh16`'s two changes): instructions and cycles in user mode.

| Row | Instructions, base | head | Cycles, base | head |
| --- | ---: | ---: | ---: | ---: |
| Plain blocks | 2,325.8 M | 2,252.6 M | 1,195 M (1,203 M) | 1,277 M (1,199 M) |
| One thread-local a block | 5,289.4 M | 3,641.3 M | 1,936 M | 1,401 M |
| One weak, defined nowhere | 5,319.3 M | 4,414.7 M | 1,919 M | 1,677 M |
| One absolute | 5,319.4 M | 4,685.0 M | 1,890 M | 1,721 M |
| One of the linker's names | 20,259.3 M | 14,810.9 M | 5,689 M | 3,769 M |

(The second cycles' figure of the plain row is `profiles/pr3b`, the same runs again: the head's two readings are
6.5% apart with the same instructions.)

## Planted faults

`scripts/mut16.py` plants one of 75 faults in the PR's `executable_impl.c` (`scripts/mut3.sh`: a Develop build, then
`test-executable`, `test-static --cross-check`, `test-dynamic --cross-check` and `test-link`; a fault is caught when
a suite fails). `faults/` has each fault's exit statuses.

The first run (`mut16a.status`, the even faults, and `mut16b.status`, the odd ones) had the commit's code with the
test as it then was: 66 caught, 5 passed by every suite, and 4 that did not build as written (a deleted term left a
variable unused, an error in this build). Those nine:

| Fault | First run | What it took | Then (`mut16c.status`, `mut16d.status`) |
| --- | --- | --- | --- |
| 43: a `__tls_get_addr` in a thread-local atom refers to nothing where the block has a symbol without an atom | passed | the fixture's block had no symbol without an atom, so it never read the sources: an absolute symbol beside it | caught by `test-executable` |
| 59, 65, 73: the names' call without the block's thread-local lanes, or without the library's TLS block's size | passed | no fixture had a thread-local reference to one of the linker's names: `_end` so, with a GOT slot, in a static executable and in a shared library | caught by `test-executable` |
| 16: far addresses ignored in a mixed block's GOT slots | did not build | written to build; then it passed: this PR's fixture's symbol "past 2 GiB", in a 64-byte atom after 2 GiB of `.bss`, was placed before them by the layout, at 0x403298, and only `_end` was far. The symbol is now at the large atom's end | caught by `test-executable` |
| 35: an IFUNC's slot never holds its stub's address | did not build | written to build | caught by `test-static --cross-check` |
| 53: a `__tls_get_addr` defined nowhere is resolved by its source, as another symbol is | did not build | written to build | caught by `test-static --cross-check` |
| 68: a linker's name's row matches a name of another length | did not build | written to build | caught by `test-executable` |
| 61: the lanes' absolute bounds taken with no absolute symbol | passed | nothing: the fault changes no output. With no absolute symbol a lane's bounds become INT32_MAX and INT32_MIN where they were INT64_MAX and INT64_MIN, and their one reader takes the lower of the lowest and minus the base and the higher of the highest and the image's size | equivalent |

So 74 of the 75 are caught by the PR's test, and one changes nothing. The first 66 ran against the test before these
fixtures, which only adds checks but for that symbol's place.

An earlier run of 63 faults on `rh7`'s source found four that every suite passed, and each was the code's or the
tests' to fix:

- No preemptible absolute definitions (`preempted` without the absolute lanes): no fixture had a shared library that
  exports an absolute symbol. The blocks test now writes one and checks that its GOT slot holds 0, for the loader.
- A stub's symbol keeps the stub's reference whatever its kind: the loop excluded thread-local and absolute symbols
  with stubs, which no link reaches: `link_check` refuses a call to a thread-local symbol, and a shared library's
  relocation check (`EXECUTABLE_CAUSE_RELOCATION_ABSOLUTE`, in the layout's phase) a call to an absolute definition.
  The term is gone, and the blocks test checks the second refusal.
- A thread-local or an absolute `__tls_get_addr` keeps its reference: these two faults were fixes. The loop gave
  the symbol nothing whenever its id was the relaxed one's, defined or not; `ExecutableRuntime.tls_get_addr`'s
  contract is that a definition keeps its ordinary references. A probe of main: an `ABS64` to an absolute
  `__tls_get_addr` of value base + 0x1000 held the base in a static executable, and 0 in a dynamic PIE. The PR
  resolves a defined one as any other symbol; three fixtures check it.

The blocks test: 1,205 checks (1,198 before the last three fixtures' changes).

## Files

- `patches/`: `rb1` (the base), `rb2`, the forms gated (`rh1` to `rh17`), `pr.patch` (the PR's commit).
- `scripts/`: `mkr.sh`, `gater.sh`, `rsum.py`, `modes.py`, `linkr.sh`, `table.py`, `chunkr.sh`, `profr.sh`,
  `sharedr.sh`, `prof.patch`, `zasm.py` (the unit's assembly for `-march=znver5`), `mut16.py`, `mut3.sh`.
- `gates/`: each references' gate's summary (`gr1` to `gr11`, `grh12` to `grh17`), `plain-row-modes.txt`, and every
  run's output in `raw.tar.xz` (570 entries, a directory a gate; `rsum.py GATE BASE HEAD` from where it is unpacked
  makes a summary again).
- `links/`: each links' gate's table (`lr1` to `lr3`, `lrh12` to `lrh17`) and every run's output in `raw.tar.xz`
  (313 entries; `table.py DIR BASE HEAD`).
- `links-bytes/`: the real links' script and SHA-256 by main and by the head.
- `profiles/`: `pr1` (counters and samples of `rb1` and `rh4`), `pr2` (the base's row of one name a block), `pr3`
  and `pr3b` (`rb1` and `rh11`), `sh1` (the shared
  libraries' counters and mispredicted branches' addresses), `ck1` (the chunks' phase check).
- `asm/`: the loops' assembly by `rb1` and `rh12`.
- `faults/`: the planted faults' statuses.
