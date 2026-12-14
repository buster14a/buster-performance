# The Tier 0 validator's tables as vector forms (buster#3450, item B)

2026-12-08, Ryzen 7 9700X (`benchpress`), Release builds, every build and run under `exclusive.sh`.

[buster#3450](https://github.com/buster14a/buster/issues/3450) lists the scalar code `tier0_validate`'s vector path
(`tier0_validate_accepts`, `typed_stream.c`) still ran. This record is of its second item: the tables' checks
(`tier0_scan_tables`). On main a function with an aggregate argument or parameter, a call's result into an object, an
incoming variadic area, an aggregate result or a result in memory took four scalar helpers for all of its tables
(`tier0_frame_input_valid`, `tier0_calls_valid`, `tier0_parameters_valid`, `tier0_validate_tables`), and every other
function took `tier0_parameters_valid` and a loop over its parameters. The change gives every function vector forms:
the frame's fields once, the locals 64 at a time, the calls 16 at a time with the results into objects in those lanes,
and each call's arguments and the parameters 8 places at a time (aggregates by the sizes' column, registers' conflicts
by `vpconflictq`/`vpconflictd`). What the forms don't decide they refuse, which leaves the function to the scalar
validator as before. #2924's rule for it: the vector form at least as fast at every size, no routing by size.

## Result

The final gate (`t20`): main at `1471b8595` with the gate's timing (`gbase9`) against the same with the pull request's
code (`ghead12`), 15 rounds, each round on a fresh copy of each compiler (see "The gate's files" for why). TSC ticks,
`-c --lanes 1` of `sqlite3.c`, Lua 5.4.8's 34 units and musl's 1,336 units by `--tier1` and by `--no-tape`, CPU 2; a
bin's ratio is the median of the rounds' ratios of the bin's sums.

| route | input | functions | tables, ghead12 / gbase9 | rounds | whole path, ghead12 / gbase9 | rounds | the tables' share of gbase9's path |
|---|---|---:|---:|---|---:|---|---:|
| all | all | 19742 | **0.779** | 0.715 to 0.817 | 0.914 | 0.870 to 0.965 | 0.349 |
| tier1 | sqlite | 5338 | **0.808** | 0.680 to 0.927 | 0.955 | 0.833 to 1.085 | 0.303 |
| tier1 | lua | 2191 | **0.803** | 0.762 to 0.952 | 0.942 | 0.909 to 0.995 | 0.315 |
| tier1 | musl | 5693 | **0.747** | 0.652 to 0.783 | 0.878 | 0.819 to 0.905 | 0.390 |
| no-tape | sqlite | 2668 | **0.817** | 0.700 to 0.847 | 0.960 | 0.915 to 0.991 | 0.254 |
| no-tape | lua | 1096 | **0.824** | 0.697 to 0.840 | 0.948 | 0.889 to 0.989 | 0.306 |
| no-tape | musl | 2756 | **0.723** | 0.658 to 0.784 | 0.856 | 0.767 to 0.897 | 0.422 |

"Plain" are the functions whose tables main checked by its vector forms but for the parameters; "not plain" the ones
that took the scalar helpers for everything. By the tables' items (locals, calls and arguments together) and by
parameters:

#### All compiles, by the tables' items (locals, calls and arguments)

