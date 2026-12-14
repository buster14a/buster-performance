# buster#4252 part 2: G2, CI's tape rows, sanitizers and planted faults (2026-12-09)

Part 2 of [buster#4252](https://github.com/buster14a/buster/issues/4252) (the compiler's own source by tape): c_tape.c,
c_tape_g.c, c_tape_r.c, c_tape_stream.c, c_builtin_benchmark.c and the 11 inline-definition units, on the branch
`wip/4252-part2` above [#4585](https://github.com/buster14a/buster/pull/4585)'s head 8f8ab69ed; head 402a7c6a5. The PR
opens once #4585 merges, restarted from main; this record is the branch's, and the merged head's reading will be added.

## G2 for #4252 part 2: sqlite3.c's plain -c on the 9700X

Command (corpus sqlite3.c 0a409f16…, under exclusive.sh, `taskset -c 2`):
`compiler measure-compile --runs 5 --instructions-baseline … -- -c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0
-DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$sqlite $sqlite/sqlite3.c`, median of 5 user instructions, each binary
in two orders (forward, reverse). Compilers: znver5 Release, the zen5 bundle's settings (BUSTER_HOST_ARCH=znver5
BUSTER_DEBUG_INFO=0 BUSTER_LINKER=lld BUSTER_BAKE=0 BUSTER_PGO=0 BUSTER_RELEASE_PARTS=0). Every binary's object is
c7095a6bac0f…, on the tape path, with 0 bails.

### Result

| build | instructions:u | vs base |
|---|---|---|
| base 8f8ab69ed (#4585's head) | 174,779,154 | |
| part 2 before the shapes, 0e8e27d2a | 174,874,746 | +95.6K (+0.055%) |
| part 2 head, 402a7c6a5 | 174,789,997 | **+10.8K (+0.006%)** |

Cycles (perf stat -r 15, 4 interleaved rounds of alternating order, BUSTER_EXIT_HELPER=0): base 72,557,739; the head's
shape (h1) 72,584,517 (+0.04%, inside the rounds' 0.1-0.2% spread); before the operand-loop shape (h2) 72,644,417.

### Bisection (commit by commit, base 174,779,155)

| commit | count | step |
|---|---|---|
| 89f90651d inline definitions | 174,782,127 | +3.0K |
| 7f4ff7306 128-bit conditionals | 174,789,036 | +6.9K |
| c73c96cf5 memset | 174,793,348 | +4.3K |
| 3f8646732 fma | 174,793,146 | -0.2K |
| 105b3e7cf clrsb, trunc, frame_address | 174,816,000 | +22.9K |
| 2abda1111 attribute kinds | 174,883,524 | +67.5K |
| f74e46ed2 … 451476ebb (convertvector, elementwise, cpu_supports scan) | 174,874,825 | -8.7K over five |
| 0e8e27d2a (popcount, reduce, argc) | 174,874,746 | 0 |

### The shapes taken

- Attribute kinds (2abda1111): deleting the per-attribute update read -30.4K, the per-declaration sym_kinds record -37.0K,
  both -60.2K. Taken: global_symbol reads the kinds where it uses them, not at its top (-24.7K: the value was spilled
  across the calls between), and the kinds table without a select, OTHER flipped (-5.9K). Together -30.6K (95d0cb1a3).
  Declined: the record's hint dropped (+5.2K), the store unconditional (+6.9K); TapeAttributes kept at 64 bytes (kinds in
  no_builtin's word) read +11.7K (the struct size wasn't the cost); a 256 KB sym_kinds span (arena shift) read 0.
- Operand loop (105b3e7cf and 451476ebb's terms): the cold builtin branch in operand_ident_lparen held three scan calls;
  clang kept a loop register on the stack around every `name(`. One noinline cold call for the three scans
  (tape_cc_builtin_open_scan) read -54.2K and put cycles at base's (402a7c6a5). Declined: loading `next` after the
  branch read a further -40.2K instructions but more cycles than h1 in all 4 rounds (+24K to +57K).

### Residual

+10.8K over base: about 30K of attribute kinds work (six instructions for each of sqlite3.c's 2,670 attributes, and the
record), less placement (h4 read 29.4K below base). Under the ~60K placement band between builds of different code.

### Fault found on the way

2abda1111 gave noinline its own action (TAPE_ATTRIBUTE_NOINLINE) but left it out of "arguments to an attribute that
takes none", so `__attribute__((noinline(1)))` compiled by tape where clang errors. Fixed in 95d0cb1a3 with
tests/tape/attributes/noinline-arguments.c; with the term removed, test-tape reports "on one thread the path answered 0
(no reason) and wrote an object".

Scripts (in g2/): g2v5.sh … g2v11.sh, cyc10.sh, variants5.sh, partials7.sh, shapes8.sh, variants9.sh, shapes10.sh,
s1.py, s2.py, p13.py, e12.py, h1.py, h3.py; outputs g2v*.out, cyc10.out.

The binaries' SHA-256 are in g2/binaries.sha256 (bin5: the commit-by-commit builds; bin7: the arena partials; bin8: the
attribute shapes s1-s3; bin9: c1-c4 and the shapes p13, h2, e1, e2; bin10: h1, h3, h4; bin11: h5, h1 rebuilt; bin6/k64:
TapeAttributes kept at 64 bytes). They are not kept here: each is the commit or the shape's patch (g2/*.py) built with
the zen5 bundle's settings above.

## CI's tape rows at 402a7c6a5 (rows/)

rows/rows.sh runs tools/ci/correctness.tests' tape rows with the Develop build; rows/summary.txt has each row's exit and
last lines. Every row exits 0:

- diff-tests: `--tape-floor 752 can go up to 765`; the same object for 765 of 765 with --tape-pipe.
- diff-ctest: 197 of 220 written by the tape path, 197 printing what the full pipeline prints; diff-musl: 335 of 392.
- asm-tests: -S's text of 762 assembled by clang into their -c object, 0 didn't, 3 left to the full pipeline
  (`--tape-floor 750 can go up to 762`); asm-ctest, asm-ctest-g 197; asm-musl 1,372; asm-sqlite 1.
- cross: 275 programs with their frozen results at 4 window sizes, 1,035 units refused; 66 volatile programs.
- stream, stream-ctest, ao-cross, ao-ctest: exit 0.

## Sanitizers at 402a7c6a5 (sanitizers/)

ASan and MSan Release builds (native-address-O3, native-memory-O3) of the head, in a clean worktree:

- test-tape: exit 0 and 0 sanitizer reports under each (san-address-test-tape.log, san-memory-test-tape.log).
- test-tape-stream: CI's 10 rows (correctness.tests' 9 over tests/tape-stream/*.c, --expect-taken 951 with -fPIC,
  -fpic, -fPIE, -mavx2, -std=c23 and --fault 0-2, and the c-testsuite subset at --expect-taken 125): every row exit 0, 0
  reports, under each (stream11.sh, stream11.log). (san11.log's test-tape-stream line, exit 2, ran it without files: it
  printed its usage; stream11.sh is the run.)
