# #5372: hide sets past 63 identifiers (2026-12-17)

buster14a/buster#5372, part of #4961. Branch `claude/bold-faraday-msrb4n`, head `21e6ca8c`; base main `a00a9e09`.

## The bound on main

The bound was measured in the cloud session (`buster-wf-cc` built with the guide's flags, `-march=native`). The chains
come from `scripts/chain_gen.py KIND N`: `obj` is `Bn (Bn-1 + 1)`, `fn` is `Fn(x) (Fn-1(x) + 1)`, `if` is `#if Bn == n`
and `arg` is `ID2(Bn)`.

| Chain | Last depth that compiles on main | First that fails ("macro hide-set pool exhausted") |
| --- | --- | --- |
| object-like | 63 | 64 |
| object-like, `#if` | 63 | 64 |
| function-like | 62 | 63 |
| object-like through `ID2(x) -> ID(x) -> x` | 62 | 63 |

Each token's hide set was a copied run with `hs_len` refused at 63.

## After

- Unparenthesized chains (`scripts/chain_gen_noparen.py`, object-like, `#if`, argument) compile with clang's values at 64,
  255, 256, 300, 600, 1,000 and 2,000 levels. Function-like chains in an argument, a name reached through 1,000 levels and
  applied, and a chain ending in a call that names its top (`scripts/chain_gen_more.py`) match clang at 100, 300 and 1,000.
- An argument holding a parenthesized chain still copies the set of each `)`: depth 505 compiles and 510 fails with the
  pool message. Parentheses 256 deep give wrong values already (#5373).
- Found on the way and filed: #5373 (256+ nested parentheses wrap), #5374 (`#if` with 64+ nested parentheses is false)
  and #5378 (`F(F(...))` 18+ deep is left unexpanded). All three fail the same way on main.

## 9700X (benchpress, under the lock)

- `wf_gates`, all 9 gates, one lock grant each (`scripts/5372-gates.sh`, corpora in `~/buster-fast-bench/4961-fable52`):
  PASS on head `21e6ca8c` and base `a00a9e09` (`gates/`). An earlier node-chain version, `d0cdef85`, also passed.
- Objects (`scripts/5372-ident.sh`, `ident.log`): 1,780 units (`sqlite3.c`, `shell.c`, Lua's 34, c-testsuite's 220 and
  musl's 1,524 `src` files) are byte-identical between base and head.
- Pool use, measured on the node-chain version (`scripts/5372-peak.patch`, `scripts/5372-peak.sh`): the largest set use
  at any time was under 16 words on `sqlite3.c`, under 512 on Lua and c-testsuite, and under 64 on musl, against 131,072.
  The contiguous runs use fewer words.
- `instructions:u`, `perf stat -r 3`, CPU 2, two interleaved rounds (`scripts/5372-perf3.sh`); the values repeat to
  within 10 instructions:

| Input | base `a00a9e09` | head `21e6ca8c` | change |
| --- | --- | --- | --- |
| Lua `lvm.c` | 21,897,152 | 21,859,769 | -37,383 (-0.17%) |
| Lua, 32-unit batch | 92,135,358 | 92,100,335 | -35,023 (-0.04%) |
| `sqlite3.c` | 97,145,317 | 97,146,278 | +961 (+0.001%) |

The first version linked each hide set as a chain of (identifier, parent) nodes. On `lvm.c` it retired 22,297,111
instructions (+1.8%): each test walked dependent links where main scans a contiguous run. Gathering the larger set for
unions brought that to 22,020,189 (+0.56%). Contiguous runs with in-place extension replaced it. Paired timings were not
taken. The objects are identical, and the change only affects the Prosser expander's cold path.

## Note

`buster-wf-cc` built on benchpress with `/usr/bin/clang` (23.1.1) segfaults at start-up on main too; `wf_gates` uses the
pinned clang, and so did these measurements.