| tables | items | functions | gbase9 tables ticks/function | tables, ghead12 / gbase9 | rounds | whole path, ghead12 / gbase9 | rounds |
|---|---|---:|---:|---:|---|---:|---|
| plain | 0 to 3 | 3650 | 438.2 | **0.815** | 0.591 to 0.893 | 0.905 | 0.768 to 0.954 |
| plain | 4 to 7 | 4235 | 516.3 | **0.816** | 0.766 to 0.868 | 0.904 | 0.865 to 0.959 |
| plain | 8 to 15 | 5690 | 597.9 | **0.808** | 0.707 to 0.879 | 0.911 | 0.870 to 0.973 |
| plain | 16 to 31 | 3322 | 630.9 | **0.808** | 0.744 to 0.899 | 0.939 | 0.868 to 0.983 |
| plain | 32 to 63 | 1436 | 756.2 | **0.836** | 0.756 to 0.900 | 0.953 | 0.898 to 1.032 |
| plain | 64 to 127 | 536 | 1162.7 | **0.853** | 0.784 to 0.905 | 0.975 | 0.890 to 1.048 |
| plain | 128 and more | 265 | 2122.8 | **0.933** | 0.830 to 1.016 | 1.002 | 0.921 to 1.073 |
| plain | all | 19134 | 608.2 | **0.825** | 0.754 to 0.867 | 0.934 | 0.886 to 0.986 |
| not plain | 0 to 3 | 97 | 440.8 | **0.479** | 0.464 to 0.528 | 0.724 | 0.684 to 0.761 |
| not plain | 4 to 7 | 53 | 1311.4 | **0.510** | 0.476 to 0.579 | 0.703 | 0.668 to 1.499 |
| not plain | 8 to 15 | 186 | 1807.9 | **0.428** | 0.413 to 0.497 | 0.613 | 0.440 to 0.669 |
| not plain | 16 to 31 | 160 | 2275.0 | **0.342** | 0.204 to 0.373 | 0.559 | 0.382 to 0.589 |
| not plain | 32 to 63 | 64 | 2614.3 | **0.324** | 0.305 to 0.344 | 0.615 | 0.590 to 0.649 |
| not plain | 64 to 127 | 36 | 3859.2 | **0.362** | 0.348 to 0.369 | 0.599 | 0.590 to 0.613 |
| not plain | 128 and more | 12 | 17299.5 | **0.287** | 0.267 to 0.353 | 0.697 | 0.654 to 0.774 |
| not plain | all | 608 | 2180.4 | **0.366** | 0.320 to 0.394 | 0.619 | 0.576 to 0.658 |

#### All compiles, by parameters

| tables | parameters | functions | gbase9 tables ticks/function | tables, ghead12 / gbase9 | rounds | whole path, ghead12 / gbase9 | rounds |
|---|---|---:|---:|---:|---|---:|---|
| plain | 0 | 806 | 553.9 | **0.892** | 0.598 to 0.958 | 0.938 | 0.801 to 0.987 |
| plain | 1 | 5958 | 491.4 | **0.866** | 0.716 to 0.934 | 0.940 | 0.856 to 0.984 |
| plain | 2 | 5452 | 530.2 | **0.839** | 0.775 to 0.911 | 0.941 | 0.903 to 0.993 |
| plain | 3 to 4 | 5360 | 712.5 | **0.786** | 0.690 to 0.853 | 0.923 | 0.865 to 0.981 |
| plain | 5 to 8 | 1459 | 944.2 | **0.764** | 0.705 to 0.812 | 0.936 | 0.875 to 0.997 |
| plain | 9 and more | 99 | 1116.6 | **0.718** | 0.660 to 0.772 | 0.918 | 0.854 to 0.989 |
| not plain | 0 | 7 | 22.1 | **0.994** | 0.686 to 1.490 | 1.045 | 0.847 to 1.129 |
| not plain | 1 | 299 | 2042.0 | **0.426** | 0.304 to 0.469 | 0.657 | 0.531 to 0.690 |
| not plain | 2 | 225 | 1731.1 | **0.340** | 0.324 to 0.362 | 0.586 | 0.565 to 0.732 |
| not plain | 3 to 4 | 68 | 2229.7 | **0.304** | 0.292 to 0.336 | 0.553 | 0.540 to 0.584 |
| not plain | 5 to 8 | 9 | 19392.8 | **0.273** | 0.253 to 0.349 | 0.653 | 0.605 to 0.733 |

