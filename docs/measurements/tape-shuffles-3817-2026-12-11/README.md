# buster#3817: `__builtin_shufflevector` by unpacks and runs on the tape path (2026-12-11)

The tape path built a shuffle with constant selectors element by element: it zeroed the result's slot, then made a
load and a store per element. Only #4042's four 32-bit lanes had a packed form. The intrinsic headers' unpacks,
casts and `_mm512_broadcast_i32x4` are shuffles, and they were among the hottest functions of the tape-built stage 2
([the claim](https://github.com/buster14a/buster/issues/3817#issuecomment-7613760499) has the profiles).

The change is [`raw/shuffles-821778713.patch`](raw/shuffles-821778713.patch), `821778713` on the vector-literal slice
`16921a993` ([its record](../tape-vector-fills-3817-2026-12-11/)). It opens as a pull request after #4941 and that
slice.

The 9700X numbers below were taken with `a68a069fd`. `821778713` differs from it in two ways:

- **A count in the guide's text is corrected.**
- **A shuffle whose `-1` selectors are scattered** has its whole result zeroed first, when that takes fewer stores
  than zeroing each hole (`tape_cc_zero_stores`), as the old code always did. `a68a069fd` zeroed every hole, which
  grew such a shuffle: every other selector of 64 bytes was 32 byte stores where 8 quadword stores do. The fixture
  has that case now (`scripts/gen-shuffles.py`'s current version), and its values at the three `-march`s changed with
  the new case.
- **The headers' wrappers are unaffected:** their `-1` tails (`_mm512_castsi128_si512`'s 48 bytes,
  `_mm512_castsi256_si512`'s 32) still take fewer stores zeroed as one run. Their code, and so the numbers here, are
  the same.

- **Unpacks:** a shuffle whose selectors are an unpack (the low or high halves of each 128-bit lane of `a` and `b`,
  interleaved) is `punpckl`/`punpckh` of that element size: SSE2's at 16 bytes, VEX's at 32 with AVX2, EVEX's at 64
  with AVX-512F (BW for bytes and words).
- **Runs:** any other shuffle is copied by its runs of consecutive elements, 16 bytes at a time through an XMM
  register, which stays loaded for a run that reads the same bytes again. Less than 16 bytes goes through r11.
- **Unchanged:** a run of one element is the load and store it was, so no shuffle's code grows.

## The wrappers' code (`raw/shuffle-code.txt`)

One copy each, from its label to its `ret`, in the stage 2 compilers below:

| Function | Before | After | Copies |
| --- | ---: | ---: | ---: |
| `_mm512_broadcast_i32x4` | 47 | 12 | 29 |
| `_mm512_unpacklo_epi32` | 48 | 12 | 31 |
| `_mm512_unpackhi_epi64` | 32 | 12 | 30 |
| `_mm512_castsi256_si512` | 31 | 15 | 40 |
| `_mm512_castsi128_si512` | 47 | 23 | 29 |
| `_mm512_castsi512_si128` | 13 | 9 | 41 |

## G2: sqlite3.c's plain `-c` (9700X, `raw/g2.txt`)

The same procedure as the vector-literal record. Medians are 181,144,176 at `55373779e` and 181,144,199 at
`a68a069fd`, a difference of +23. sqlite3.c's object is byte-identical (`438f4232...`), and sqlite3.c has no shuffle.

## Stage 2's smoke (9700X)

There are two stage 2 compilers from `a68a069fd`'s tree, all 50 units compiled by the tape path. One was built by
`55373779e` (the vector-literal slice), the other by `a68a069fd`. Their 14 smoke commands ran in three alternating
rounds (`raw/smoke-base-head.tsv`), and every command exited 0. Medians, in ms:

| Command | Base | Head | Head/base |
| --- | ---: | ---: | ---: |
| `test-baked-tables` | 5864.3 | 5632.1 | 0.960 |
| `test-bindings` | 82.1 | 82.0 | 0.999 |
| `test-branch-sizing` | 6522.0 | 5889.7 | 0.903 |
| `test-calling-convention` | 681.6 | 650.6 | 0.955 |
| `test-dataflow` | 437.0 | 435.8 | 0.997 |
| `test-diagnostics` | 241.5 | 241.5 | 1.000 |
| `test-ir` | 252.8 | 254.3 | 1.006 |
| `test-lanes` | 1557.2 | 1557.5 | 1.000 |
| `test-lexer` | 27704.0 | 26144.8 | 0.944 |
| `test-link` | 146.2 | 147.1 | 1.006 |
| `test-refinement` | 7595.0 | 7368.6 | 0.970 |
| `test-types` | 1671.4 | 1731.0 | 1.036 |
| `test-x86-encoder` | 8413.7 | 8081.9 | 0.961 |
| `test-x86-semantics` | 1926.6 | 1927.1 | 1.000 |
| **Total** | **63,095.3** | **60,144.1** | **0.953** |

### Against Tier 0

A third stage 2 was built by `a68a069fd --no-tape` (Tier 0, all 50 units). It ran against the head's in three
alternating rounds in the same session (`raw/smoke-tier0-head.tsv`). Medians, in ms:

| Command | Tier 0 | Head | Head/Tier 0 |
| --- | ---: | ---: | ---: |
| `test-baked-tables` | 7144.3 | 5708.2 | 0.799 |
| `test-bindings` | 82.4 | 82.0 | 0.996 |
| `test-branch-sizing` | 5774.7 | 5967.6 | 1.033 |
| `test-calling-convention` | 692.3 | 655.5 | 0.947 |
| `test-dataflow` | 418.1 | 452.1 | 1.081 |
| `test-diagnostics` | 163.6 | 243.1 | 1.486 |
| `test-ir` | 350.2 | 253.5 | 0.724 |
| `test-lanes` | 1366.6 | 1557.4 | 1.140 |
| `test-lexer` | 26113.5 | 26287.7 | 1.007 |
| `test-link` | 303.1 | 145.7 | 0.481 |
| `test-refinement` | 7626.1 | 7361.4 | 0.965 |
| `test-types` | 1710.1 | 1725.9 | 1.009 |
| `test-x86-encoder` | 6919.5 | 7933.8 | 1.147 |
| `test-x86-semantics` | 1822.9 | 1922.2 | 1.054 |
| **Total** | **60,487.2** | **60,296.1** | **0.997** |

#4252's G1 code half has moved as follows:

- 1.29 at `e861b221b` ([record](../tape-selfhost-g1-4252-2026-12-11/));
- 1.039 with the vector literals;
- 0.997 now.

The tape-built stage 2 is level with Tier 0's on the bootstrap's smoke. The largest gaps left are:

- `test-diagnostics` 1.49 (0.24 s);
- `test-x86-encoder` 1.15;
- `test-lanes` 1.14.

Tier 0's lead there is its inlining of the intrinsics' wrappers.

## Correctness

- **`tests/tape/selfhost/shuffles.c`**, generated by `scripts/gen-shuffles.py`, which reproduces the file byte for
  byte. It runs in test-tape's driver table at x86-64-v4, -v3 and -v2 against clang -O0's values. It covers:
  - every unpack shape;
  - runs of several shapes;
  - six fixed random selectors;
  - `-1` selectors;
  - the headers' unpacks, casts and broadcasts.
- **The same fixture's `.text`** is identical by `--tape-pipe`, `-g`, and `-S` assembled by clang, at all three
  `-march`s.
- **Three planted faults** were each caught at v4 and v2:
  - low and high unpacks swapped;
  - a run crossing from `a` into `b`;
  - a held register never reloaded.
- **Local checks on `a68a069fd`** (test-tape, test-assembly-output, CI's five tape rows by the Develop, ASan and MSan
  builds, call graph, container qualification): all pass, 0 sanitizer reports, 0 cycles, `units=50 smoke=14 probes=5
  comparisons=10 executions=10` with 50 units by the tape path (`raw/local-checks-a68a069fd.txt`).
- The qualification on the 9700X (`raw/qualification-9700x-a68a069fd.txt`, the bootstrap row's settings): PASS, 50
  units by the tape path.

## Rebased on main `4ec7c5080` (2026-12-11)

After #4941 merged, the vector-literal slice was rebased onto main `4ec7c5080` as `e5195def9`, and this slice onto
it as `cb5d2d9cd`. The rebase applied cleanly. The three PRs it brought in (#4923, #4925, #4926) change no shuffle
code. G2 on the 9700X, by the same procedure, each a Zen 5 bundle build; sqlite3.c's object is byte-identical in each:

| Build | First run (`raw/g2-rebased-4ec7c5080.txt`) | Second run (`raw/g2-rebased-4ec7c5080-second.txt`) |
| --- | ---: | ---: |
| main `4ec7c5080` | 181,234,200 | 181,234,229 |
| the vector literals `e5195def9` | 181,234,204 (+4) | |
| this slice `cb5d2d9cd` | 181,234,211 (+11) | 181,234,224 (-5) |

Local checks on `cb5d2d9cd` (`raw/local-checks-cb5d2d9cd.txt`): test-tape `--cross-check` (343 programs),
test-assembly-output (257 checks, 0 failures), CI's five tape rows by the Develop, ASan and MSan builds (all pass, 0
sanitizer reports), `check-call-graph` (0 cycles), and `tools/ci/selfhost.c`'s qualification in the container:
`units=50 smoke=14 probes=5 comparisons=10 executions=10`, all 50 units by the tape path.
