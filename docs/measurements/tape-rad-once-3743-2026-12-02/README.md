# The files with #pragma once listed, and the names hashed first (the RAD Debugger's units on the 9700X)

buster#3743's twenty-sixth round, on #3980's tree (`fast9`: main 539c558f8 with
[`fast4-src.patch`](../tape-rad-lexer-3743-2026-12-02/scripts/fast4-src.patch),
[`num2-src.patch`](../tape-rad-numbers-3743-2026-12-02/scripts/num2-src.patch),
[`fast6-src.patch`](../tape-rad-prefetch-3743-2026-12-02/scripts/fast6-src.patch) and
[`fast9-src.patch`](../tape-rad-comments-3743-2026-12-02/scripts/fast9-src.patch)). Release builds for `znver5`, timed
under the 9700X's lock on CPU 2, ten rounds at each of eight placements.

## Where the cycles were

`fast9`'s profile of the five units ([`prof-fast9.sh`](scripts/prof-fast9.sh), [9700x/prof-fast9](9700x/prof-fast9/)):
`front_lex_text` 13 to 15% of each unit's user cycles, `front_lex_plain` 6 to 8%, `front_segment` (the directives, inlined
in it) 3% of `raddbg_main.c` and 7% of `metagen_main.c`, `tape_cc_refill` (the front's `tape_refill` and `front_resolve`
inlined in it) 4 to 6%. Annotates by line of a build with debug information ([`annot-fast9.sh`](scripts/annot-fast9.sh),
[`annot-refill.sh`](scripts/annot-refill.sh), grouped by the inlined function each line is in with
[`by_function.py`](scripts/by_function.py)):

- In `front_lex_text`, 11 to 12.5% of the samples are on the name lookups' prefetch and the jump after it, and the
  hash's chain (its load, extract and CRC) near them: the lookups wait on the identifier table's lines.
- In `front_segment`, 12% of `metagen_main.c`'s samples are on a lazy `#define`'s lookup in the table (the first load of
  its slot), and 7% of `raddbg_main.c`'s on `front_once_seen`: at every `#include`, once some file has had
  `#pragma once`, a loop over all the unit's files.
- In `tape_cc_refill`, 18% are the copies of the raw tokens to the tape.

A profile of the kernel's cycles ([`kprof.sh`](scripts/kprof.sh), [9700x/kprof](9700x/kprof/); 14% more than the user
cycles on the five units): zeroing anonymous pages at their first touch (`clear_page_erms` 15%) and the faults around it,
mapping the executable's pages, and the headers' opens, reads and closes; nothing one change of the front takes away.

## The changes

Each patch applies to `fast6`'s tree and touches `c_tape_front.c` (and `c_tape_base.c` for the first).

- `r26def` ([`r26def-src.patch`](scripts/r26def-src.patch)): a lazy `#define`'s name hashed and its pair of slots fetched
  as soon as its name ends, the lookup after the line's scan and the parameters taking that hash
  (`tape_intern_slot_hashed`).
- `hash1` ([`hash1-src.patch`](scripts/hash1-src.patch)): `r26def`, and the name lookups' hashes made in a pass of their
  own over the call's names (some 800 a segment), each name's pair of slots fetched there, instead of eight names
  ahead in the lookups' loop.
- `once1` ([`once1-src.patch`](scripts/once1-src.patch)): `hash1`, and the files with `#pragma once` listed as the
  pragma is met, `front_once_seen` looking through them alone.
- `r26pr` ([`r26pr-src.patch`](scripts/r26pr-src.patch)), the pull request's: `once1` without `r26def`.

## The sweeps

User cycles; [`measure-r26b.sh`](scripts/measure-r26b.sh) (`r26def`, `hash1` against `fast9`; `measure-r26.sh`, its first
form, found a folder of an older round where its `def1` tree was to be, and measured nothing),
[`measure-r26c.sh`](scripts/measure-r26c.sh) (`once1` against `fast9` and `hash1`), and
[`measure-r26pr.sh`](scripts/measure-r26pr.sh) (`r26pr` against `fast9`); summaries in [9700x](9700x/):

