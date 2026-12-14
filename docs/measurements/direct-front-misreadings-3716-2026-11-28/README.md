# The direct front's misread texts (#3716), 2026-11-28

[buster#3716](https://github.com/buster14a/buster/issues/3716),
[buster#3721](https://github.com/buster14a/buster/pull/3721): first `a6035328` on main `7629bd53`, then, after #3715's merge, `574837da` on main `c1d531dc`.
Step 3 of [buster#3703](https://github.com/buster14a/buster/issues/3703) ran main's direct front and a rewritten one in
one process on random texts ([its record](../direct-front-3703-step3-2026-11-28/README.md), "Where the two fronts
part"). This change fixes the misread texts in main's own front (`c_direct_lex.c`), and these are its checks and its
timing.

## After #3715's merge: what the pull request became (main `c1d531dc`)

[buster#3715](https://github.com/buster14a/buster/pull/3715)'s two-pass front merged while #3721 was open. It reads
texts 1, 2, 3 and 5 as clang does and leaves at 4, so #3721 merged `main` and took its `c_direct_lex.c` and
`c_direct_cc.c` whole (`f9e6ab9f`): the fixes to the front it replaced, below, went. What #3721 holds now (`574837da`):

- **A line splice in a literal right after an escaped backslash** (`"ab\\` and a newline), which #3715's front misreads:
  pass A's byte machine takes an even run of backslashes before a literal's newline for no splice and ends the literal
  there. C's translation phases splice first, and the escape takes the byte after the splice; in a skipped group the
  next line's `/*` then hides an `#else` that the front took (`cases/` has none: `tools/sweep_contexts.py`'s
  `skip-escape-splice.c`). The scan leaves there.
- **A C23 `u8` string** leaves, as before.
- **`test-direct`'s case** holds #3716's texts at 140 offsets on the new front, the blank-spliced line comments
  leaving; its escaped-splice and C23 sections fail on main and pass with the change
  (`results/main-c1d531dc/test-discrimination.txt`).

Checks against main `c1d531dc` (`results/main-c1d531dc/`):

- `test-direct` 284 passed, native and `vector`; `--differential tests` 4,796 files alike, 323 direct.
- The corpus: 12,824 compiles and 6,407 without PIC, the same rows as main's, byte for byte, and as the first round's
  (the old front's and the new one's rows are the same files).
- The two-front fuzzer, the change against main, seeds 301 and 302 of 40,000 texts: 43,632 whole streams the same; the
  change alone leaves 5,089 texts for a C23 `u8` string and 27 for an escaped splice. One failure, main's alone too
  (`fuzz/case-29080-f1.c`, reduced: `cases/step-dependent-line-comment-leave.c`): with the scan's step at 1 the front
  reads a `//` inside a block comment as clang does, and with its default step leaves for "line comment spliced with
  blanks", a leave it needn't take.
- The sweeps against clang (`sweeps-main-c1d531dc.txt`, main's front): clang's stream or a leave everywhere, but
  #3718's `__LINE__` and the escaped splice (`skip-escape-splice.c`).

**The 9700X** (`scripts/run2.sh`, `results/main-c1d531dc/9700x/`): `sqlite3.c`'s front stage against main `c1d531dc`
at the same 7 placements, 2 rounds each, every run's object main's. **No cost:**

| front stage, user cycles | main `c1d531dc` | the change | |
| --- | ---: | ---: | ---: |
| each placement's least, the mean over placements | 36.935 M | 36.847 M | −0.089 M (−0.24%) |
| the placements' least, 0 to 6,000 `nop`s | 36.74 37.06 37.18 36.62 36.92 36.97 37.06 | 36.69 36.66 37.03 36.84 36.66 37.01 37.03 | |
| instructions (median) | 121,281,928 | 121,236,800 | −45,128 (−0.04%) |

The difference is inside either arm's spread over placements; the change runs only where a literal's newline goes to
pass A's byte machine and where a prefixed string is emitted, and the instructions' difference is the compiler's code
for the byte machine, not work.

## The first round: the front before #3715 (main `7629bd53`)

### What changes

| #3716 | text | main | the change |
| --- | --- | --- | --- |
| 1 | `__LINE__` after a string with line splices that `fast_lex_one` lexed (a file's last 79 bytes; a macro's argument read a token at a time) | one short for each splice | `fast_lex_string` adds the splices to the reader's line count; the window's emitter keeps `fast_pp_sync_file`'s |
| 2 | a skipped group's literal that a splice with blanks or `\r\n` carries on, `/*` on its next line | takes the comment, loses the group's end | a tainted backslash before a blank is an event of the skip; the literal is scanned again from its line's start, an escaped backslash before a splice too |
| 3 | a literal's prefix, a spliced name or a digit separator split by a window's end: its last block before the file's tail, its span, its capacity | a name and a plain literal | the run is left to the reader after the window, with its next byte |
| 4 | a `//` comment ending in a backslash, blanks and a newline | compiles the next line | the comment goes on, as the full pipeline reads it (clang warns; the full pipeline doesn't) |
| 5 | an identifier or number filling a window's 64 KB span | does not return | `fast_lex_one`'s; one of more than 65,535 bytes leaves |
| 7 | a C23 `u8` string (`char8_t`'s array) | `char[]` | leaves, as `L`, `u` and `U` strings do |

6 (`__LINE__` in an argument of a call that spans lines, in both fronts) is
[buster#3718](https://github.com/buster14a/buster/issues/3718). A lone carriage return, which ends a line for clang and the
full pipeline but not for the direct front, was found here and is
[buster#3719](https://github.com/buster14a/buster/issues/3719).

### Checks (cloud container, AVX-512 Xeon)

- **The corpus against main** (`results/container/corpus/`, by
  [the bodies record's](../direct-bodies-3703-2026-11-28/scripts) `run.sh` and `run-nopic.sh`): `tests/` and
  c-testsuite (each also at `-O2`), Lua 5.4.8, musl c99 and gnu99, `sqlite3.c` and `shell.c` in 14 configurations. All
  12,824 compiles, and the 6,407 of the `-fno-pic` pass, give main's status, standard error, object and path: the two
  compilers' row files are byte-identical.
- **`test-direct`**: 282 passed, native and with CI's `vector` host build; `test-direct --differential --direct-floor 260
  tests`: 4,796 files alike, 323 compiled directly (`results/container/test-direct-*.txt`). The new case
  (`c_direct_test_front_readings`) takes each misreading at 140 offsets; each of its sections fails on main's front
  and passes on the change, and the 64 KB name doesn't return on main
  (`results/container/test-discrimination.txt`, `tools/discrimination/`).
- **Sweeps against clang** (`tools/sweeps.sh`, `results/container/sweeps/`): each text's stream against `clang -E -P`'s,
  by the step 3 record's `tokdump.c` and `clangcmp.sh`. The change gives clang's stream or leaves on every text; main
  differs where the window's boundaries split a text:

  | texts | main | the change |
  | --- | --- | --- |
  | the file's tail, 150 sizes: `u8"`, `L"`, `u"`, `U'`, `u8'`, a spliced name, a spliced string's line | 30 of 1,050 differ (16 of the 150 line counts) | none differ |
  | a window's span (89 placements of `u8"`) | 1 differs | none |
  | its capacity (3 texts of 6,000 `u8"` lines) | 1 differs | none |
  | macro arguments read a token at a time; `//` splices in text, a directive's line, a skipped group, the tail; skipped literals | 10 of 15 differ, 2 leave | none differ |
  | names of 70,000 bytes in text, a `#define`, an argument | do not return | leave |

- **The two-front fuzzer** of the step 3 record (`frontfuzz.c`, `front_wrap.c`), `results/container/fuzz/`:
  - The change against [buster#3715](https://github.com/buster14a/buster/pull/3715)'s front (`a5a339f1`), seeds 201
    to 203, 40,000 texts each: 72,653 whole streams the same and one differing (seed 202, case 7359: a short macro
    whose body holds `2147483664` keeps it as `int`, in main and the change alike; the direct path doesn't take the
    unit). Where #3715 leaves for "line comment spliced with blanks" (9,845 texts) the change reads on; a sample of
    210 against clang (`lc-vs-clang.txt`) gives clang's stream or leaves, but for lone carriage returns (#3719), a
    `\` at a file's end (main's reading too; the generator refuses it) and a keyword's data in the dump (`95 0`
    against `95 40`: the dump prints it, the generator reads its kind).
  - Main against the change, seed 204, 20,000 texts: 163 hangs of main's (5), 1,236 differing streams. The change
    against clang on those (`r4-head-vs-clang.txt`, `r4-class.txt`): 788 the same, 18 leave, 346 compare nothing
    (clang's output, reread by the dump, bails: 330 at a digit separator), 84 differ. Of those, 47 hold a lone
    carriage return (#3719). Of the other 37: 19 are the keyword's data; 16 are line numbers later than clang's, as
    #3718 gives (two reduced to it: `cases/fuzz-line-in-multiline-call-*.c`); 2 are a stray `\` or `#` token, main's
    reading too, which the generator refuses.

### The 9700X

`sqlite3.c`'s front stage (the harness's `preprocess`), by the step 3 record's harness (`direct_main.c`): 31 compiles
in a process on CPU 2, the stage's user-mode counters, each run a hold of the lock, built with the 9700X job's clang
23.1.4 for znver5. Every run's object is `61550269372a26d9`, main's.

**No measurable cost.** At step 1's 7 code placements (a function of 0 to 6,000 `nop`s ahead of `FastArena`,
`scripts/mkpads.sh`), 2 rounds each (`results/9700x/pads-summary.txt`):

| front stage, user cycles | main | the change | |
| --- | ---: | ---: | ---: |
| each placement's least, the mean over placements | 32.484 M | 32.522 M | +0.038 M (+0.12%) |
| the placements' least, 0 to 6,000 `nop`s | 32.42 32.53 32.30 32.62 32.63 32.48 32.41 | 32.57 32.79 32.27 32.81 32.28 32.37 32.58 | |
| instructions (median) | 91,513,778 | 91,574,751 | +60,973 (+0.067%) |
| mispredicted branches (median) | 383,659 | 382,542 | −1,117 |

The difference is smaller than either arm's spread over placements (main's 0.32 M, the change's 0.54 M); the
placements put the change ahead at three of the seven. The generator's stage, whose hot code this doesn't touch, moved
+0.46% in the same runs. The extra instructions are a few compares at each of a compile's windows (the window's end
asks whether its last run goes on, and whether it made no progress) and at each `//` comment's end.

The first build of each arm alone (`run.sh`, 8 runs a side, `results/9700x/stage-summary.txt`) read the change +2.1%
in the front's cycles and +2.0% in the generator's, with the same +58,607 instructions: one placement's reading, which
the sweep above doesn't bear out.

## Files

- `scripts/`: what ran on benchpress: `run.sh` (the harnesses of main and the change, then 8 stage runs each),
  `pads.sh` (each at 7 code placements, then 2 rounds), `run2.sh` (the same against main `c1d531dc`), `mk.sh`, `mkpads.sh`, `stage.sh`, `lock.sh`, the harness
  `direct_main.c` and `features.txt` (the step 3 record's).
- `tools/`: `sweeps.sh` and its generators, `clangcmp.sh` (the step 3 record's, its paths `DEV` and `FUZZ`), `ffcmp.sh`
  (a fuzz case's flags as clangcmp's options), `reduce_clang.py` (shrinks a text while its stream and clang's differ),
  `reduce_pair.py` (while two dumps differ). `tokdump-nt` in the notes is the step 3 record's `tokdump.c` with
  trigraphs off under `--strict`, as the fuzzer's fronts have them.
- `cases/`: reduced texts found here: lone carriage returns (#3719), `__LINE__` in a call that spans lines (#3718), the
  file-end backslash, the short macro's `int` above `INT_MAX`, C23 `u8` strings, a `//` comment's blank splice.
- `results/`: `container/` and `9700x/` the first round's checks and runs, `main-c1d531dc/` the second's.
