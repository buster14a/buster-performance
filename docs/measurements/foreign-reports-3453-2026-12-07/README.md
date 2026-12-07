# The foreign linker's header and symbol passes report for themselves (buster#3453)

`link-foreign`'s vector path read an object's headers with `foreign_headers_vector` and its global symbols with
`foreign_symbols_vector` (`foreign.c`). Each gave up on what it could not take: the header pass on any failure and on
section names without a final NUL, after which `foreign_headers_exact` read the object again; the symbol pass at the
first batch with a symbol it refused, or at once for a symbol names' table without a final NUL, after which
`foreign_symbol_exact` took the rest of the object's stretch a symbol at a time. These are
[buster#3453](https://github.com/buster14a/buster/issues/3453)'s `foreign_headers_exact` and `foreign_symbol_exact`
items. The change makes the vector passes read unterminated tables and report every failure themselves, in the exact
path's words and place, so nothing stands behind them; the two exact functions stay only as `--scalar`'s path
(buster#4359). `fh6.patch` is the change against main `8ba994fe40240647dda9af4d76b6fbef5542b29a` as it was built here;
the merged change adds one sentence of documentation to it.

Everything ran on the Ryzen 7 9700X under the host's lock, Release builds (`mk3.sh`; hashes in `compilers.sha256`),
`link-foreign --lanes 1 --time` pinned to CPUs 2–9. "fm" is main, "fh6" main with `fh6.patch`; "fh5" is main with
`fh4.patch`, the variant before it.

## The routes' reach

`census.txt` (`tables.py`) reads every relocatable object under the 9700X's `/usr/lib` and `/usr/local/lib`, archive
members included: 11,057 objects, none whose section names or symbol names lack a final NUL. So no link that succeeds
there reached either exact function from the vector path: only a failing link did, to have its failure worded. The
change's tests reach both with fixtures (`test-foreign`: 2,304 copies of an object with a field changed, and string
tables moved to the file's end with bytes after their last NUL).

For an object with an unterminated table the old route was the exact reader, which is the faster of the two on small
objects (below: its header and symbol phases are 0.72 and 0.88 of the vector path's on the small input; buster#4358
and buster#4359 have that comparison) and reads the 10,012-section objects' headers in about half the vector pass's
time, which also matches the names there. Such an object is now read by the vector passes at their ordinary cost plus
`import_strings_end`'s scan back for the last NUL. None exists on the machine, so this is the rule's "route no
realistic input reaches", covered by the vector path and reached by a fixture; it is not a measured gain.

## The ordinary path: three inputs

`fhgate.sh` runs each compiler 11 times a turn on each path, the compilers in turn, a turn a hold of the lock.
`inputs/small.args` is 4,097 objects of nine sections, `hello.args` a hello world against the C library, `many.args`
four objects of 10,012 sections. Times are microseconds: `--time`'s header and symbol phases and the whole link.

### Small, at eight placements of the code (`g20-small`, 7 turns; `gates-final.txt`)

Each build was linked again with all code 64, 448, 1,024 and 2,560 bytes later (`shiftchain.sh`: `./build.sh shifts …
main.c`) and with the foreign linker's unit 16, 32 and 48 bytes later, which moves its functions within their 64-byte
lines (`chain9.sh`: `./build.sh shifts … main_unit_executable.c`). Each cell is the median of 77 links; the columns are
the mean over the eight placements, the range, and at how many placements the build is above main.

| Path | Phase | main | fh6 | fh6 / main | Above main | fh5 | fh5 / main |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| vector | headers | 425.9 (419–432) | 430.0 (421–438) | 1.010 | 5 of 8 | 431.2 (426–444) | 1.013 |
| vector | symbols | 282.0 (278–288) | 277.9 (272–283) | 0.985 | 1 of 8 | 280.6 (275–286) | 0.995 |
| vector | headers + symbols | 707.9 | 707.9 | 1.000 | | 711.8 | 1.006 |
| vector | whole link | 11,081 (11,018–11,164) | 11,028 (10,957–11,157) | 0.995 | 1 of 8 | 11,063 | 0.998 |
| `--scalar` | headers | 308.5 (297–314) | 311.5 (307–316) | 1.010 | 5 of 8 | 311.4 | 1.009 |
| `--scalar` | symbols | 248.2 (212–268) | 247.5 (207–269) | 0.997 | 4 of 8 | 264.5 | 1.065 |
| `--scalar` | whole link | 10,692 (10,634–10,742) | 10,634 (10,499–10,741) | 0.995 | 2 of 8 | 10,666 | 0.998 |

The header phase is 1.0% above main's and the symbol phase 1.5% below it; together they take main's time, and the link
0.5% less. The `--scalar` rows are the control: `foreign_headers_exact` is the same code in both builds, and its phase
moved by the same 1.0%. A phase's time here follows where the build put the code as much as what the code does (the
exact symbol phase, 207 to 269 µs with one code, is buster#4392's `link_hash`).

`perfhdr.sh` sampled cycles by instruction over 4,000 links a build (`raw.tar.xz`: `ips-*.txt`, `parse-*.txt`;
`join.py`, `seg.py`). The pass's dominant loop, the sixteen name patterns, has 19,197 samples on main and 19,086 on
fh6; what remains differs by a few dozen samples an instruction over hundreds of instructions, with no single place
that costs more. (Those runs were a hold a build, so their totals are not compared.)

### Hello and many (`g18-hello`, `g18-many`, 5 turns, placements 0 and 448; `spread-final.txt`)

These links vary more from one to the next than the builds differ (the many input's header phase runs from 479 to
1,000 µs on one build), so the table has the minimum and the median of 55 links, as "placement 0 / placement 448".

| Input | Path | Phase | main, minimum | fh6, minimum | main, median | fh6, median |
| --- | --- | --- | ---: | ---: | ---: | ---: |
| hello | vector | headers | 109 / 108 | 107 / 106 | 138 / 132 | 131 / 128 |
| hello | vector | symbols | 44 / 44 | 45 / 45 | 51 / 48 | 48 / 48 |
| hello | vector | whole link | 1,047 / 1,064 | 1,047 / 1,023 | 1,330 / 1,283 | 1,276 / 1,300 |
| many | vector | headers | 479 / 480 | 499 / 520 | 648 / 627 | 653 / 734 |
| many | vector | symbols | 304 / 297 | 306 / 309 | 360 / 360 | 359 / 362 |
| many | vector | whole link | 5,542 / 5,457 | 5,550 / 5,626 | 6,038 / 6,092 | 6,004 / 6,074 |
| many | `--scalar` | headers | 256 / 257 | 229 / 235 | 432 / 448 | 404 / 418 |
| many | `--scalar` | whole link | 6,955 / 6,809 | 6,802 / 7,115 | 7,561 / 7,594 | 7,409 / 7,501 |

The many input's header phase is the one cell where fh6 is above main on every measure: 4% and 8% in the minimum, at
its two placements (fh5 had 513 and 486 against 480 and 478, `gates-earlier.txt`'s `g17-many`). The same builds'
`--scalar` header phase, whose code did not change, is 10% below main's. `perfin.sh` sampled this input with the two
builds alternating within one hold (3,000 links each; `perf-many.tar.xz`): the header stretch of `foreign_parse` has
33,509 samples on main and 34,376 on fh6 (1.026), and the difference is at one place, the instruction that waits for
a batch's section headers to arrive from memory (15,548 against 16,446 with the instruction after it); the pattern
loop and the rest are equal. The pass is bound there by memory, 2.5 MB of headers read once, and how much of the wait
the surrounding instructions overlap changed with the code around the loop. The source of the loop's body is the same
in both. A prefetch of the next batches' headers would take this out of the compiler's hands; it is not part of this
change.

### Instructions and cycles (`statin.sh`, `perf stat -r 15` of a link, user mode; `stat-fh6.txt`)

| Input | Instructions, main | fh6 | Branches, main | fh6 | Cycles, main | fh6 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| small | 57,645,542 | 57,656,954 | 9,578,239 | 9,490,276 | 23.54 M ± 2.6% | 23.23 M ± 1.2% |
| hello | 11,090,342 | 11,103,633 | 1,453,695 | 1,446,548 | 5.00 M ± 3.0% | 4.88 M ± 0.9% |
| many | 73,491,631 | 73,582,151 | 9,564,430 | 9,569,423 | 22.44 M ± 0.8% | 22.52 M ± 0.4% |

## `benchmark-foreign` (`bf.sh`, 3 rounds of 51 runs; `benchmark-foreign.txt`, `bfsum.py`)

The in-process benchmark's rows for 1, 2,000 and 102,400 workers, fh6 against main at placements 0 and 448:

| Phase | Path | fh6 / main, placement 0 | Placement 448 |
| --- | --- | --- | --- |
| headers | vector | 0.971–1.062 | 0.974–1.049 |
| symbols | vector | 0.992–1.012 (0.5 µs against 0.6 at one worker) | 1.000–1.025 |
| whole resolution | vector | 0.967–0.992 | 0.978–1.000 |
| headers | exact, unchanged code | 0.980–1.081 | 0.807–1.037 |
| whole resolution | exact | 0.983–1.005 | 0.977–1.007 |

The header rows above 1 are 6.4 to 6.8 µs and 8.3 to 8.5 µs at 2,000 workers, and 1.017 to 1.019 for 102,400 workers'
archive members; the exact path's unchanged header pass shows the same spread (its 0.807 is 1,173 to 947 µs for those
members at placement 448, where fh5's vector pass had 1,105 to 949). Every whole-resolution row of the vector path is
at or below main's.

## Tests

`tests-fh6.txt`: fh6's `test-foreign --cross-check` (6,506 checks), `test-import --cross-check`, `test-link`,
`test-bind --cross-check`, `test-dynamic --cross-check`, `test-static --cross-check` and `test-foreign-corpus` on the
9700X, all passing.

## Earlier variants (`gates-earlier.txt`, `fh2.patch`, `fh3.patch`, `fh4.patch`)

Against main `239e6bf6f` (fb) and then `8ba994fe4` (fm), the small input's vector header phase over five placements of all
code (multiples of 64 bytes):

| Variant | What differs | Headers / main | Symbols / main | Whole link / main |
| --- | --- | ---: | ---: | ---: |
| fh2 (`g14-small`) | four pushes an object, the failure built after the loop | 1.027 | 1.014 | 0.991 |
| fh3 (`g15-small`) | two pushes, the failure built inside the loop | 0.995 | 1.004 | 0.999 |
| fh4, built as fh5 (`g17-small`) | two pushes, the loop carries the failing lanes alone, the pass returns the failure | 1.024 | 1.000 | 0.992 |
| fh6 (`g18-small`) | as fh4, but the pass returns a flag and writes the failure only when it fails | 1.022 | 0.996 | 0.995 |

Placements a multiple of 64 bytes apart leave every function where it was within its line, so they agreed with each
other more than the builds did; `g20-small` above adds the three within-line placements and has the three builds in
one session.

The exact path's symbol phase was first read as a 22% loss (`g13-small`: 214 against 262 µs). It is two levels, about
210 and 265 µs, that both builds reach depending on placement (`g14-small`, `g15-small`, `g20-small`):
`annotate-scalar.txt` and `functions-scalar.txt` put it in `link_hash`'s `memcpy` of each word and the reload after
it. That is buster#4392, and neither path's code for it changed here.

## Files

- `fh6.patch`, `fh4.patch`, `fh3.patch`, `fh2.patch`: the variants.
- `mk3.sh`, `shiftchain.sh`, `finalchain.sh`, `chain6.sh`, `chain9.sh`: builds, placements and the chains that ran
  the gates. `compilers.sha256`: every compiler measured.
- `fhgate.sh`, `placements.py`, `placements2.py`, `spread.py`: the gates and their summaries (`gates-final.txt`,
  `gates-earlier.txt`, `spread-final.txt`). `inputs/` and `inputs.sh`: the three links' arguments and what made their objects (`small`'s are the
  4,097 kept objects of the garbage collection benchmark's input, `many`'s 10,000 one-line functions a file compiled
  with `-ffunction-sections`).
- `bf.sh`, `bfsum.py`, `bm.sh`, `benchmark-foreign.txt`: the in-process benchmark.
- `stat.sh`, `statin.sh`, `stat-final.txt` (fh5), `stat-fh6.txt`: instruction, branch and cycle counts.
- `perfhdr.sh`, `perfin.sh`, `join.py`, `seg.py`, `perf-many.tar.xz`, `perfann.sh`, `perfsym3.sh`, `callers.sh`,
  `loops.py`: the samples.
- `tables.py`, `census.txt`: the string tables' census.
- `tests-fh5.txt`, `tests-fh6.txt`: the linker tests on the 9700X.
- `raw.tar.xz`: every gate's and benchmark's output (`g13` to `g20`, `b2` to `b6`, `m1`), the small input's samples
  and `compilers.sha256`.
