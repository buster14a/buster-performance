# buster#3817: vector literals filled whole on the tape path (2026-12-11)

The tape path's code for a vector compound literal whose list is all zeros, or one name listed once per element: the
intrinsic headers' `_mm512_setzero_si512` and `_mm512_set1_epi32` (`(__m512i)(__v16si){ __s, __s, ... }`), which the
compiler's own sources call about 5,650 times. The change is
[`raw/vector-fills-16921a993.patch`](raw/vector-fills-16921a993.patch): `16921a993` on the session branch's
`f27424331` (buster#4941's head). It is to open as its own pull request once #4941 merges.

Every 9700X number here was taken with `55373779e`: the same compiler sources less a test fixture
(`tests/tape/vector-fills/windows.c`), its row in `c_tape_test_cases.inc` and the guide's sentence on it, on
`816cbed38` where the rebased commit sits on `f27424331` (two CI commits of tests and guides, and
`c_check_units_test.c`'s stand-in). The base is `e861b221b` (`g2-d8554f600`'s tree, its sources checked equal).

## What the code is

`raw/set1-code.txt` has both stage 2 compilers' `_mm512_set1_epi32` and `_mm512_setzero_si512` (unit 0):

- `_mm512_set1_epi32`: 49 instructions before (eight zero stores of the slot, sixteen `mov`/store pairs, a 64-byte
  load), 11 after: `vpbroadcastd %ebx,%zmm15` from the parameter's home register, one 64-byte store, the 64-byte load.
- `_mm512_setzero_si512`: 21 before (the slot zeroed twice, then the load), 8 after: `vpxor`, one store, the load.

What remains: the literal's value is still an object in the frame, so the broadcast's register is stored to the slot
and the result loaded back (`vmovdqu64` there and back). A 16-byte zero list is the two zero stores it was. Keeping
the values in registers is #3820's homes for vectors, not this change.

## G2: sqlite3.c's plain `-c` (9700X, `raw/g2.txt`)

`measure-compile --runs 3` medians of user instructions, three orders, pinned to CPU 2, Zen 5 bundle builds:

| Order | `e861b221b` | `55373779e` |
| --- | ---: | ---: |
| forward | 181,144,175 | 181,144,214 |
| reverse | 181,144,215 | 181,144,196 |
| forward | 181,144,182 | 181,144,188 |

+14 instructions (medians 181,144,182 and 181,144,196); sqlite3.c's object is byte-identical (`438f4232...`). sqlite3.c
has no vector literal; the new code sits in `tape_cc_compound_open` (cold) and a `}` case of `tape_cc_operand_slow`.

## Stage 2's smoke (9700X)

Two stage 2 compilers built from `55373779e`'s tree, all 50 bootstrap units compiled by the tape path
(`scripts/s2.sh`: `g1-p17`'s sources and Release flags less `-O3`/`-Wall`/`-Werror`, `--lanes 1`, pinned, then
linked as `tools/ci/selfhost.c` links), one by `e861b221b` and one by `55373779e`. `scripts/smoke2.sh` ran
`selfhost.c`'s 14 smoke commands by each, one exclusive hold per command and binary, the binaries alternating, three
rounds (`raw/smoke-base-head.tsv`); every command exited 0. Medians, ms:

| Command | Base | Head | Head/base |
| --- | ---: | ---: | ---: |
| `test-baked-tables` | 8893.2 | 5862.4 | 0.659 |
| `test-bindings` | 86.8 | 81.0 | 0.933 |
| `test-branch-sizing` | 8047.5 | 6529.2 | 0.811 |
| `test-calling-convention` | 775.9 | 643.5 | 0.829 |
| `test-dataflow` | 471.0 | 446.5 | 0.948 |
| `test-diagnostics` | 249.0 | 244.6 | 0.983 |
| `test-ir` | 415.9 | 255.4 | 0.614 |
| `test-lanes` | 1568.6 | 1558.9 | 0.994 |
| `test-lexer` | 34180.9 | 26468.1 | 0.774 |
| `test-link` | 199.3 | 147.2 | 0.739 |
| `test-refinement` | 9615.7 | 7529.4 | 0.783 |
| `test-types` | 1917.1 | 1726.3 | 0.900 |
| `test-x86-encoder` | 9376.5 | 8566.3 | 0.914 |
| `test-x86-semantics` | 2179.0 | 1947.2 | 0.894 |
| **Total** | **77,976.4** | **62,005.9** | **0.795** |

### Against Tier 0 (#4252's G1 code half)

A third stage 2 by `55373779e --no-tape` (the full pipeline's Tier 0, all 50 units) against the head's, two rounds in
the same session (`raw/smoke-tier0-head.tsv`), means, ms:

| Command | Tier 0 | Head | Head/Tier 0 |
| --- | ---: | ---: | ---: |
| `test-baked-tables` | 7096.1 | 5939.8 | 0.837 |
| `test-bindings` | 82.2 | 81.6 | 0.993 |
| `test-branch-sizing` | 5840.0 | 6306.3 | 1.080 |
| `test-calling-convention` | 691.7 | 651.4 | 0.942 |
| `test-dataflow` | 417.8 | 452.4 | 1.083 |
| `test-diagnostics` | 163.9 | 230.2 | 1.405 |
| `test-ir` | 351.7 | 257.0 | 0.731 |
| `test-lanes` | 1367.9 | 1559.1 | 1.140 |
| `test-lexer` | 26040.2 | 27521.6 | 1.057 |
| `test-link` | 302.9 | 150.0 | 0.495 |
| `test-refinement` | 7626.6 | 7589.5 | 0.995 |
| `test-types` | 1708.3 | 1751.0 | 1.025 |
| `test-x86-encoder` | 6906.7 | 8332.2 | 1.206 |
| `test-x86-semantics` | 1822.0 | 1953.3 | 1.072 |
| **Total** | **60,418.1** | **62,775.3** | **1.039** |

The tape path's stage 2 was 1.29 times Tier 0's before (`tape-selfhost-g1-4252-2026-12-11`); it is 1.039 now.
`test-x86-encoder` (1.206) and `test-diagnostics` (1.405, 0.2 s) are the largest gaps left; much of the encoder's is
the intrinsics' out-of-line calls, which #3817's other claim (inlining `always_inline` callees) is about.

## Correctness

- `tests/tape/selfhost/vector-fills.c` (test-tape's driver table) at x86-64-v4, -v3 and -v2: every shape, lists that
  aren't one name's, a literal as an operand, an argument and an object whose address is written; clang -O0's
  values. Its objects' `.text` is the same by `--tape-pipe`, `-g` and `-S` assembled by clang, at v4 and v3.
- `tests/tape/vector-fills/windows.c` (one of test-tape's programs): lists of 64 zeros and 64 names read ahead across
  the windows' edges, at each window size, piped and by the `-Wall` variant.
- Two planted faults: a 64-bit broadcast encoded with the 32-bit one's opcode and W1 (undefined: test-tape stopped on
  SIGILL), and a broadcast from 4 bytes past the slot (test-tape's vector programs and the fixture's values at v4 and
  v3 both failed).
- `-Wall`: a name read only in a list keeps its uses (`-Wunused-variable` quiet), and one read uninitialized still
  leaves for `-Wuninitialized`, as before.
- `raw/local-checks-55373779e.txt`: test-tape `--cross-check`, test-assembly-output (257 checks), CI's five tape rows
  by Develop, ASan and MSan Release builds (0 sanitizer reports), `check-call-graph` (0 cycles), and
  `tools/ci/selfhost.c`'s qualification in the container: PASS, 50 units by the tape path.
- On `16921a993`: test-tape `--cross-check` (342 programs), test-check-units (3,062 checks), and the qualification on
  the 9700X (`raw/qualification-9700x-16921a993.txt`, the bootstrap row's settings): PASS, `units=50 smoke=14 probes=5
  comparisons=10 executions=10`, all 50 units by the tape path.

## Rebased on main `4ec7c5080` (2026-12-11)

After #4941 merged, the slice was rebased onto main `4ec7c5080` as `e5195def9`, and the shuffles onto it as
`cb5d2d9cd`. The rebase applied cleanly. The three PRs it brought in (#4923, #4925, #4926) change no vector code.

G2 on the 9700X, by the same procedure, each a Zen 5 bundle build; sqlite3.c's object is byte-identical in each:

| Build | First run (`raw/g2-rebased-4ec7c5080.txt`) | Second run (`raw/g2-rebased-4ec7c5080-second.txt`) |
| --- | ---: | ---: |
| main `4ec7c5080` | 181,234,200 | 181,234,229 |
| this slice `e5195def9` | 181,234,204 (+4) | |
| the shuffles `cb5d2d9cd` | 181,234,211 (+11) | 181,234,224 (-5) |

Local checks on `cb5d2d9cd` (`raw/local-checks-cb5d2d9cd.txt`): test-tape `--cross-check` (343 programs),
test-assembly-output (257 checks, 0 failures), CI's five tape rows by the Develop, ASan and MSan builds (all pass, 0
sanitizer reports), `check-call-graph` (0 cycles), and `tools/ci/selfhost.c`'s qualification in the container:
`units=50 smoke=14 probes=5 comparisons=10 executions=10`, all 50 units by the tape path.
