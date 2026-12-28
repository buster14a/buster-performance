# Pasted names in a macro's plan (buster#6207), 2026-12-28

A macro's plan in the wavefront preprocessor wrote `G(NAME_ ## x)` out before anything knew what the paste makes, so a macro's name was
replaced too late: other values with exit 0, or valid code refused. The fix lets the plan end where a paste in an argument names a macro.
This record has its timings, its checks and what the first version cost.

- Base `1c4e6c05d`, head `c166ec0d5` of `buster14a/buster`. Later commits of the pull request change fixtures and documents only.
- The machine is `benchpress`, a Ryzen 7 9700X, under its lock. All timings are `wf_bench --sweep`'s.

## Speed

`sweep-cc/report.md` is `buster-cc` on eight corpora: means 0.9991 to 1.0026 of main, slowest placement 1.0069 (gate: 1.01).

The first version (`first-version-report.md`, head `2a07640c3`) failed on RAD's `radbin`: mean 1.0084, slowest 1.0115. Counted
instructions, not samples, found the causes. `perf record` was too noisy for 1%, and `step/step.c` (a single-stepper that
counts instructions by address) named them:

| cause in the first version | cost | now |
| --- | --- | --- |
| No plan where a callee drops an argument with a pasted name in it. RAD's `DumpSubset` is such a macro. | about 66,000 instructions for each of 22 calls | a plan, if the same paste stands elsewhere in it and is checked there |
| Every paste went through a general helper, called through memory. | not counted alone | ordinary pastes run main's own loop |
| Each plan was searched for parentheses that don't match. | not counted alone | only once the unit has a macro whose own parentheses don't match |

A reduced copy of `DumpSubset` gave no hint of its cost. It showed only in the real unit, whose arguments are large.

## Checks

- `scripts/fuzz.py CXX SEED UNITS` makes random macros that hand on pasted names, calls, commas and parentheses, and compares the
  tokens with clang's and gcc's where these agree. `scripts/reduce.py` shrinks a failure. Families that were wrong:

  | seed | expansions | main's rules for C | main's C++ mode | head |
  | --- | --- | --- | --- | --- |
  | 1 | 24,917 | 36 | 26 | 2 |
  | 777 | 25,288 | not run | not run | 5 |
  | 5 | 23,917 | not run | not run | 4 |
  | 11, with `#` | 26,262 | not run | not run | 3 |

  The reduced ones of the head are buster#6634 (a dropped argument with parentheses that don't match) or buster#6635 (a macro stays
  hidden for longer than in clang and gcc). Without any plan 4 of seed 777's and 1 of seed 5's are wrong too.
- `scripts/corp.py objects A B`: the eight corpora's 1,722 objects are the same bytes with base and head. `census` shows no more calls that leave
  their plan.
- `planted-faults.txt` (`scripts/mutate.py`): 29 faults in the new code, one at a time. The fixtures `values/pp_tmpl.c` and
  `values/macro_nest.c` see each of them. `wf_cxx_check --generate` with 1,000 units sees four.
