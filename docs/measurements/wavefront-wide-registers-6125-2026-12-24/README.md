# Vectors of 32 and 64 bytes in registers (buster#6125, S1's third pull request), 2026-12-24

The pull request teaches the register allocator and the emitter of `buster-wf-opt` such vectors. No C source makes one yet, so programs
get neither faster nor slower, and what had to be measured is what the new code costs functions without them. The objects of
SQLite, Lua and RAD (38 units) are byte for byte `main`'s, and so is `buster-wf-cc`.

## Compile time

The head that merges, `review/`:

`buster-wf-opt -O2`, head `aec9a84d4` over its base `a4b4b48fd` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `bcf59166cc939e69`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0027 | 1.0025 | 0.9952 | 0.9997 | 0.9965 | 1.0033 | 1.0029 | 0.9975 | **1.0000** | 1.0033 | 1.0005 | 0.45% |
| lua33 | 1.0035 | 1.0042 | 1.0014 | 0.9968 | 0.9970 | 0.9950 | 0.9987 | 0.9986 | **0.9994** | 1.0042 | 1.0009 | 1.33% |
| radbin | 1.0012 | 1.0036 | 0.9962 | 0.9958 | 0.9996 | 1.0022 | 0.9954 | 0.9936 | **0.9985** | 1.0036 | 1.0007 | 0.46% |
| lnk | 0.9997 | 1.0041 | 0.9953 | 0.9970 | 0.9988 | 1.0026 | 0.9970 | 0.9938 | **0.9985** | 1.0041 | 1.0004 | 0.45% |

Within the 1% gate: the slowest placement reads 1.0042.

`ratios.txt` has all three sweeps' ratios without rounding, from their samples by `ratios.py`. The highest here is 1.004181. `sqlite3.c` at `p0`
reads 1.002651, and 1.001464 when that placement is timed again with twice the copies, as the sweep does with one over 1.01.

The pull request's first head, `final/`:

`buster-wf-opt -O2`, head `940d606e5` over its base `a4b4b48fd` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `63ba8a39c1b009ae`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0100 | 1.0019 | 1.0063 | 0.9995 | 0.9948 | 0.9992 | 1.0026 | 0.9963 | **1.0013** | 1.0100 | 1.0009 | 0.57% |
| lua33 | 1.0019 | 1.0050 | 1.0004 | 0.9980 | 0.9991 | 0.9994 | 1.0021 | 0.9965 | **1.0003** | 1.0050 | 1.0004 | 0.53% |
| radbin | 1.0041 | 1.0041 | 0.9982 | 0.9963 | 0.9969 | 0.9990 | 0.9969 | 0.9971 | **0.9991** | 1.0041 | 1.0001 | 0.68% |
| lnk | 1.0004 | 1.0034 | 1.0010 | 0.9981 | 0.9978 | 0.9989 | 0.9973 | 0.9955 | **0.9990** | 1.0034 | 1.0003 | 0.51% |

Within the 1% gate: the slowest placement reads 1.0100.

Its 1.0100 is 1.009997, and one of the head's four copies there reads 1.0187 of `main`'s mean, the others 1.0060 to 1.0078. The review asked
not to let the rounding decide. The commit after it changes one function that these units never run, which moved the code behind it, and
`p0` lost the 0.7%. So that was where the code lay.

## Instructions

User-space instructions of one process (`counters.sh`, `perf stat -r 10`, three times each; the counts repeat to within 250):

| unit | `main`, `a4b4b48fd` | first version, `9b5136e8b` | the pull request's first head, `940d606e5` |
| --- | ---: | ---: | ---: |
| `sqlite3.c` | 412,731,833 | 414,221,386 (+0.36%) | 412,991,468 (+0.06%) |
| `lnk.c` | 501,695,805 | 503,388,458 (+0.34%) | 500,879,049 (-0.16%) |

The last commit changes nothing that these units run. `counters.txt` has the cycles and mispredicted branches too. The first version was within the gate as well, but its 0.35% were for nothing.
They came from small things on every operation, call and function:

- **A second loop for functions with wide values.** It called the same large function as the loop for all others, and with two
  callers clang no longer builds that function into the loop. One loop with a table for each kind of function does both.
- **A test of every operation's width** in the emitter's first loop over a function. Only functions for a target with AVX can have a
  wide one, so a scan with vector instructions looks for them there, and not at all in others.
- **Each argument** computed a spill slot's address that few need, and wrote a flag to memory.
- **A scalar loop over 64 registers,** 40 before, for each block whose variables have homes. It is four vector comparisons now, and
  finding the arguments that are in their register already is one.

### The first version's sweep

`buster-wf-opt -O2`, head `9b5136e8b` over its base `a4b4b48fd` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `038fd381a8fb10e1`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0075 | 1.0019 | 0.9996 | 1.0028 | 1.0009 | 1.0012 | 1.0028 | 1.0035 | **1.0025** | 1.0075 | 0.9996 | 1.09% |
| lua33 | 1.0021 | 1.0039 | 1.0003 | 0.9993 | 1.0018 | 1.0030 | 1.0011 | 1.0027 | **1.0018** | 1.0039 | 1.0004 | 0.51% |
| radbin | 1.0029 | 1.0018 | 0.9983 | 1.0018 | 1.0037 | 1.0033 | 0.9974 | 1.0027 | **1.0015** | 1.0037 | 1.0000 | 0.67% |
| lnk | 1.0035 | 1.0007 | 0.9978 | 1.0005 | 1.0025 | 1.0035 | 1.0001 | 1.0022 | **1.0014** | 1.0035 | 1.0006 | 0.93% |

Within the 1% gate: the slowest placement reads 1.0075.

## Random programs

`programs/`: C programs whose functions pass 32- and 64-byte vectors, structures of one, and scalars by value, up to eleven at a time,
some with `alloca`. 1,000 seeds, each for `x86-64-v3` and `-v4`: this compiler's code paired with another's in both directions, and with
itself, prints what the other compiler's prints alone. That is clang 23.1.8, and gcc 13.3 for the 277 seeds whose program clang's own
code crashes: after an `alloca` of an odd size it doesn't align such arguments on the stack.

```sh
DRIVER=buster-wf-opt programs/one.sh SEED        # or one-gcc.sh
```

## Planted mistakes

`mistakes/`: 165 mistakes in the new code, one at a time in four rounds, and the test that finds each (`results.tsv`, after the tests that
the rounds led to). 154 are found. The other eleven change nothing that matters:

| Mistake | Why it does no harm |
| --- | --- |
| `emit-free-vector-clean`, `emit-needs-no-calls` | the code was needless, and is gone |
| `text-level-prefix` | the reader refuses the rest of a longer word one step later |
| `evict-allowed` | registers that a value may not have carry the highest weight, so they are never the least |
| `pref-any-class` | a preference is a hint: another free register is as right |
| `emit-stay-check` | a register is moved to itself |
| `run-frame-end` | says only where the machine interpreter notices an access that is wrong already |
| `scan-wide-only` | only functions that pass a wide argument and have no wide value lose a `vzeroupper`, and the function they call has cleared the upper halves |
| `used-after`, `home-pos-late` | an operation's own operands are protected twice, there and by their reader |
| `used-masks-too` | no operation borrows a mask register before masks are values |

`ARCHIVED.tsv` says how to get the three sweeps' samples.
