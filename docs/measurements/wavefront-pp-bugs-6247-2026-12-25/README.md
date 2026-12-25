# Wavefront: preprocessor bugs that C++ shares with C (buster #6247 part 1, #6417)

What the pull request states with numbers. The timings and hardware counters are from the Ryzen 7 9700X. Answers and instruction counts are
from a cloud container (4 CPUs, AVX-512), with clang 23.1.4.

- **`table.txt`, `manifest`, `raw.tar.xz`:** the sweep that decides: `buster-wf-cc` of aec1da553 over `main` e91559581. All 64 cells are
  within 1%; the slowest reads 1.0097. The pull request's next commit, d289cc82e, changes one comment.
- **`earlier/`:** the sweeps of three earlier heads, each over the gate, over `main` 2890cac3e (02619f4d6) or 9f10350c5. Each was
  followed by a change of the code, never by a second try of the same code.

  | Head | Slowest | What changed next |
  | --- | ---: | --- |
  | 02619f4d6 | 1.0113, shell | the form of a condition is checked with masks and a prefix sum |
  | 0796d9e4d | 1.0168, sqlite3 | a macro call's end and its commas come from one prefix sum |
  | b681329c6 | 1.0218, sqlite3 | a call of a variadic macro ends in the fast path |

  A sweep of 8fd946118, between the first two, was stopped halfway when a review changed the code. It was over the gate at p0 (lua33
  1.0180, ctest220 1.0128, musl1336 1.0114) and p1584 (sqlite3 1.0135). Its raw samples weren't kept. The new functions then moved
  behind the hot sections.

- **`why/`:** what sqlite3.c paid for at b681329c6.
  - `counters.csv`: 572,000 more instructions at both placements, and 1.3% more cycles at p2640 alone, with 4.8% more `bp_l2_btb_correct`
    and 4.1% more op-cache misses there.
  - `without-check.csv`: the same head without the check of operands that don't count (#5916). Still 1.0174 at p2640, so the check
    wasn't the cause.
  - `sqlite3-counts.txt`: exact counts by function in the container, only 222,000 more. `headers-counts.txt`: the headers alone, with
    the 9700X's own ones mounted, cost the same as with the container's.
  - The rest is `assert`: glibc 2.44, which the 9700X has, defines `assert(...)` with `NDEBUG`, a variadic macro, and the container's
    older glibc `assert(expr)`. The fast search for a call's end took exact counts of arguments only, so each of the 7,000 asserts
    went the slow way.
  - `walk.csv`: the slow search as a walk over the parentheses, in place of the prefix sum: the same time on sqlite3.c, 0.6% more on
    c-testsuite. Not taken.
- **`faults-call-search.py`:** twelve faults planted in the search for a call's end. `wf_vl_call_edge` catches them all.
- **`edge.py`:** 4,969 conditions of 1 to 80 tokens. **`dead2.py`:** random conditions with operands that don't count. **`calls_edge.py`:**
  4,000 calls whose length is around 64 tokens. Each asks clang, and `dead2.py` gcc too. The only differences left are #6208's.

The scripts have the container's paths in them; they are here as the record of what ran.