- **The tables:** 0.779 of main's ticks over every compile, and under 1 in every bin of items and of parameters. The
  closest is the 7 "not plain" functions without parameters, whose tables take 22 ticks in either build (0.994, rounds
  0.686 to 1.490: the counter's step).
- **The whole vector path:** 0.914 over every compile, and under 1 in every bin but the plain functions with 128 items
  or more (1.002, rounds 0.921 to 1.073), where the tables are 15% of main's path, and those 7 functions (1.045). The
  control below reads 0.998 and 1.001 in those two bins with the same spread.
- **Outside the tables** (the path's ticks less the tables'; code the change doesn't touch), by route and input: 0.962
  to 1.026, the control 0.980 to 1.002. [gates/t20-rest.md](gates/t20-rest.md) has it by the function's entries.
- **What the vector path takes** is unchanged, function for function:

| route | input | compiler | validated | taken (each round) |
|---|---|---|---:|---|
| no-tape | lua | gbase9 | 1096 | 1096 |
| no-tape | lua | ghead12 | 1096 | 1096 |
| no-tape | musl | gbase9 | 2756 | 2698 |
| no-tape | musl | ghead12 | 2756 | 2698 |
| no-tape | sqlite | gbase9 | 2668 | 2663 |
| no-tape | sqlite | ghead12 | 2668 | 2663 |
| tier1 | lua | gbase9 | 2191 | 2191 |
| tier1 | lua | ghead12 | 2191 | 2191 |
| tier1 | musl | gbase9 | 5693 | 5681 |
| tier1 | musl | ghead12 | 5693 | 5681 |
| tier1 | sqlite | gbase9 | 5338 | 5328 |
| tier1 | sqlite | ghead12 | 5338 | 5328 |

### The control

The same gate of the base against itself (`t21`: two names for one file, a fresh copy of each every round, 15 rounds):

| route | input | functions | tables, gbase9twin / gbase9 | rounds | whole path, gbase9twin / gbase9 | rounds | the tables' share of gbase9's path |
|---|---|---:|---:|---|---:|---|---:|
| all | all | 19742 | **1.009** | 0.963 to 1.054 | 1.007 | 0.910 to 1.040 | 0.343 |
| tier1 | sqlite | 5338 | **1.019** | 0.877 to 1.122 | 1.003 | 0.912 to 1.114 | 0.301 |
| tier1 | lua | 2191 | **0.984** | 0.944 to 1.031 | 0.990 | 0.892 to 1.048 | 0.312 |
| tier1 | musl | 5693 | **0.999** | 0.984 to 1.038 | 0.999 | 0.897 to 1.032 | 0.388 |
| no-tape | sqlite | 2668 | **1.002** | 0.943 to 1.019 | 0.998 | 0.935 to 1.040 | 0.254 |
| no-tape | lua | 1096 | **1.006** | 0.927 to 1.043 | 1.005 | 0.909 to 1.037 | 0.306 |
| no-tape | musl | 2756 | **1.003** | 0.933 to 1.259 | 1.002 | 0.913 to 1.106 | 0.424 |

By bin its medians are 0.991 to 1.017 for the tables and 0.992 to 1.009 for the whole path over the items' bins, and
0.992 to 1.025 and 0.994 to 1.028 over the parameters' bins but those 7 functions' (1.182 and 1.001); a round ranges
5% to 10% either way ([gates/t21.md](gates/t21.md)).

### The benchmarks

`benchmark-backend-source --only validate` on each corpus and `benchmark-backend --only validate` (the generated
programs), builds without the gate's timing (`base9`, `head12`), 9 rounds on fresh copies (`b5`). `tier0_validate`'s
time a typed entry, the median of the rounds' 21-pass medians:

| input | base9 ns/entry | cycles | instructions | head12 ns/entry | cycles | instructions | ns, head12 / base9 | rounds |
|---|---:|---:|---:|---:|---:|---:|---:|---|
| musl | 2.91 | 16.11 | 49.62 | 2.68 | 14.86 | 46.41 | **0.924** | 0.921 to 0.928 (9) |
| sqlite | 2.13 | 11.80 | 32.43 | 2.05 | 11.34 | 30.57 | **0.953** | 0.944 to 0.967 (9) |
| lua | 2.42 | 13.42 | 47.53 | 2.37 | 13.11 | 46.02 | **0.979** | 0.963 to 0.983 (9) |
| generated | 2.57 | 14.23 | 38.28 | 2.44 | 13.52 | 35.97 | **0.949** | 0.938 to 0.965 (9) |

The instructions are the same in every round.

## Two placements measured

Both with fresh copies, 15 rounds, against the pull request's build (`ghead12`):

| gate | build | tables | whole vector path |
|---|---|---:|---:|
| `t22` | `ghead12i`: `tier0_scan_tables` inline in `tier0_validate_accepts`, as main's is | 1.056 | 1.019 |
| `t23` | `ghead12u`: without the start order's lines, so `tier0_scan_tables` and the functions it calls out of line are in `.text` (`0x3c39f50`, where the vector path is at `0x2ad5810`) | 1.051 | 1.034 |

So the tables stay out of line, and `cmake/BusterStartOrder.txt` names `tier0_scan_tables`,
`tier0_scan_parameter_places`, `tier0_scan_record_arguments`, `tier0_scan_result_objects` and `tier0_preserve_valid`
after `tier0_validate_accepts` ([builds/compiler-ghead12.nm](builds/compiler-ghead12.nm),
[builds/compiler-ghead12u.nm](builds/compiler-ghead12u.nm)). On main the tables were inline in the vector path, so
they were in the start's section with it; this change's builds with them out of line (`v5`, `v7`, `v9`, `v10`) had
them unlisted, in `.text`.

## The gate's files

Every timing gate, B over A as above ([gates/summary.md](gates/summary.md)):

| gate | A | B | rounds | tables, B / A | whole path | plain: tables | whole | not plain: tables | whole | outside the tables, by route and input |
|---|---|---|---:|---:|---:|---:|---:|---:|---:|---|
| t1 | gbase | ghead | 3 | 0.804 | 0.928 | 0.854 | 0.948 | 0.382 | 0.639 | 0.977 to 1.021 |
| t2 | gbase | ghead3 | 5 | 0.766 | 0.929 | 0.815 | 0.950 | 0.352 | 0.625 | 0.998 to 1.017 |
| t3 | gbase | ghead4 | 9 | 0.757 | 0.916 | 0.805 | 0.935 | 0.359 | 0.626 | 0.971 to 1.017 |
| t4 | gbase | ghead5 | 7 | 0.773 | 0.913 | 0.819 | 0.932 | 0.367 | 0.623 | 0.976 to 0.991 |
| t5 | gbase | ghead6 | 7 | 0.764 | 0.913 | 0.811 | 0.934 | 0.360 | 0.618 | 0.980 to 1.005 |
| t6 | gbase | ghead7 | 11 | 0.770 | 0.922 | 0.820 | 0.943 | 0.360 | 0.618 | 0.983 to 1.008 |
| t7 | gbase9 | ghead9 | 11 | 0.811 | 0.951 | 0.859 | 0.971 | 0.384 | 0.646 | 0.984 to 1.060 |
| t8 | gbase9 | gbase9p1 | 5 | 0.994 | 0.992 | 0.994 | 0.991 | 1.004 | 0.996 | 0.966 to 1.015 |
| t9 | gbase9 | gbase9p3 | 5 | 1.012 | 1.004 | 1.015 | 1.004 | 1.018 | 1.013 | 0.988 to 1.029 |
| t10 | gbase9 | ghead10 | 5 | 0.795 | 0.937 | 0.844 | 0.957 | 0.375 | 0.639 | 0.999 to 1.040 |
| t11 | gbase9 | ghead10p1 | 5 | 0.830 | 0.952 | 0.882 | 0.973 | 0.382 | 0.642 | 1.000 to 1.038 |
| t12 | gbase9 | ghead10p3 | 5 | 0.828 | 0.974 | 0.880 | 0.995 | 0.383 | 0.653 | 1.026 to 1.072 |
| t13 | gbase9 | ghead10a | 5 | 0.822 | 0.977 | 0.875 | 1.000 | 0.386 | 0.653 | 1.031 to 1.083 |
| t14 | gbase9 | gbase9a | 5 | 1.040 | 1.032 | 1.041 | 1.032 | 1.015 | 1.022 | 1.013 to 1.042 |
| t15 | gbase9 | ghead11 | 5 | 0.756 | 0.904 | 0.803 | 0.923 | 0.360 | 0.618 | 0.954 to 1.006 |
| t16 | gbase9 | ghead11p1 | 5 | 0.780 | 0.945 | 0.828 | 0.965 | 0.375 | 0.636 | 0.998 to 1.083 |
| t17 | gbase9 | ghead11p3 | 5 | 0.840 | 0.982 | 0.890 | 1.003 | 0.420 | 0.669 | 1.016 to 1.108 |
| t18 | gbase9 | gbase9copy | 5 | 1.071 | 1.032 | 1.076 | 1.033 | 1.029 | 1.019 | 0.998 to 1.020 |
| t20 | gbase9 | ghead12 | 15 | 0.779 | 0.914 | 0.825 | 0.934 | 0.366 | 0.619 | 0.962 to 1.026 |
| t21 | gbase9 | gbase9twin | 15 | 1.009 | 1.007 | 1.012 | 1.008 | 1.003 | 1.000 | 0.980 to 1.002 |
| t22 | ghead12 | ghead12i | 15 | 1.056 | 1.019 | 1.055 | 1.020 | 1.003 | 1.008 | 0.973 to 1.035 |
| t23 | ghead12 | ghead12u | 15 | 1.051 | 1.034 | 1.052 | 1.035 | 1.027 | 1.021 | 1.004 to 1.039 |

`t1` to `t17` ran one file a build, and the base's file was the oldest and the most run. They are not the result:

- **A copy of the base read slower than the base** (`t18`): `cp compiler-gbase9 compiler-gbase9copy`, the same bytes,
  read its tables' ticks 1.071 of the original's (rounds 1.019 to 1.115) and the whole path 1.032. A file's pages
  (its page cache and what of it is in huge pages, [gates/t18-meminfo.txt](gates/t18-meminfo.txt)) decide part of
  what its code reads, and each new build is a new file. So `tgate2.sh` and `bgate2.sh` copy both compilers every
  round, write the copies out, run each twice on an empty file (the exit helper asks for huge pages then) and delete
  them after the round: `t20` to `t23`, and the control `t21`.
- **The "placement variants" did not move the vector path** (`t8`, `t9`, `t11`, `t12`, `t16`, `t17`: 1 or 3 unused
  functions ahead of it in the source): the start order places it, at `0x2ad5990` in the base's three builds and at
  `0x2ad5810` in the head's six ([builds](builds), `*.nm`). What they read differently is their files'. `t13` and
  `t14` align it to 64 bytes (`0x2ad5840`, and the base's at `0x2ad59c0`); the aligned base read 1.032 of the base.
- **`t7`** (the last one-file gate of base against head, 11 rounds) read the code outside the tables at 1.050 and 1.060
  by `--tier1` on `sqlite3.c` and Lua, which started the search above. That build (`v9.patch`) also had the tables'
  functions in `.text`.

`t1` to `t6` are the forms on the way (`patches/v1.patch` to `v7.patch`) against main at `6cecb35aa`; `b1` to `b4` the
benchmarks' gate of four of them, one file a build ([gates/b4.md](gates/b4.md) is the last).

## Before: who took the scalar helpers

A census on main at `6cecb35aa` (`patches/census.patch`, [census/census.txt](census/census.txt)), the same compiles:

| route | validations | taken by the vector path | of them with the scalar helpers for every table | left to the scalar validator |
|---|---:|---:|---:|---:|
| `--tier1` | 13,222 | 13,200 | 385 | 22 |
| `--no-tape` | 6,520 | 6,457 | 156 | 63 |
| default | 569 | 567 | 80 | 2 |

The functions left to the scalar validator are #3450's other item (a function with vectors and X86 rows, FENCE
entries); the tables leave none more: no function of these compiles has an aggregate's location or a result object of
a shape the vector forms refuse.

## What main's vector path took that the scalar validator refuses

For a function with plain tables main's vector path checked the locals, the calls, the arguments and the parameters,
and none of the frame's own fields. The new fixtures on main's `typed_stream.c` fail 36 checks
([tests/main-with-new-fixtures.txt](tests/main-with-new-fixtures.txt) has the 20 that `test-tier0` prints): a guard
(`stack_protector`) past its values or on without its report's symbol, context registers outside the fixed ones, and
preserved general registers and preserved vectors that `tier0_preserve_valid` refuses were taken by the vector path
and refused by `tier0_validate_scalar`. `tier0_scan_frame_valid` checks them now, once a function.

## Tests and planted faults

`test-tier0`'s validation twins got the aggregates' tables: an argument's and a parameter's aggregate of each size at
each kind of location with each pair of registers, flags and stack offsets, a call's result into an object by each
result, the incoming variadic area, the function's own results, its Swift parts, a 20-argument call whose registers
meet across the 8-lane vectors, and 34 fields of the frame and the tables at their edges. Where the vector forms
decide a shape the vector path must take exactly what the scalar validator takes; elsewhere it must take nothing the
scalar validator refuses.

Planted faults in `typed_stream.c`'s new code, each built Develop and run by `test-tier0`
([mutants](mutants): the lists, the runners, each run's status):

| list | code | tests | faults | caught | survived | status |
|---|---|---|---:|---:|---:|---|
| `mutants2.py` | `v8.patch` | its own | 128 | 108 | 19 (and 1 that failed the build) | `first-run.txt` |
| `mutants3.py` | `v9.patch` | `v9.patch`'s (0 to 43, 63 to 125), `v10.patch`'s (44 to 62) | 126 | 116 | 10 | `m3a-status.txt`, `m3b-status.txt`, `m3c-status.txt` |
| `mutants3.py` | `v12.patch` | `v12.patch`'s (0 to 50, 63 to 125), `v14.patch`'s (51 to 62) | 126 | 126 | 0 | `m4a-status.txt`, `m4b-status.txt`, `m4c-status.txt` |

The code under the faults is the same from `v9.patch` to `v14.patch` but for comments, and the tests only grew from
`v12.patch` to `v14.patch`, so the last row holds for the pull request's tests. (`mutants.py`, 123 faults, is the list
of an earlier form; its run was stopped when the form changed.)

What the survivors were:

- **A redundant term, removed** (three, from the first run): a comparison beside `vpconflictd` that the two keys a lane
  already cover, a mask of the hidden object's number that is past every local anyway, and two conditions on the
  function's own hidden result that `tier0_scan_frame_valid` has checked.
- **A fixture whose cases were refused for something else** (the second run's 73, 76, 78 and 79): the cases after
  `meta.function.x87 = false` stood on a function that needs x87, and the test's stream returned `void` from a
  function whose result is in st0, so the frame's rules for a hidden pointer's parameter and a long double's result
  never decided a case. The fixture restores the flag, the stream returns a long double there, and counters require a
  valid, taken sibling of each family.
- **A missing variant** (the others): the second register's bit, an aggregate's stack end, the parameters' reach, the
  Swift error parameter's bound, class, address flag and place, pops in a variadic function, the incoming counts, an
  x87 result's second register, a hidden object in a function whose own result is in registers, the preserving
  shortcut's fields. Each has its case now.

## Files

- `scripts/`: the gate's timing (`gate_patch.py`: one line a function to `$BUSTER_GATE`, its counts, its tables' and
  its path's ticks, taken or not), the builds (`mk.sh`, `mk2.sh`, `mk3.sh`, with `pad_patch.py`, `align_patch.py`,
  `inline_patch.py`), the gates (`tgate.sh`, `tgate2.sh`, `bgate.sh`, `bgate2.sh`), their tables (`tgate_table.py`,
  `rest_table.py`, `all_ratio.py`, `bgate_table.py`, `summary.py`), the census (`census_patch.py`, `census.sh`,
  `census_read.py`) and each job as it ran (`chain1.sh` to `chain16.sh`, `start_compare.sh`, `setup.sh`, `mkc.sh`).
- `patches/`: each form as a diff on its base (`v1` to `v7` on `6cecb35aa`; `v9` to `v14` on `1471b8595`). `v12.patch`
  is what `t20` to `t23` and `b5` built. The pull request's diff is `v14.patch` with its comments and documents
  finished: it adds test fixtures to `v12.patch`. The two builds' start sections (1,388,138 bytes each) differ in 2,033
  bytes in 1,014 runs, displacements to what the test's growth moved outside the section; 4 of those bytes are in the
  vector path and its tables, whose functions are at the same addresses
  ([builds/start-compare-ghead14.txt](builds/start-compare-ghead14.txt), `scripts/start_compare.sh`).
- `builds/`: each compiler's SHA-256 and build status, the validator's functions' addresses (`*.nm`), and the two
  bases (`base.commit`, `base9.commit`).
- `gates/`: each gate's tables (`tN.md`, `tN-rest.md`, `tN-all.md`), its status and its lines (`tN.tar.xz`: one line
  a validated function a compile), and the benchmarks' outputs (`b1` to `b5`).
- `census/`, `tests/`, `mutants/`: as above.

The compilers themselves (223 MB each) are not kept; `mk3.sh` builds them from the base commit and a patch.
