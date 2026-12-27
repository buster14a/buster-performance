# Can C++ overload resolution fit in 500 cycles?

**Yes for the measured subset. For all calls, 500 cycles is a plausible average with a limited margin.**
On one Ryzen 7 9700X core the prototype chose an overload in **136 user cycles** on average over the
30,668 X0 calls it could answer. When a candidate needed template deduction it took **280 cycles**.
Every choice and every winning type argument matched Clang. A quarter of calls still need more work.

Including work on calls it declined, the prototype spent **162 cycles per input call**. At the observed mix,
500 leaves room for **1,371 additional cycles per declined call** across the five units. The tightest unit
is json at **1,134**. The design should use the measured work plus a separate allowance for that missing
work. No complete compiler or X2 implementation was timed.

This is [buster#6247, part 2](https://github.com/buster14a/buster/issues/6247).
[Methods and reproduction](methods.md) · [Per-stage results](summary.tsv) · [Raw counters](raw) ·
[Budget calculation](budget.md) · [Individual answers](calls)

## What it costs

A cell gives **cycles / instructions / branch misses per answered call**. Each unit has eight code placements
and nine rounds per placement. Each measurement starts a fresh process, with types and signatures resident.
The last row weights each unit's median by its answered calls.

| Unit | Arity and deduction | Conversions | Ranking | All together | Combined cycles across placements |
| --- | ---: | ---: | ---: | ---: | ---: |
| containers | 45.9 / 110 / 0.85 | 80.8 / 179 / 1.70 | 67.6 / 171 / 1.33 | 146.5 / 435 / 2.52 | 143.1–148.4 |
| regex | 44.9 / 129 / 0.68 | 70.7 / 196 / 1.26 | 60.7 / 181 / 1.00 | 128.0 / 480 / 1.67 | 126.3–128.8 |
| ranges | 40.0 / 117 / 0.59 | 68.5 / 196 / 1.20 | 57.0 / 177 / 0.91 | 125.7 / 465 / 1.66 | 123.2–126.6 |
| llvm | 39.3 / 106 / 0.62 | 81.4 / 204 / 1.55 | 66.3 / 183 / 1.20 | 135.9 / 468 / 2.03 | 135.0–136.8 |
| json | 46.9 / 133 / 0.71 | 79.2 / 215 / 1.40 | 69.9 / 214 / 1.14 | 144.9 / 537 / 1.96 | 142.7–146.8 |
| **Weighted** | **42.7 / 118 / 0.66** | **77.1 / 202 / 1.42** | **64.8 / 188 / 1.12** | **135.7 / 482 / 1.93** | |

**Use the directly measured combined pass.** Adding the three isolated passes gives 184.5 cycles.
Each isolated pass streams a separate array over the whole unit. The combined pass uses the same three
kernels back to back with local scratch for one call. It saves about 25 retired instructions and 1.28
branch misses per choice compared with the sum. The [linked code](raw/code.txt) for deduction, conversions
and ranking totals 5,306 bytes, with a 160-byte combined loop. The prototype does not model competition
for the instruction cache from the rest of a compiler.

**Conversions were the most expensive isolated stage on all five units.** The combined pass retires
482 instructions at 3.55 instructions per cycle. For scale, 1.93 misses at the project's 25.6–35 cycles
per miss correspond to 49–68 cycles of potential branch cost, already in the observed time. A warmed
repeat takes 105 cycles with 0.97 misses. On containers alone warming cuts 146.5 to 70.6 with effectively
the same instruction count. The first traversal is the relevant one for the budget.

| Unit | Two or more after arity | Deduction tried | All attempts¹ | Extra cycles available per declined call |
| --- | ---: | ---: | ---: | ---: |
| containers | 285.9 | 363.6 | 180.5 | 1,476 |
| regex | 197.6 | 243.6 | 157.7 | 1,437 |
| ranges | 279.6 | 249.3 | 147.1 | 1,667 |
| llvm | 264.2 | 261.0 | 158.3 | 1,401 |
| json | 258.9 | 322.1 | 173.8 | 1,134 |
| **Weighted** | **250.0** | **280.4** | **161.9** | **1,371** |

The first two columns are direct combined measurements on overlapping subsets of answered calls, in cycles
per call. They include the rest of resolution as well as the named work. The last column solves the budget
at each unit's own mix. The combined threshold uses the pooled costs and counts.

¹ The attempt pass exercises 40,340 calls, including 9,672 it declines. It costs 163.42 cycles per attempted
call. Spread over all 40,708 inputs that is 161.94 cycles. The 364 list initializations and four calls over
the argument limit were excluded before entry. Their entire cost belongs to the missing work.

## How to budget the rest

Let **F** be additional cycles to finish a declined call, excluding work already charged elsewhere in the
design, and **H** any other extra cycles per call for integration. The mean across these inputs becomes

```text
161.94 + (10,040 / 40,708) × F + H
```

With H at zero and F at 1,000 it is **409 cycles**, under 500 on all five units. With F at 1,500 it is
**532**, over 500 on four units. These are sensitivity tests. Neither value of F was measured.
On json, F at 1,000 leaves just 38.5 cycles per call for H. Lookup, building signatures, calling back
into the reader, checking constraints, diagnostics and fully general conversions are outside this timed loop.

The [projection](projection.tsv) uses X0's budget counts and assumes the observed mix transfers to them.
For containers and llvm, the previous overload row was 1.57 and 7.98 million cycles. The measured work,
including attempts, projects to **0.57 and 2.53 million** before finishing the missing cases. At an extra
1,000 cycles per declined call the row would be **1.24 and 6.42 million**. The [new subtotals](budget.md)
leave that extra work visible.

For X2, keep the small sets together and use local scratch. If the remaining calls push the mean over
budget, first separate expensive substitution and user conversion requests from the ordinary path. Reuse
the result of a substitution for the same declaration, arguments and semantic context, including failure.
Measure the cost of those lookups and pauses before counting a saving. X0's small candidate sets give
little scope for a separate vector filter. No measured group mean reached 1,000 cycles. This experiment
cannot bound individual calls.

## What the choices cover

[Clang 23.1.8](methods.md#what-clang-supplies) and the C prototype agree on **30,668 of 30,668 answers**.
The other 10,040 calls have a reason for declining them. All 3,603 type arguments of the 3,016 winning
specializations match too, including 2,866 inferred arguments. The 22 extra [fixtures](fixtures.cpp)
all resolve. Errors planted separately in deduction, conversions and ranking all fail the check, as do
wrong declaration IDs planted on each real unit ([log](plants.log)).

| Unit | X0 calls | Answered | Declined | Two or more after arity¹ | Deduction tried¹ | Two or more viable¹ | X0 budget choices |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| containers | 3,025 | 2,370 | 655 | 401 | 221 | 205 | 3,134 |
| regex | 7,853 | 5,982 | 1,871 | 1,569 | 811 | 743 | 5,269 |
| ranges | 5,258 | 4,145 | 1,113 | 638 | 486 | 276 | 4,603 |
| llvm | 15,243 | 11,526 | 3,717 | 2,341 | 723 | 754 | 15,962 |
| json | 9,329 | 6,645 | 2,684 | 1,757 | 973 | 1,196 | 8,419 |
| **Total** | **40,708** | **30,668** | **10,040** | **6,706** | **3,214** | **3,174** | **37,387** |

¹ Among answered calls. The columns overlap. The [counts](coverage.tsv) come from the [per-call receipts](calls).
The last column uses a different denominator. X0's [call census](../cxx-rust-x0-6135-2026-12-23/budget/calls.tsv)
counts AST visits, including those in instantiations. Its [budget](../cxx-rust-x0-6135-2026-12-23/budget/choices.tsv)
charges settled choices once in declarations, definitions and plain bodies, plus waiting calls in class and function
instances. The timing uses actual traversed rows. Only the budget projection uses the last column.

**Selection matters.** The prototype answers 75.3% of calls but sees only 56,504 of 107,223 candidates on those
calls. Answered calls average 1.84 candidates and declined calls 5.05. Of 2,043 calls with more than eight
candidates, just 573 are answered. This is why the measurement also includes an attempt pass and separate
measurements for competition and deduction.

| First reason for declining a call | Calls |
| --- | ---: |
| Parameter pack | 3,027 |
| Non-type or template parameter | 2,028 |
| Complex conversion, including possible base conversions | 1,939 |
| Dependent pattern | 644 |
| Missing binding | 633 |
| Constraint | 459 |
| Return type needs substitution | 406 |
| List initialization | 364 |
| User conversion needed to win | 318 |
| No unique best under these rules | 186 |
| Argument, candidate or template variable limit | 34 |
| No viable candidate under these rules | 2 |

[unsupported.tsv](unsupported.tsv) splits each reason by unit and call kind. Altogether 6,283 ordinary function
calls, 1,006 member calls, 965 operators and 1,786 constructions are declined. None are claimed as errors in the input.
