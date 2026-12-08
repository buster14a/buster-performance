# Tape parity, pragmas (#4248): G2 and G1's code half

Raw measurements for buster14a/buster#4248's second slice (the floating-point, `assume_nonnull`, `GCC visibility` and
`GCC poison` pragmas and weak aliases named twice, on the tape path). The pull request is linked from the issue. Main is
`9662d4dd` (the branch's merge base); the heads are the branch's commits `c9c6da65` (the pragmas taken), `67ade4fe` and
`9897f671` (their common-path costs removed). After that the branch merged main `f66a3e91`, and `a38327ad` (the lexers'
rare way without recursion, which the call-graph check requires) was measured against `f66a3e91`.

## G2: sqlite3.c's plain `-c`, instructions

`g2/g2-4248.sh` on benchpress (Ryzen 7 9700X, kernel 6.18.50-2-lts, perf 7.2.9): both trees fetched from GitHub by
commit and built with `./build.sh --config Release`, each build under the lock. Then one hold (`exclusive.sh`, with
`timeout -k 5 300` inside): a warm-up compile by each build, then 21 rounds of `taskset -c 2 perf stat -x, -e
instructions:u,cycles:u,cycles:k,task-clock -- COMPILER -c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0
-DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$SQLITE $SQLITE/sqlite3.c`, main first in odd rounds and the head
first in even ones. Both objects were the same bytes in every run (`objects.txt`), and the head's says `buster tape`.
`SOURCE_DATE_EPOCH` was unset.

| head | main's instructions:u (median) | the head's | difference |
|---|---:|---:|---:|
| `c9c6da65` | 166,153,429 | 166,199,275 | +45,846 |
| `67ade4fe` | 166,153,435 | 166,233,377 | +79,942 |
| **`9897f671`** | 166,153,422 | 166,089,209 | **−64,213** |
| **`a38327ad`**, against main `f66a3e91` | 166,062,487 | 165,997,909 | **−64,578** |

Each side's 21 readings lie within 4,100 instructions of each other (`g2/*/rounds.txt`).

The paired cycles:u ratios (head over main, round by round) had medians of +1.12%, +0.07%, +1.43% and −1.03%. That
is placement, not code: `9897f671`'s `.text` is byte for byte variant `vx`'s below (`objcopy --only-section=.text`,
compared on benchpress), and in `variants/20261208T003629` the same code read main's cycles (median 72,510,354
against 72,510,229).

## Where the costs were: variants of `67ade4fe`

`variants/var-4248.sh NAME:COMMIT[:REVERT_COMMIT:FILES | :patch:PATCH]` builds each variant of the branch (one
lock hold a build) and measures all of them in one hold, 11 rounds in a rotating order, as above. The patches are in
`variants/patches/`. Instructions:u, medians:

| variant | what it changes in `67ade4fe` | instructions:u | against main |
|---|---|---:|---:|
| main `9662d4dd` | | 166,153,316 | |
| `c9c6da65` | | 166,199,094 | +45,778 |
| `67ade4fe` | | 166,233,251 | +79,935 |
| `front_old` | `c_tape_front.c` as `c9c6da65` has it | 166,146,789 | −6,527 |
| `cc_old` | `c_tape_cc.c`, `c_tape_x86.c`, `c_tape_types.c`, `c_tape_test.c` as `c9c6da65` has them | 166,285,622 | +132,306 |
| `va` | `front_segment`'s `inside` a parameter again (`a.patch`) | 166,188,988 | +35,684 |
| `vb` | the lexers' test `front_words_reserve`'s again (`b.patch`, measurement only) | 166,269,200 | +115,896 |
| `vc` | `TapeFront.name_bound` the constant again (`c.patch`, measurement only) | 166,179,735 | +26,431 |
| **`vx`** | `c9c6da65`'s front with the lexers' scan behind `word_bound` (`x.patch`) | 166,088,302 | **−64,979** |

(`va` to `vc` were measured in `variants/20261208T003358`, `vx` in `20261208T003629`, each with main and `67ade4fe`
again; main's median moved by at most 35 instructions between holds.) So the cc half of `67ade4fe` (the floating-point
pragmas' look back from the pragma instead of a store at every `{`, and one test of `TapeCC.symbol_hooks` for `#pragma
weak` and `GCC visibility`) saved 52,300, and its front half cost 86,400: `name_bound` 53,500 and `directive_mode`
44,300, while `word_bound` saved 36,000. `9897f671` is `vx` with one comment changed (the same `.text`).

## G1's code half on musl

`musl-g1/musl-g1.sh` (run in the cloud session, not a timing): every unit of the musl workload's list
(compiler-comparison-2026-11-30's `9700x/lists/musl.units`, 1,355 units, and mallocng's) compiled by main's build and
by `9897f671`'s with the record's flags. `musl-g1/differ.txt` lists the objects that differ: `math/fmaf.c`,
`math/x86_64/fmaf.c`, `nearbyint.c`, `nearbyintf.c` and `nearbyintl.c`, the units with `#pragma STDC FENV_ACCESS ON`
that the tape path now writes. The workload (`musl-bench.c`, linked statically as `musl-link.sh` links it) holds none
of them (`summary.txt`, from the link maps), and its two executables are the same bytes (sha256 `74fd242e…`), with
the same checksum, 977155734192. There is no code change to time.

## The rows

`rows/` holds the differential and `-S` rows of `tools/ci/correctness.tests` (step 0's options, `rows/gates.sh`) by
`a38327ad`'s build: 639 `tests/` units written, 0 differ, 639 the same piped; c-testsuite 198; `-S` 638 / 198 / 198 /
1,153 / 1.

## Files

- `g2/g2-4248.sh`: the G2 script, as last run (`HEAD_COMMIT` was set to each head in turn); `g2/HEAD/` its results:
  `rounds.txt` (round, build, status, then each counter's value), `hold.log` (the load and the busiest processes
  before and after the hold), `objects.txt`, `*.tree.txt` (each build's commit and executable's sha256), `host.txt`,
  build logs.
- `variants/var-4248.sh`, `variants/patches/`, and each hold's directory: `summary.txt` (mean, min and max of
  instructions:u), `rounds.txt`, `binaries.txt`, `tree-*.txt` (`git status` of each variant's tree), build logs.
- `musl-g1/`: the script (its paths are the cloud session's scratch directory), `differ.txt`, `summary.txt` and both
  executables' link maps.
- `rows/`: `gates.sh` and the rows' output.
