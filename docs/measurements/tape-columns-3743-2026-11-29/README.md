# Compiling by columns: the measurements that decide it (buster#3743)

The owner asked for a single-core compile path that does not decide token by token: resolve what C orders, class a
window's statements by shape with vectors, group them, compile each shape's statements in one loop, gather the code
in source order. This is every reading taken to prove or refute it on `sqlite3.c`, before building it. The design,
what the readings mean and the recommendation (not to build it) are in buster's `docs/tape-columns.md`; the tape
path it starts from is [the record beside this one](../tape-path-3743-2026-11-29/README.md).

In one paragraph: statements with an exact like hold 16.5% of the tape generator's cycles and looking every
statement up costs as much as stamping those saves; the unchanged generator is 30 to 36% cheaper on `sqlite3.c`'s
own expression statements and conditions when they are sorted by shape (half their mispredictions gone, the same
instructions), and the sort, the column of bindings and the gather cost about that; a misprediction of the generator
is worth 46 to 52 cycles where only the order changes. A later round looked for an order that is cheap to produce
and found one (a key of a statement's first eight token kinds, sorted in batches of 2,048 to 8,192 statements: 21 to
30 cycles a statement); with it the design was emulated in the generator, and compiling a statement away from its
place costs what the order saves: 32.1 M cycles against today's 31.9 M.

## Protocol

`benchpress` (the Ryzen 7 9700X), every build and run under the lock by itself (`scripts/lock.sh NAME COMMAND...`,
which writes the load and the busiest processes before the command and the load after it), pinned to CPU 2, built
for `znver5` with the 9700X job's staged clang. The lock's waiting lines are removed from the logs. The tape path's
sources are buster `c3a8f41e` (#3749's head, merged as `7b943076`); the stream is the frozen `sqlite3.c` preprocessed
by the staged clang with the 9700X job's options (`scripts/mkstream.sh`: 2,827,297 bytes, sha256 `923cb7d7...`,
716,157 tokens), read through the generator's own harness's scalar front
(`../tape-path-3743-2026-11-29/generator/c_tape_scalar_front.c`, `gen_main.c`) as one window.

The session worked in `~/buster-fast-bench/3743-columns-claude/` with this layout, which the `run-*.sh` scripts
expect: `src-g2/` (the tape path's `src/buster/compiler/c_tape*` and `c_direct.h` at `c3a8f41e`), `src-trace/` (the
same with `scripts/trace/marks.patch` applied and `col_trace.c`, `col_trace_early.h` beside `buster/`), the
generator's harness's two files, `sqlite3.i`, and `scripts/`' directories at the top.

## The instrument (`scripts/trace/`)

- `marks.patch`: the marks. One at every turn of the generator's file-scope loop and statement loop, at a
  function's entry and exit and after each statement's switch; a member's resolution kept by token.
- `col_trace.c`: what a mark does. In a capture run it records the token, the code's offset, the frame's depth,
  the relocations' and fixups' counts, the code written since the last mark as it then is, and the binding of every
  identifier token passed. In a timed run it reads one hardware counter by `rdpmc` (through the perf mapping's
  offset and sequence) and adds the interval's count to a sum.
- `col_main.c`: the harness. `--dump DIR` (the capture: marks, tokens, bindings, members, code, types, symbols,
  relocations, fixups, numbers, strings), `--time EVENT --repeat N --out FILE` (a line a mark, the interval's
  mean), `--plain --repeat N` (counters around whole compiles).
- `steps.py`: the capture as intervals and a statement's keys at three levels (0: token kinds; 1: with constants'
  values, each name's binding kind and type handle, members' names; 2: with types' classes and members' classes and
  offsets for the handles and names).

`run-trace.sh` builds both harnesses and runs: the capture; the unmarked generator and the marked one with marks
off (31 compiles each, twice); the marks for cycles, mispredicted branches, instructions and branches (31 compiles
in a process, twice). `run-order.sh` adds one compile a process, 15 processes an event (`results/marks-*-fresh.txt.gz`
are their means).

| | cycles | instructions | mispredicted |
| --- | ---: | ---: | ---: |
| the generator, unmarked (`results/plain-g2.log`) | 31.50 to 31.96 M | 68.73 M | 419 to 429 K |
| with the marks compiled in and off (`plain-trace.log`) | 31.86 to 31.97 M | 70.73 M | 415 to 416 K |
| the marks' sums, 31 in a process (`marks.log`) | 37.53 to 37.64 M | 75.60 M | 411 to 412 K |
| the marks' sums, one compile a process (`fresh.log`) | 37.56 to 37.81 M | 75.60 M | 422 to 426 K |

