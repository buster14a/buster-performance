# #4376: `front_position` backward asks (buster14a/buster PR for #4376)

Host: Ryzen 7 9700X (`benchpress`), Release builds (`./build.sh --config Release`), each run under
`~/buster-fast-bench/exclusive.sh`, pinned with `taskset -c 2`. Command:
`perf stat -x, -e cycles:u,instructions:u build/compiler -c -w INPUT -o OUT`.

- before: `origin/main` at ed4b2de1c (git archive), built in `before/`.
- after: the fix commit (`claude/tape-front-position-4376-f4597d`), built in `after/`.

Inputs (generated locally, uploaded to benchpress):
- `names{20k,80k,320k}.c`: `#define S(x) #x` and `const char* t[] = { S(value + i), ... }` for 20,000 / 80,000 / 320,000 uses (the issue's shape).
- `ctl{20k,80k,320k}.c`: control, `#define S(x) (x)`, `static int value; int* t[] = { S(&value + i), ... }`.
  Made from the names files with sed: `#x` -> `(x)`, `static int value;` added, `const char* t[]` -> `int* t[]`, `value + ` -> `&value + `.

## User cycles (perf stat, `cycles:u`)

| input | before | after | after / before |
| --- | ---: | ---: | ---: |
| names, 20,000 uses | 17,236,071 | 12,797,183 | 0.74 |
| names, 80,000 uses | 180,737,688 | 49,196,712 | 0.27 |
| names, 320,000 uses | 2,709,103,123 | 202,763,820 | 0.075 |
| control, 20,000 uses | 6,949,822 | 7,474,640 | 1.08 |
| control, 80,000 uses | 25,174,682 | 25,546,306 | 1.01 |
| control, 320,000 uses | 109,879,026 | 102,346,910 | 0.93 |

Instructions retired (`instructions:u`) are in `results.tsv` and `results2.tsv`.

The control rows are within run-to-run noise (single runs, no repeats).

## Output identity

Objects written by before and after were compared with `cmp` for all six inputs: identical.

## Tests

`./build/compiler test-tape` on the after tree: exit 0 (`test-tape-after.log`), including the new
case "stringized arguments in a table ... (#4376)" in `c_tape_test_cases.inc` with `tests/tape/stringify-backward/names.c`.

## Files

- `results.tsv`, `results2.tsv`: summaries of the perf runs (two passes: the first also produced the names rows and failed controls, which the second pass replaced).
- `perf-*.txt`: raw `perf stat` output.
- `build-*.log`: Release build logs.
- `measure.sh`, `measure2.sh`: the scripts run on benchpress (the controls there were fixed by sed before `measure2.sh`).
