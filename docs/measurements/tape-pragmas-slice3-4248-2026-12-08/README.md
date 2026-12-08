# #4248's third slice: the tape path's gates, G2 and G1

[buster#4248](https://github.com/buster14a/buster/issues/4248)'s third slice, in
[buster#4469](https://github.com/buster14a/buster/pull/4469): `#pragma pack(2|4|8|16)`, `clang fp eval_method`,
`__builtin_constant_p` under `FENV_ACCESS` or strict exceptions, `#pragma weak` aliases their clones declare and aliases
of an alias attribute's target. The slice's commits are `566c99a8`, `eff58f68`, `24631c98`, `8ab9e9d6` and `1fd4ce60`;
the branch merged main `6f306817` at `5e89edee`, and its head is `1fd4ce60`.

## Units (local, a 4-CPU container)

`scripts/gates.sh` ran step 0's rows (the differential and `-S`) with the frozen corpus's options by main's build
(`6f306817`) and the branch head's, both Develop builds; the logs are under `local/`.

| | `tests/` written | differ | `--tape-pipe` the same | c-testsuite | `-S` holds (tests / c-testsuite / `-g --tape` / musl `src/` / SQLite) |
|---|---|---|---|---|---|
| main `6f306817` | 627 | 0 | 627/627 | 198 | 626 / 198 / 198 / 1,141 / 1 |
| head `1fd4ce60` | 651 | 0 | 651/651 | 198 | 650 / 198 / 198 / 1,153 / 1 |

`local/census-77-units.tsv` is `scripts/one.sh` over the inventory's 77 pragma units (`local/census-units.txt`) by the
head's build: each unit, the full pipeline's exit status and output bytes, whether the tape path wrote it, and the
reason it left. 37 are written; the other 40 read every pragma and leave for reasons the PR lists by the family each
belongs to.

## G2 and G1 on the 9700X

To follow in this directory: `scripts/chain.sh` runs `scripts/g2-cw.sh` (sqlite3.c's plain `-c` by the earlier merge
base, the branch before and after the `__builtin_constant_p` and clone commits, main and the merged branch),
`scripts/g2-final.sh` (main, the merged branch and its head) and `scripts/g1-cw.sh` (musl's workload units, Lua
5.4.8's and SQLite's objects by main and the head).
