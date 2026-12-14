# Tier 0's shared code out of its files (buster#5003, PR buster14a/buster#5144)

PR #5144 moves the code that other code used out of `tier0*`/`unwind_tier0*` and into kept files:

- `code_records.c`: `Tier0Code`, the records' builders and the frame's pieces;
- `typed_stream.c`: the stream's helpers;
- `unwind_frame.c`: the frame reader;
- `benchmark_measure.c`: the benchmarks' counters;
- `typed_stream_generate.c`: the generator;
- `typed_stream_interpret_test.c`: the test harness.

Code moves verbatim. This record checks two things: the generated code didn't change, and moving code inside the unity units cost no compile time.

- **main:** `8fba664da4d4e4938f92b3ed7f0eecb91188b907`
- **branch:** `4bd85ba965c046663685c6cc56c4b36a355d97a6`, the PR's first commit. Its second commit changes only `tools/ci/changes.c`.
- **Host:** Ryzen 7 9700X (benchpress), 2026-12-14, under the lock.
- **Builds:** `./build.sh --config Release` with the host's job toolchain. The binaries' SHA-256 are in `raw/compilers.sha256`.

## Result: neutral, identical objects

`sqlite3.c` (SHA-256 `0a409f16…`, `raw/sqlite.sha256`) on CPU 2. Each mode ran 15 rounds, with the arms' order alternating, and each mode had one lock hold. The counters are perf's user-space `cycles:u` and `instructions:u`, plus `task-clock`. Each mode's two objects are byte-identical (`raw/status.txt`).

**Full pipeline** (`--no-tape --lanes 1 -c`: the front end, then Tier 0, the path whose code moved):

| counter | main median | branch median | median ratio | ratio range |
| --- | ---: | ---: | ---: | ---: |
| cycles:u | 656,920,309 | 657,443,352 | 0.9999 | 0.9863–1.0116 |
| instructions:u | 1,625,895,403 | 1,625,897,999 | 1.0000 | 1.0000–1.0000 |
| task-clock ms | 132.300 | 132.430 | 0.9998 | 0.9879–1.0074 |

**Tape path** (`-c`, the default):

| counter | main median | branch median | median ratio | ratio range |
| --- | ---: | ---: | ---: | ---: |
| cycles:u | 75,288,744 | 75,544,675 | 1.0008 | 0.9756–1.0127 |
| instructions:u | 182,529,094 | 182,529,105 | 1.0000 | 1.0000–1.0000 |
| task-clock ms | 15.090 | 15.110 | 0.9987 | 0.8314–1.0174 |

**`benchmark-backend`** (Tier 0's compile on 2,008 generated functions, one run per binary on CPU 2, `raw/backend-*.txt`): the vector compile took 63.19 cycles an entry on main and 63.03 on the branch, with 172.75 and 172.76 instructions an entry. Sizing, encoding, validation and the form choice are within ±4%. The validation rows read 0.96 for the branch, from one unpaired run each.

**Busy processes:** none was busy inside any hold. `raw/inside-*.txt` lists the busiest processes and the load average at each hold's start; the load came from other sessions waiting for the lock.

## Objects in the cloud container

These comparisons ran in the cloud container on Develop builds of the same two commits, by `scripts/compare.sh`. Every object is byte-identical:

- **1,638 objects:** c-testsuite at `5c727565`'s `tests/c-testsuite/subset.txt` (220 files), `tests/ir-source/*.c`, `tests/interpreter/source.c` and `tests/tier1/copy-halves.c`, each in seven modes:
  - `-c`;
  - `--no-tape -c`, and with `-g`;
  - `--no-tape --tier1 -c`, and with `-g`;
  - `-fstack-clash-protection` under both tiers.
- **`src/buster/compiler/main.c` in five modes:** `--no-tape -c`, with `-g`, with `-fstack-protector-all`, with `-fcf-protection=full`, and `--tier1`.

## Reproducing

`scripts/setup.sh` clones both commits and builds Release under the lock. `scripts/measure.sh` runs `scripts/pairs.sh` for each mode and then `benchmark-backend`. `scripts/summarize.py raw/pairs-full.tsv raw/pairs-tape.tsv` prints the tables above (`summary.md`).
