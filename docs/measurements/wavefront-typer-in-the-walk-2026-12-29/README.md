# Operands that aren't evaluated, read by the walk

What slice C4 of [buster#6202](https://github.com/buster14a/buster/issues/6202)
([buster#6983](https://github.com/buster14a/buster/pull/6983)) costs the two drivers' compile time on the 9700X, and what its tests ran.
`wf_bench --sweep` over eight corpora and eight code placements, head `e8e533978` over base `7bb719935`. A value over 1 means that the head is
slower.

Both drivers are within the 1% gate. The raw samples and logs of each sweep are its `results.tgz`, which `ARCHIVED.tsv` names.

## `buster-cc`

Manifest `02a17506f425e0a8`, files in `sweep-e8e533978-cc/`.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9954 (19 rounds) | 0.9952 (21 rounds) | 1.0031 (21 rounds) | 0.9977 (19 rounds) | 1.0002 (19 rounds) | 0.9976 (19 rounds) | 0.9991 (19 rounds) | 1.0051 (21 rounds) | **0.9992** | 1.0051 | 1.0011 | 1.24% |
| shell | 1.0000 (17 rounds) | 1.0011 (17 rounds) | 0.9990 (19 rounds) | 0.9974 (17 rounds) | 1.0043 (19 rounds) | 1.0039 (19 rounds) | 1.0024 (17 rounds) | 0.9972 (17 rounds) | **1.0007** | 1.0043 | 1.0023 | 0.65% |
| lua33 | 1.0000 (17 rounds) | 1.0028 (17 rounds) | 0.9989 (19 rounds) | 0.9916 (17 rounds) | 0.9955 (17 rounds) | 1.0088 | 1.0008 (15 rounds) | 1.0040 (17 rounds) | **1.0003** | 1.0088 | 1.0009 | 1.44% |
| musl1336 | 1.0046 (17 rounds) | 1.0065 | 1.0000 (19 rounds) | 0.9954 (17 rounds) | 1.0002 (15 rounds) | 1.0066 (21 rounds) | 1.0003 (15 rounds) | 1.0041 (17 rounds) | **1.0022** | 1.0066 | 1.0006 | 1.01% |
| ctest220 | 0.9876 (17 rounds) | 0.9852 (17 rounds) | 0.9827 (17 rounds) | 0.9830 (19 rounds) | 0.9845 (19 rounds) | 0.9879 (19 rounds) | 0.9867 (17 rounds) | 0.9830 (17 rounds) | **0.9851** | 0.9879 | 1.0059 | 1.14% |
| raddbg | 1.0017 (15 rounds) | 1.0008 (15 rounds) | 0.9981 (15 rounds) | 1.0000 (17 rounds) | 0.9964 (15 rounds) | 1.0071 | 0.9989 (15 rounds) | 1.0047 (15 rounds) | **1.0009** | 1.0071 | 1.0007 | 0.32% |
| radbin | 1.0005 (15 rounds) | 1.0012 (17 rounds) | 0.9940 (17 rounds) | 0.9952 (19 rounds) | 0.9941 (15 rounds) | 1.0009 (17 rounds) | 0.9971 (15 rounds) | 0.9986 (17 rounds) | **0.9977** | 1.0012 | 1.0002 | 0.65% |
| lnk | 0.9939 (19 rounds) | 0.9940 (19 rounds) | 0.9885 (19 rounds) | 0.9925 (19 rounds) | 0.9909 (15 rounds) | 1.0023 (19 rounds) | 0.9890 (17 rounds) | 0.9936 (15 rounds) | **0.9931** | 1.0023 | 0.9993 | 1.43% |

## `buster-opt`

Manifest `06bdff416743ed21`, files in `sweep-e8e533978-opt/`.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0040 (15 rounds) | 0.9955 (15 rounds) | 0.9962 (15 rounds) | 0.9946 (21 rounds) | 0.9989 (17 rounds) | 1.0004 (17 rounds) | 0.9960 (15 rounds) | 0.9982 (17 rounds) | **0.9980** | 1.0040 | 1.0005 | 0.59% |
| shell | 1.0046 (19 rounds) | 0.9986 (17 rounds) | 0.9965 (15 rounds) | 0.9961 (15 rounds) | 1.0014 (15 rounds) | 1.0015 (17 rounds) | 0.9966 (17 rounds) | 1.0022 (15 rounds) | **0.9997** | 1.0046 | 1.0000 | 0.66% |
| lua33 | 1.0009 (15 rounds) | 0.9945 (15 rounds) | 0.9973 (15 rounds) | 0.9982 (17 rounds) | 0.9983 (15 rounds) | 0.9971 (17 rounds) | 0.9993 (17 rounds) | 0.9974 (15 rounds) | **0.9979** | 1.0009 | 1.0011 | 0.66% |
| musl1336 | 0.9949 (17 rounds) | 0.9988 (17 rounds) | 0.9972 (19 rounds) | 0.9985 (19 rounds) | 0.9938 (17 rounds) | 0.9971 (17 rounds) | 0.9987 (19 rounds) | 1.0008 (19 rounds) | **0.9975** | 1.0008 | 1.0013 | 1.15% |
| ctest220 | 0.9950 (19 rounds) | 0.9902 (21 rounds) | 0.9864 (21 rounds) | 0.9919 (19 rounds) | 0.9933 (21 rounds) | 0.9881 (19 rounds) | 0.9922 (19 rounds) | 0.9923 (19 rounds) | **0.9912** | 0.9950 | 1.0002 | 0.79% |
| raddbg | 1.0014 (15 rounds) | 0.9944 (17 rounds) | 0.9970 (15 rounds) | 0.9973 (17 rounds) | 0.9961 (19 rounds) | 0.9965 (17 rounds) | 0.9981 (15 rounds) | 0.9976 (15 rounds) | **0.9973** | 1.0014 | 1.0005 | 0.86% |
| radbin | 0.9996 (15 rounds) | 0.9976 (17 rounds) | 0.9935 (17 rounds) | 0.9979 (23 rounds) | 0.9922 (15 rounds) | 0.9966 (21 rounds) | 1.0017 (15 rounds) | 0.9976 (17 rounds) | **0.9971** | 1.0017 | 0.9990 | 0.65% |
| lnk | 0.9992 (15 rounds) | 0.9948 (15 rounds) | 0.9958 (15 rounds) | 0.9984 (15 rounds) | 0.9949 (15 rounds) | 0.9933 (15 rounds) | 0.9977 (15 rounds) | 0.9976 (15 rounds) | **0.9965** | 0.9992 | 0.9991 | 0.73% |

## Executed instructions

`buster-cc` for x86-64-v3 under callgrind, head over base:

| unit | base | head | ratio |
| --- | ---: | ---: | ---: |
| `shell.c` | 50,151,561 | 50,182,714 | 1.0006 |
| `sqlite3.c` | 161,477,241 | 161,425,657 | 0.9997 |
| `lnk.c` | 322,899,871 | 321,346,209 | 0.9952 |
| `raddbg_main.c` | 939,291,038 | 938,989,428 | 0.9997 |

## The log of answers

`wf_test_type_work` in both engines, 12 levels of Linux's `__is_constexpr`:

| | questions | answers kept | lookups | probes |
| --- | ---: | ---: | ---: | ---: |
| 1,000 operands beside each level | 48,082 | 12,011 | 60,087 | 22,249 |
| the same, with a log that drops its 8,192 answers when it is full | 810,611 | 261,963 | 834,896 | 6,061,408 |
| 30 operands exactly 512 tokens apart | 1,522 | 371 | 1,887 | 1,443 |

## The brace around a tag

Tokens that the search passes in `raddbg_main.c`: 7,159,298 when it goes back to the brace each time, 195,588 when a statement's keyword of the
same depth ends it. Both gave the same answer in 5,024 compiles and in 57,000 programs of `tests/abrt.py` and `tests/crashes.py`.

## Tests

The scripts of the checks that the pull request names are in `tests/`. They have the paths of the session's container in them.

- `cmpq.py`: each object of the corpora and samples from both drivers, head against base. `samefn.py`: the machine code of single functions.
- `tyfuzz.py`: random operands against clang by size, alignment and `_Generic`. `nestfuzz.py`, `values.py`, `crashes.py`: random constants that
  nest and declare. `sizes.py`: random sizes in parameter lists.
- `deep.py`, `deep2.py`, `nest*.py`: time by depth. `slices.py`, `collide.py`: bodies that wait, at each distance between two of them.
- `shrink.py`, `shrinkv.py`: make a failing program small. `selfdiff.py`, `incl.py`: callgrind's counts by function, head against base.
