# Pasted names in a macro's plan (buster#6207), 2026-12-28

A macro's plan in the wavefront preprocessor wrote `G(NAME_ ## x)` out before anything knew what the paste makes, so a macro's name was
replaced too late: other values with exit 0, or valid code refused. The fix lets the plan end where a paste in an argument names a macro.
This record has its timings, its checks and what the first version cost.

- The reviewed head is `940e5be71` of `buster14a/buster`, over `ae2a72ab9`. An earlier head was `c166ec0d5`, over `1c4e6c05d`.
- The machine is `benchpress`, a Ryzen 7 9700X, under its lock. All timings are `wf_bench --sweep`'s.

## Speed

`sweep-cc-reviewed/report.md` is the reviewed head's `buster-cc` on eight corpora: means 0.9995 to 1.0041 of main, slowest placement
1.0077 (gate: 1.01). `sweep-opt-reviewed/report.md` is its `buster-opt -O2` on five: means 0.9990 to 1.0016, slowest 1.0075.
`sweep-cc/report.md` is the earlier head's, from before the review's fixes: means 0.9991 to 1.0026, slowest 1.0069.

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

The first head was reviewed, and the tests that the review asked for found two more wrong expansions. `940e5be71` has both fixed. These are its
results.

- `scripts/fuzz.py CXX SEED UNITS` makes random macros that hand on pasted names, calls, commas and parentheses, and compares the
  tokens with clang's and gcc's where these agree. `scripts/reduce.py` shrinks a failure. With `FZ_WARM=1` each macro is used once
  first, so later plans take over plans that are there. `scripts/cmpgen.sh` compares the driver with one that makes no plans:

  | seed | macros | expansions | families wrong | without plans |
  | --- | --- | --- | --- | --- |
  | 201 | warm, all parentheses match | 128,218 | 17 | the same 17 |
  | 203 | with `#`, all parentheses match | 78,571 | 7 | the same 7 |
  | 202 | warm, with `#` | 45,925 | 20 | 3 of them |

  The families that are wrong either way are buster#6635 (a macro stays hidden for longer than in clang and gcc). The other 17 of seed 202
  have a macro whose own parentheses don't match. I didn't reduce these; eleven such families of other seeds that I did were buster#6634. For comparison, on seed 1 (not warm) 36
  families were wrong with main's rules for C, 26 with main's C++ mode and 2 with the reviewed head.
- `scripts/cfuzz.py CC SEED UNITS` does it in C, with strings as results: four units with a common header, one by one and in one
  process, whose cache hands plans from unit to unit. Seed 41 has 35,234 strings in 600 groups, all clang's, and no object differs between the two ways.
  With `__COUNTER__` in the arguments there are differences, all of one kind, which main has too: a dropped argument takes no number (buster#6634).
- `scripts/corp.py objects A B`: the eight corpora's 1,722 objects are the same bytes with base and head. `census` shows no more calls that leave
  their plan.
- `planted-faults.txt` (`scripts/mutate.py`): 32 faults, one at a time. The fixtures `values/pp_tmpl.c` and `values/macro_nest.c` see each
  of them, and `wf_cxx_check --generate` with 1,000 units sees 7.
