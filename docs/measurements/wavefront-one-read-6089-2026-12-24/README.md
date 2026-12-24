# Each function is read once: compile time and checks

[buster#6089](https://github.com/buster14a/buster/issues/6089), the second pull request. `buster-wf-opt` no longer lowers each
function as `-O0` does before B1 reads it. B1 checks what it reads.

## Compile time

One `wf_bench --sweep` of `buster-wf-opt -O2` on the Ryzen 7 9700X, head `bf79ba88e` over `b1cd5177b` with the first pull request
merged in (`table.md`, `manifest`, `run.log`; the samples were `raw.tar.xz`, see `ARCHIVED.tsv`). Means over eight placements, and
the slowest one:

| | Mean | Slowest |
| --- | ---: | ---: |
| `sqlite3.c` | 0.8611 | 0.8661 |
| Lua, 33 files | 0.9161 | 0.9212 |
| `raddbg_main.c` | 0.8893 | 0.8917 |
| `radbin_main.c` | 0.9054 | 0.9093 |
| `lnk.c` | 0.8788 | 0.8816 |

Later commits changed checks on cold paths, and `main` moved to `a7d0d0296`. `pair/` has the later head `c28a6b4af` over that `main`
at two placements, with the same protocol (`cell.sh`):

| | p0 | p1584 | The sweep there |
| --- | ---: | ---: | --- |
| `sqlite3.c` | 0.8583 | 0.8616 | 0.8590, 0.8620 |
| `lnk.c` | 0.8767 | 0.8828 | 0.8770, 0.8806 |

`buster-wf-cc` has the same object file (`wf_cc.o`), so it isn't timed. `.text.wf_opt_b1` has 23,321 bytes, 22,553 before.

## Checks

- **Same objects** as `main` from `buster-wf-opt`: SQLite at `-O1`, `-O2`, `-O3` and `-Os`, Lua, 1,309 files of musl, the RAD
  Debugger's five programs, c-testsuite and the fixtures at `-O1` and `-O2`. Four fixtures differ, which hold values that were wrong.
- **Errors.** `scripts/` has what the prototype's record doesn't:
  - `errmat2.py`: more operands and types than `errmat.py`. Of the 130,540 units of both, 747 are refused by `buster-wf-opt` alone,
    and clang refuses each of those (`onlyopt.py`).
  - `casemat.py`: 9,126 `switch`es with pairs of values and ranges, against `buster-wf-cc` and clang.
  - `bigdims.py`, `vlrows.py`: large array dimensions, and the refusal tables of the values suite.
  - `mutfuzz.py` changes one or two tokens of a valid file, and compares the verdicts of both drivers and of `main`'s. `fzt.py` asks
    clang about each difference. About 3.1 million mutants found some 35 kinds of errors that B1 would have lost. The last runs, over
    larger fixtures, Lua and musl, and small files, 258,522 mutants, found none.
  - `sansweep.py`: a sample of the units with a sanitizer build. No report.

The scripts have the paths of the machine that they ran on.
