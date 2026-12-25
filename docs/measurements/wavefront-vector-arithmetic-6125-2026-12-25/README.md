# The rest of the arithmetic on vectors (buster#6125, S1's seventh pull request), 2026-12-25

The pull request gives the optimizer, `buster-wf-opt`, 87 more operations on vectors: shifts by a count for each lane, conversions, minima and
maxima, fused multiply-adds, square roots and roundings, and permutes. Integer division is written with them. No C source makes one of these
operations yet, so programs get neither faster nor slower, and what had to be measured is what the new code costs functions without them. The
objects of SQLite, Lua and RAD (`radbin`, `raddbg`, `lnk`) are byte for byte `main`'s, and so is `buster-wf-cc`.

## Compile time

`buster-wf-opt -O2`, head `cf9445719` over its base `e91559581` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `c054aa6b330f4c41`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0000 | 1.0008 | 1.0051 | 0.9990 | 1.0043 | 1.0004 | 1.0011 | 0.9986 | **1.0012** | 1.0051 | 1.0003 | 0.51% |
| lua33 | 1.0000 | 1.0004 | 1.0022 | 0.9992 | 1.0011 | 0.9977 | 1.0004 | 1.0014 | **1.0003** | 1.0022 | 1.0000 | 0.58% |
| radbin | 0.9989 | 1.0003 | 1.0006 | 0.9991 | 1.0034 | 1.0000 | 0.9980 | 0.9985 | **0.9998** | 1.0034 | 0.9995 | 0.50% |
| lnk | 1.0016 | 1.0009 | 1.0036 | 0.9989 | 1.0031 | 0.9991 | 1.0012 | 1.0009 | **1.0012** | 1.0036 | 0.9994 | 0.45% |

Within the 1% gate: the slowest placement reads 1.0051.

`ratios.txt` has the 32 ratios without rounding, from the samples by `ratios.py`. The highest is 1.005068, `sqlite3.c` at `p1056`.

The pull request's changes to the compiler are line for line those of the timed head, but for three lines of the IR's interpreter, which only tests
have. `main` has had other fixes since, which both sides have then.

## Integer division through floating point

No instruction divides integers lane by lane. [The design](https://github.com/buster14a/buster/blob/main/docs/wavefront-vectors.md#integer-division)
has the steps and the proof that every quotient is exact. `division/` has the prototype, written with intrinsics before the plan.

**What it costs** (`divtime.c`, `run-div.sh`), in cycles for each quotient on the 9700X, over arrays of 16 KB, the median of 31 runs. Three
repeats agree within 0.01 (`div-9700x.txt`). "All sizes" are numbers of every length, "small" ones are below 1000, divided by 1 to 100:

| Type | Values | Scalar loop | Through floating point |
| --- | --- | ---: | ---: |
| `uint64_t` | All sizes | 7.92 | 1.30 |
| | Small | 6.00 | 1.31 |
| `int64_t` | All sizes | 7.82 | 1.48 |
| | Small | 6.00 | 1.48 |
| `uint32_t`, `int32_t` | Both | 6.0 | 0.55 |
| `uint16_t` | Both | 4.00 | 0.20 |
| `int16_t` | Both | 6.00 | 0.20 |

**Whether it is exact:**

| Program | What it tries | Result |
| --- | --- | --- |
| `div.c` | Every pair of 16 bits with and without a sign, and 1.44 billion pairs of 32 and 64 bits: numbers of every length, numbers next to powers of two, and dividends next to a multiple of the divisor | None wrong |
| `div.c` with `-frounding-math -DMODE=1`, `2`, `3` | The same with the processor rounding down, up and towards 0: every pair of 16 bits, and 2.88 billion pairs of 32 and 64 bits in each mode and to nearest | None wrong |
| `small.c` | The way for 64 bits at a small scale, where every pair can be tried: 12 and 14 bits with a significand of 11 | None wrong |
| `small.c` with 1, 2 or 3 behind the bits | The same with one safeguard left out: no smaller quotients, one round, no last step | Some are wrong each time |
| `zero.c` | Divisors of 0 and the least number by -1 | No trap |

## Planted mistakes

`mistakes/` has two rounds, one mistake at a time each, and the test that finds it.

**By hand** (`changes.py`, `results.tsv`): 107 in the compiler, and 35 in the test's reference, in the number code below it and in the division.
128 were found at once and 7 after a new test. 7 are left:

| Mistake | Why |
| --- | --- |
| `least_integer_first` | what lies just below the least integer gives that one, and a number that doesn't fit gives the same bits. The code is simpler now |
| `fused_not_fused` | clang makes one fused operation of `x * y + z` by itself. With the product in a `volatile` it is found |
| `quarter_0_extracted` | right, but an instruction where a move does |
| `turn_picks_the_last` | an operation that has the variable twice can be turned to either place |
| `lost_bit_left_out`, `_past_128` | of a `double` another bit is still there, so that the rounding sees it. Past 256 places it isn't, and that mistake is found |
| `margin_twice_as_large` | the division's proof has room for that |

**By a program** (`auto.py`, `automatic.tsv`): 300 single changes of an operator, a number or a condition, picked at random out of 1,098 in the lines
that the pull request adds to the compiler and in the reference. 246 were found, and 4 don't compile. One of the other 50 made code slower and
nothing said so, and a new test finds it. The rest changes nothing: counters of the test, guards against input that the verifier refuses, and
comparisons where equal numbers give equal bits. `mini.c` calls only the tests of vectors. It builds in 6 s where the whole test takes 28,
since clang leaves out all functions that nothing calls.

What the rounds led to:

- **Nothing that ran had its result in a variable's register alone,** where the selection learns only later which operand is written over. Each
  operation with three operands has such functions now, with each operand in turn.
- **The rules that only save a copy had too few tests.** A self-test counts the instructions of a loop's turn for each operand, as a phi and as a
  variable.
- **B2's checker** never got a permute turned over its second table, which no instruction can write over.
- **At `-O0` the test itself was wrong.** clang's `_mm_fmsub_ps` is a negation and `vfmadd` there, which flips the sign of a NaN, and `vfmsub`
  doesn't. The test runs the instructions themselves now.
