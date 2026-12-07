# A chain of `||` or `&&` comparisons with constants in the full pipeline's branch fold (2026-12-07)

What the checker's common warnings spend on one long left-associative chain such as `a == 0 || a == 1 || ...`, by its
length and its operands' shape. The evidence for buster#4414; found beside the phi evaluation
(`phi-block-parameters-2026-12-07`).

**Not 9700X measurements.** buster main `c479787d`, `./build.sh --config Release` (compiler SHA-256
`9cf15d80f9540d93bb1dbb92b7da760399898c83822a08b1e43b20c365a2c972`), in a cloud container (4 CPUs, a Xeon at 2.1 GHz),
wall time of the whole process, best of three, unpinned. Read them for their growth and their ratios. clang is Ubuntu
clang 23.1.6.

## Results

- `results/one-chain.tsv`: one function `int f(int a) { return a == 0 || ... || a == N-1; }`. The full pipeline grows
  in proportion to N at 0.24 ms an operand (3.9 s at 16,000), with or without code generation; the tape path takes
  3 to 6 ms. clang's `-O0 -c` is quadratic and dies of a stack overflow at 16,000.
- `results/chain-length.tsv`: 16,384 operands as chains of 2 to 1,024 (`scripts/generate.sh CHAIN FUNCTIONS lit`),
  `-fsyntax-only`. An operand costs 3 us in chains of 8 and under (the functions' own cost), 16 at 32, 53 at 64,
  132 at 128 and 238 at 1,024.
- `results/shapes.tsv`: one chain of 8,000 by operand shape. `a == K`, `a != K && ...` and `a < K` pay 1.7 to 1.9 s;
  `a == b + K`, `(a >> K)`, a call and the right-nested chain pay 14 to 19 ms. `-Wall -c` pays what `--no-tape -c`
  does. The `right` row is one run.
- `results/calls.tsv`: how often `check_cfg_branches`, `check_cfg_leaf` and `check_cfg_try` are entered for one chain
  (`gdb -batch -x scripts/count.gdb --args compiler -fsyntax-only --lanes 1 FILE`), and for `sqlite3.c` (3.53.2's
  amalgamation, the frozen CI corpus). Leaf folds are a third of the chain's length cubed up to 64 operands (87,296 at
  64) and about 7,800 for each operand past that; `sqlite3.c` has 4,225 in all.
- `results/stacks-32000.txt`: 14 gdb stacks of the 32,000-operand compile, a quarter of a second apart. All 14 are in
  `check_common_evaluated_tree` > `check_common_operand_mask` > `check_program_branch_truth` > `check_cfg_branches` >
  `check_cfg_try`.

## Limits

No cycle or instruction counts (the container has no `perf`), no bisection of when the cost arrived, and no fix
tried. buster#1384 timed the same input at 14.4 ms in Tier 0 on the 9700X on 2026-11-05 (main `ef25f566`).