193,746 marks; a read costs 28 to 29 cycles and 24 to 25 instructions (the marks' sum less the plain run's, a
mark), taken out of every interval by the scripts. A counter that steps back a few counts across a context switch
reads as 2^64 in a file (a few intervals in some one-compile runs); the scripts take those as 0.

The analyses (each `results/NAME.txt` is the script's output on the first round unless named):

- `timed.py` (`map-round1.txt`, `map-round2.txt`): cycles, instructions and mispredictions by kind of interval, by
  what file scope declares, by statement class, by how common a statement's shape is, by novelty at each key level.
- `timed2.py` (`templates-cost-round1.txt`, `-round2.txt`): the generator's cost for the statements with a
  template, by the template's instances; and every statement by what a template could do with it.
- `census1.py`, `census2.py`: the capture's intervals and keys without timings. `census3.py`: statements cut into
  skeletons and operand phrases. `census4.py`: novelty at three grains weighed by cycles.
- `features.py`: a least-squares fit of a statement's cycles, instructions and mispredictions on counts of what it
  is made of.
- `unused.py`: prototypes never mentioned after their declaration and static functions nothing kept refers to.
- `peek.py`: the commonest keys' instances with their code, for reading.

## 1. Classify (`scripts/classify/classify.c`, `run-classify.sh`, `run-sorted8.sh`)

Over the capture's kinds, data and bindings, each pass checked against a scalar reference before it is timed;
101 repeats, medians (`results/classify-all.log`, `classify-top*.log` with the tables cut to the 4,096, 1,024 and
256 largest shapes, `classify2.log` with the sort):

| pass | cycles | a token | a piece | instructions a piece |
| --- | ---: | ---: | ---: | ---: |
| ends | 175 to 192 K | 0.24 to 0.27 | 2.0 to 2.2 | 6.2 |
| keys (kinds, a bucket of four, 64 kinds compared) | 975 K to 1.01 M | 1.36 to 1.41 | 11.0 to 11.4 | 36.5 |
| words | 1.74 to 1.75 M (to 2.34 M in `stamp.c`'s copy with one more field) | 2.4 | | 64.7 |
| keys1 (kinds and words hashed, a bucket of four) | 1.59 to 1.64 M | | 18.0 to 18.5 | 64.0 |
| group | 371 to 378 K | | 4.2 to 4.3 | 10.8 |
| sort (first eight kinds, 16-byte items, a byte a pass) | 4.97 M | | 56 | 107.6 |

88,582 pieces to a `;`, `{` or `}` at depth zero over the whole stream (155 of them longer than 64 tokens, which
get no shape); 13,154 shapes by kinds, 3,847 seen twice or more; 37,436 semantic keys, 5,607 seen twice or more.

## 2. Stamp (`scripts/trace/learn.py`, `scripts/stamp/stamp.c`, `run-stamp*.sh`)

`learn.py CAPTURE OUT` learns the templates and writes `templates.txt` (`results/templates.txt.gz`) and
`bodies.txt`; its report is `results/learn.txt`: 26,777 keys; 21,103 seen once (278,325 tokens, 49.5% of the
statements'); 5,522 templates (61,315 later instances, 229,448 tokens, 40.8%); 152 keys that are not templates
(`break`, `goto`, `continue`, `switch`). `stamp.c` reads them, checks that every stamped statement is the
generator's bytes three ways, and times the passes (101 repeats, medians; `stamp.log`, `stamp2.log` with the placed
pass, `stamp3.log` with the bind passes before the others, `stamp4.log` with them last: the first row a class after
an 11 MB column is written reads high in `stamp2.log` and `stamp3.log`).

| a template's instances | statements | the generator: cycles, mispredicted | grouped | gather | placed |
| --- | ---: | ---: | ---: | ---: | ---: |
| 256 or more | 3,596 | 139, 1.45 | 24 to 39, 0.01 | 46 to 48, 1.1 | 36, 0.01 |
| 64 to 255 | 1,644 | 198, 1.86 | 30 to 38, 0.04 | 51 to 53, 1.1 | 37, 0.06 |
| 16 to 63 | 3,766 | 254, 2.46 | 28 to 35, 0.10 | 60 to 62, 1.4 | 37, 0.16 |
| 4 to 15 | 7,082 | 314, 3.33 | 34 to 38, 0.37 | 65 to 67, 1.6 | 46, 0.60 |
| 2 to 3 | 8,171 | 441, 5.34 | 37 to 40, 0.42 | 73 to 77, 1.7 | 58 to 60, 1.09 |
| all | 24,259 | 314, 3.49 | 29 to 31, 0.22 | 59 to 61, 1.5 | 43 to 44, 0.50 |

In source order (a lookup and a stamp a statement, less the lookup alone): 135 to 143 cycles and 1.63 to 1.68
mispredictions a stamped statement over all classes. The rows a class of that pass are the pass with only that
class stamped less the lookup, and carry the misprediction of the test "is this statement stamped" for a class that
is rare among the statements (84 to 245 cycles); the "all" row is the one to read. The lookup alone: 13.6 to 14.8
cycles a statement (27 where it runs first after the words); with the stamping loop's test around it 16.4 to 17.5.
The bindings' column (`stamp3.log`, `stamp4.log`): a test a token 5.05 to 5.14 M cycles, 0.24 mispredictions a
token; a mask 1.28 to 1.29 M; gathers 2.18 to 2.21 M.

## Order without stamps

- **`scripts/order/`, `run-order.sh`**: `gen_order.py` writes 24 statement forms, 500 copies each, grouped and
  shuffled; `order.py` joins the marks with the forms (`results/order.txt`; the marks' means are in
  `results/order/`). One compile a process: 155.9 cycles, 847 instructions and 0.05 mispredictions a statement
  grouped; 244.9, 847 and 1.87 shuffled.
- **`scripts/sorted/`, `run-sorted.sh`, `run-sorted8.sh`**: `mkstreams.py` writes the statement bodies' kinds as
  streams in source order, sorted, sorted by the first eight kinds, sorted inside runs of 2,048 and shuffled, for
  all the statements, those without a template and the others; `gen3.py` is the first round's dispatch program's
  generator (128 handlers, a jump at each handler's end; `d_raw`), `table.py` reads the logs
  (`results/sorted-dispatch.txt`, `sorted8-dispatch.txt`; 20 processes a stream, each token seen once a process,
  less the empty stream's counts).

  | statements (tokens) | source | sorted | first eight kinds | runs of 2,048 | shuffled |
  | --- | ---: | ---: | ---: | ---: | ---: |
  | all (562,198), mispredicted a token | 0.464 | 0.107 | 0.124 | 0.198 | 0.595 |
  | cycles a token | 16.1 | 5.8 | 6.3 | 8.5 | 19.8 |
  | key seen once (285,383) | 0.484 | 0.197 | 0.219 | 0.283 | 0.576 |
  | the others (276,815) | 0.426 | 0.032 | 0.037 | 0.096 | 0.566 |

- **`scripts/reorder/`, `run-reorder.sh`, `run-reorder2.sh`**: `reorder.py CAPTURE sqlite3.i OUT COL_TRACE` writes
  the unit followed by its own expression statements and `if` heads again in five orders (`results/reorder-units.sha256`
  has the units' hashes, `reorder-kept.txt.gz` the statements kept, by their index among the capture's bodies):
  35,189 such statements, 368 it can't spell out of their function (a local of a type without a name, a function's
  static object, `va_start`), 17 the generator leaves the unit for there, 34,804 kept, 355,020 tokens. `analyze.py`
  sums the statements' own intervals (`results/reorder.txt`, `reorder2.txt`; `reorder-places-31.txt` is the first
  line with 31 compiles in a process; the marks' means are in `results/reorder/` and `results/reorder2/`; 16
  processes of one compile for cycles and for mispredictions, 3 for instructions).

  | | cycles | instructions | mispredicted |
  | --- | ---: | ---: | ---: |
  | where they stand in `sqlite3.c` | 17.96 M | 36.83 M | 255.3 K |
  | side by side, source order | 16.44 M (16.39 M in the second script) | 36.81 M | 222.3 K |
  | shuffled | 19.69 M | 36.76 M | 286.4 K |
  | sorted inside runs of 2,048 | 12.75 M | 36.64 M | 150.8 K |
  | sorted by kinds | 11.56 M (11.59 M) | 36.69 M | 115.4 K |
  | sorted by kinds, then by binding kinds and classes | 11.39 M | 36.69 M | 111.4 K |

  The whole units (`reorder-plain.log`, 15 compiles in a process) are not comparable to one another: the orders
  declare different numbers of locals.

## A cheap order, and a statement's place

The question after the first rounds: an order of statements that is cheap to produce, and whether compiling
statements in it pays once they have to be compiled away from their places.

- **`scripts/cheap/`, `run-cheap1.sh`**: `mkorders.py` writes the 34,804 kept statements' kinds as streams sorted
  inside runs of 64 to 16,384 statements of the source order, bucketed by their first 1 to 8 kinds inside runs of
  2,048 and 8,192, and sorted inside each function; `table1.py` reads the dispatch program's log
  (`results/cheap1-dispatch.txt`; 20 processes a stream and round, two rounds, 355,020 tokens, less the empty
  stream's counts). Mispredictions a token:

  | source | each function | runs of 64 | 256 | 512 | 1,024 | 2,048 | 4,096 | 8,192 | 16,384 | whole unit |
  | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
  | 0.454 | 0.353 | 0.340 | 0.278 | 0.250 | 0.226 | 0.204 | 0.186 | 0.169 | 0.152 | 0.132 |

  | key: the first | 1 kind | 2 | 3 | 4 | 6 | 8 | every kind |
  | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
  | runs of 2,048 | 0.384 | 0.346 | 0.316 | 0.274 | 0.229 | 0.213 | 0.204 |
  | runs of 8,192 | 0.381 | 0.340 | 0.306 | 0.260 | 0.206 | 0.183 | 0.169 |

- **`run-cheap2.sh`, `scripts/cheap/statements.py`**: `reorder.py`'s units for seven of those orders (its sixth
  and seventh arguments: `mkorders.py`'s `orders.txt` and the orders' names), through the unchanged generator with
  the marks, source order, runs of 2,048 and the whole-unit sort read again beside them (`results/cheap2.txt` is
  `analyze.py`'s output; `results/cheap2/NAME-statements.txt.gz` has each statement's own interval: 16 processes of
  one compile for cycles and for mispredictions, 3 for instructions; `cheap-units.sha256` the units' and the
  streams' hashes):

  | the 34,804 statements | cycles | mispredicted | expression statements (23,902) | `if` heads (10,902) |
  | --- | ---: | ---: | ---: | ---: |
  | where they stand in `sqlite3.c` | 17.96 M | 255.3 K | 12.43 M | 5.53 M |
  | side by side, source order | 16.25 M | 222.3 K | 11.21 M | 5.05 M |
  | sorted inside each function | 15.02 M | 196.2 K | 10.36 M | 4.66 M |
  | inside runs of 256 | 13.86 M | 175.4 K | 9.59 M | 4.27 M |
  | inside runs of 512 | 13.52 M | 166.3 K | 9.36 M | 4.16 M |
  | runs of 2,048, by the first 2 kinds | 14.65 M | 193.6 K | 10.02 M | 4.63 M |
  | runs of 2,048, by the first 4 kinds | 13.69 M | 172.9 K | 9.52 M | 4.17 M |
  | runs of 2,048, by the first 8 kinds | 12.88 M | 153.8 K | 8.94 M | 3.94 M |
  | runs of 2,048, by every kind | 12.76 M | 150.6 K | 8.84 M | 3.93 M |
  | runs of 8,192, by every kind | 12.27 M | 135.8 K | 8.47 M | 3.80 M |
  | the whole unit, by every kind | 11.46 M | 115.3 K | 7.85 M | 3.62 M |

  Instructions are 36.65 to 36.83 M in every row.

- **`scripts/defer/`, `run-defer1.sh`, `run-defer2.sh`, `run-defer3.sh`**: the design emulated in the generator.
  `patch.py SRC` puts the hooks into a copy of the generator's sources (the marks' patch already in);
  `col_defer.c` is the defer step, the sort, the second pass and the link, and its head says what is real and what
  is emulated; `col_main.c` is the instrument with `--defer BATCH` (`--defer-source`: the second pass in source
  order; `--defer-first`: the first pass alone; `--defer-no-ifs`; `--defer-prefetch N`; `--defer-key N`;
  `--defer-order 0..3`; `--defer-dump FILE`). `table.py` reads the plain runs (`results/defer1.txt`, `defer2.txt`,
  `defer3.txt`: 16 processes of one compile a variant and round, two rounds; the flush's parts by the cycle counter
  read around them); `marks.py` the first pass by the marks (`results/defer2-marks.txt`; the marks' means are in
  `results/defer2/`). 24,132 expression statements and 10,788 `if` heads are set aside (346,605 tokens, 110,802
  names), 93 and 176 stay (longer than 64 tokens, or a brace or a record's keyword inside); 669,912 of `.text`'s
  960,278 bytes are theirs. `results/defer-fragments.txt.gz` has each one's first token and its code's length from
  the second pass: all 34,920 are the length the statement's code has in the unchanged compile (this check was
  made on the session's own machine, where the counters can't be read; the generator's output is the same on any).

  The three rounds, M cycles of user time for the generator alone on the stream:

  | | total | first pass | sort | second pass | link |
  | --- | ---: | ---: | ---: | ---: | ---: |
  | the unchanged generator | 31.88 to 31.94 | | | | |
  | the patched build, nothing set aside | 32.40 to 32.54 | | | | |
  | round 1, batches of 2,048 | 34.22 | 17.80 | 1.25 | 14.57 | 0.60 |
  | round 1, the second pass in source order | 35.14 | 17.74 | | 16.82 | 0.58 |
  | round 1, a batch a function | 40.73 | 18.35 | 4.57 | 16.67 | 1.14 |
  | round 1, one batch | 38.50 | 18.33 | 1.19 | 18.15 | 0.82 |
  | round 2 (the shadow kept to a batch's tokens), the first pass alone | 16.97 | 16.97 | | | |
  | round 2, batches of 2,048 | 33.82 | 17.16 | 1.31 | 14.75 | 0.61 |
  | round 2, with the tokens asked for 4 statements ahead | 32.65 | 17.12 | 1.30 | 13.63 | 0.60 |
  | round 3, batches of 2,048, the whole key in four 12-bit passes | 32.37 | 17.09 | 1.06 | 13.64 | 0.59 |
  | round 3, batches of 8,192, the same | **32.12** | 17.32 | 0.91 | 13.24 | 0.65 |
  | round 3, batches of 8,192, four kinds and a hash, three passes | 32.14 | 17.30 | 0.74 | 13.47 | 0.63 |
  | round 3, batches of 8,192, two kinds and a hash, two passes | 32.34 | 17.32 | 0.48 | 13.90 | 0.65 |
  | round 3, batches of 8,192, the second pass in source order | 34.96 | 17.33 | | 17.02 | 0.61 |

  The first pass by the marks (round 2's build): the 24,132 expression statements' turns are 12.62 M where the
  statements are compiled in place (522.8 cycles, 1,076 instructions and 7.53 mispredictions each) and 1.68 M where
  they are set aside (69.5, 125 and 0.77); the 10,788 `if` heads' 5.33 M (493.9, 989, 6.48) and 1.13 M (105.2,
  211, 0.94); everything else 14.38 M and 14.04 M.

- **A register that stays taken.** With the second pass in the hashed orders and batches of 8,192, three fragments
  were a byte shorter than in the unchanged compile. The generator keeps a temporary's register marked taken after
  a statement like `x = n > 4 ? (n - 4) / 2 : (n - 1) / 3;` (a conditional whose arms divide; four statements of
  `sqlite3.c`), until the function ends. The unchanged generator does the same in place: after that statement
  `p->a = q->b++;` copies the old value into `rcx`, not `r8`. The code is correct either way.

## Scripts

`lock.sh`, `mkstream.sh`, and a `run-*.sh` for each set of runs in the order they were made: `run-trace.sh`,
`run-classify.sh`, `run-stamp.sh`, `run-order.sh` (the second stamp build, the one-compile-a-process marks and the
grouped and shuffled forms), `run-stamp3.sh`, `run-stamp4.sh`, `run-sorted.sh`, `run-reorder.sh`, `run-sorted8.sh`
(the sort pass and the two cheaper orders), `run-reorder2.sh`, `run-cheap1.sh`, `run-cheap2.sh`, `run-defer1.sh`, `run-defer2.sh`, `run-defer3.sh`. The captures themselves are not kept (29 MB for
`sqlite3.i`'s): `results/capture.sha256` and `capture-all.sha256` have their files' hashes, and a capture is the
same bytes from the same sources and stream on any machine.