| unit | `r26def` | `hash1` | `once1` | `r26pr` | `r26pr`, instructions |
| --- | ---: | ---: | ---: | ---: | ---: |
| `metagen_main.c` | -0.23% | -0.54% | -0.51% | -0.07% | -1.08% |
| `raddbg_server_main.c` | -0.16% | -0.21% | -0.43% | -0.10% | -1.15% |
| `radbin_main.c` | -0.09% | +0.23% | -0.05% | +0.03% | -1.24% |
| `lnk.c` | +0.08% | +0.28% | -0.13% | -0.17% | -1.40% |
| `raddbg_main.c` | +0.12% | +0.10% | -0.17% | -0.33% | -1.17% |
| the five | +0.02% | +0.01% | -0.22% | -0.22% | |
| Zydis alone | -0.07% | -0.42% | -0.42% | -0.29% | -1.03% |
| `sqlite3.c` | +0.00% | -0.42% | -0.59% | -0.03% | -0.93% |

(Each against the same sweep's `fast9`.) `r26def` measured nothing: the line's scan is too short to hide a load that
waits on the third-level cache or the memory. `hash1` runs 0.6 to 1% fewer instructions and about as many cycles on the
five (the identifier table's lines are what the lookups wait on: fetching 16 names ahead or 4 did not do better either,
[the prefetch record](../tape-rad-prefetch-3743-2026-12-02/README.md#the-names-distance)); the pull request keeps it, a
loop without the ring of hashes, better on `sqlite3.c`, Zydis alone and `metagen_main.c`. The list of files with
`#pragma once` gains 0.28% on the five over `hash1`, `raddbg_main.c` running 3.9 M fewer instructions. Every unit's
object is one hash from every build of each sweep.

## Tests

- **Objects** (Develop builds, local, round 21's
  [`obj-local.sh`](../tape-rad-lexer-3743-2026-12-02/scripts/obj-local.sh)): every RAD unit, Zydis alone and `sqlite3.c`,
  plain and `-g`, the same bytes as `fast9`'s with every form.
- **test-tape** passes ([local/test-tape-r26.log](local/test-tape-r26.log)), with a new case: a header with
  `#pragma once` included by its name and by a symbolic link's, which no test did. A fault that left the list of files
  with `#pragma once` empty fails it, the header read twice ([local/test-fault-O1.log](local/test-fault-O1.log)).
- **Fuzzers** against `fast9`'s build: round 21's two lexer fuzzers (3,000 units) and round 25's comment fuzzer (3,000)
  found none different with the pull request's tree, nor with `hash1` (1,500 and 2,000) ([local](local/)). A wrong
  hash in the lexer's lookups changes no output: a lookup that misses its pair goes to the table's own, which hashes
  the name again.

## The intrinsics headers

Every RAD Debugger unit includes `<tmmintrin.h>` and `<immintrin.h>` (`base/base_hash.c` includes martins_hash's
`sha1.h` and `sha256.h`, which include them on x86-64 for their SHA-NI paths): some 116 of clang's headers, 3.05 MB.
A unit of those two lines alone ([`imm-prof.sh`](scripts/imm-prof.sh), [9700x/imm.log](9700x/imm.log)) takes
13.57 M user cycles (46.7 M instructions) and 5.28 M kernel cycles with `r26pr`, against 0.37 M and 0.79 M for a unit
of one declaration: some 31% of `metagen_main.c`'s user cycles, 28% of `raddbg_server_main.c`'s, 18% of
`radbin_main.c`'s, 14% of `lnk.c`'s and 5% of `raddbg_main.c`'s. Its profile ([9700x/imm/report.txt](9700x/imm/report.txt))
is the front's for some 70%: `front_lex_text` 12.8%, `front_segment` 10.0%, `front_lex_plain` 8.4%, `front_engine`
4.7%, `front_lex_line` 3.5%, `front_condition` 3.4%, `front_skip` 3.2%; the generator's `tape_cc_*` some 15%. Function
bodies are 23% of the headers' bytes (5,183 of them); comments, declarations and the macros of the intrinsics that are
macros most of the rest. The annotates ([`annot-imm.sh`](scripts/annot-imm.sh)) show the same identifier table loads
as the units' (12% of `front_segment`'s and 13% of `front_condition`'s samples).

## The pull request's tree

CI's own step on the 9700X ([`count-r26pr.sh`](scripts/count-r26pr.sh), [9700x/count-r26pr.log](9700x/count-r26pr.log))
reads 156,959,265 tape instructions for `sqlite3.c` (`fast9` 158,432,963, -0.93%): past the band of the stated
158,127,280, so the pull request states the new count. (The trees there are main 539c558f8 with the patches, whose own
baseline file is older: the logs' FAILED lines are against that.)
