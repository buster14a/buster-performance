# Operands that aren't evaluated, read by the walk

What slice C4 of [buster#6202](https://github.com/buster14a/buster/issues/6202)
([buster#6983](https://github.com/buster14a/buster/pull/6983)) costs the drivers' compile time on the 9700X, and what its tests ran.
`wf_bench --sweep` at eight code placements, head over base. A value over 1 means that the head is slower. All sweeps are within the 1% gate.
The raw samples and logs of each are its `results.tgz`, which `ARCHIVED.tsv` names.

The pull request was timed three times. `main` got #6970, #6656, #6712 and others between a review and the merge, so each merged head was
reviewed and timed again. `32f9296de` is the one for the queue.

## Head `32f9296de` over `fa15a94c5`

### `buster-cc`

Manifest `dcb82a04d51d75d5`, files in `sweep-32f9296de-cc/`.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0006 (19 rounds) | 0.9988 (21 rounds) | 0.9992 (23 rounds) | 0.9998 (19 rounds) | 0.9992 (17 rounds) | 0.9996 (17 rounds) | 1.0048 (21 rounds) | 1.0019 (19 rounds) | **1.0005** | 1.0048 | 0.9990 | 0.89% |
| shell | 1.0000 (17 rounds) | 1.0017 (17 rounds) | 1.0013 (19 rounds) | 0.9991 (17 rounds) | 1.0014 (17 rounds) | 0.9986 (17 rounds) | 1.0005 (17 rounds) | 1.0040 (17 rounds) | **1.0008** | 1.0040 | 1.0031 | 0.92% |
| lua33 | 0.9993 (15 rounds) | 0.9987 (15 rounds) | 0.9993 (15 rounds) | 0.9951 (17 rounds) | 1.0004 (15 rounds) | 0.9980 (17 rounds) | 0.9938 (17 rounds) | 0.9985 (17 rounds) | **0.9979** | 1.0004 | 1.0006 | 0.82% |
| musl1336 | 1.0045 (19 rounds) | 0.9984 (19 rounds) | 0.9987 (15 rounds) | 0.9995 (15 rounds) | 1.0027 (15 rounds) | 0.9973 (15 rounds) | 0.9980 (23 rounds) | 1.0009 (17 rounds) | **1.0000** | 1.0045 | 0.9991 | 0.77% |
| ctest220 | 0.9868 (19 rounds) | 0.9874 (17 rounds) | 0.9837 (19 rounds) | 0.9796 (17 rounds) | 0.9839 (17 rounds) | 0.9810 (19 rounds) | 0.9832 (19 rounds) | 0.9836 (19 rounds) | **0.9837** | 0.9874 | 1.0046 | 0.98% |
| raddbg | 0.9938 (15 rounds) | 0.9951 (21 rounds) | 0.9934 (15 rounds) | 0.9952 (15 rounds) | 0.9992 (15 rounds) | 0.9959 (15 rounds) | 0.9970 (15 rounds) | 0.9977 (15 rounds) | **0.9959** | 0.9992 | 0.9996 | 0.86% |
| radbin | 0.9951 (21 rounds) | 0.9961 (17 rounds) | 0.9974 (17 rounds) | 0.9959 (17 rounds) | 0.9946 (15 rounds) | 0.9929 (19 rounds) | 0.9973 (17 rounds) | 0.9962 (17 rounds) | **0.9957** | 0.9974 | 0.9997 | 0.51% |
| lnk | 0.9933 (17 rounds) | 0.9916 (17 rounds) | 0.9930 (19 rounds) | 0.9946 (15 rounds) | 0.9945 (15 rounds) | 0.9884 (15 rounds) | 0.9940 (15 rounds) | 0.9972 (15 rounds) | **0.9933** | 0.9972 | 1.0001 | 0.51% |

### `buster-opt -O2`

Manifest `06dc3624f0f879fe`, files in `sweep-32f9296de-opt/`.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9986 (21 rounds) | 1.0041 (17 rounds) | 1.0061 (19 rounds) | 0.9973 (13 rounds) | 1.0015 (15 rounds) | 0.9920 (15 rounds) | 0.9970 (15 rounds) | 1.0014 (15 rounds) | **0.9998** | 1.0061 | 0.9995 | 0.92% |
| shell | 0.9991 (15 rounds) | 1.0027 (17 rounds) | 1.0042 (17 rounds) | 0.9996 (15 rounds) | 0.9966 (17 rounds) | 0.9938 (19 rounds) | 0.9962 (17 rounds) | 1.0024 (15 rounds) | **0.9993** | 1.0042 | 1.0003 | 0.62% |
| lua33 | 0.9934 (17 rounds) | 1.0066 (21 rounds) | 0.9983 (15 rounds) | 0.9980 (15 rounds) | 0.9991 (15 rounds) | 0.9977 (15 rounds) | 0.9939 (15 rounds) | 1.0010 (15 rounds) | **0.9985** | 1.0066 | 1.0001 | 0.68% |
| musl1336 | 0.9972 (17 rounds) | 1.0011 (17 rounds) | 0.9974 (17 rounds) | 1.0014 (17 rounds) | 1.0043 (19 rounds) | 1.0024 (21 rounds) | 0.9974 (21 rounds) | 1.0067 (23 rounds) | **1.0010** | 1.0067 | 0.9998 | 0.98% |
| ctest220 | 0.9937 (21 rounds) | 1.0003 (19 rounds) | 0.9928 (19 rounds) | 0.9890 (19 rounds) | 1.0001 (21 rounds) | 0.9948 (19 rounds) | 0.9902 (21 rounds) | 0.9958 (19 rounds) | **0.9946** | 1.0003 | 1.0013 | 0.52% |
| raddbg | 0.9920 (17 rounds) | 0.9995 (19 rounds) | 1.0023 (17 rounds) | 1.0007 (15 rounds) | 1.0022 (15 rounds) | 0.9942 (17 rounds) | 1.0003 (17 rounds) | 0.9976 (15 rounds) | **0.9986** | 1.0023 | 0.9999 | 0.87% |
| radbin | 0.9916 (21 rounds) | 0.9934 (23 rounds) | 1.0091 | 0.9980 (15 rounds) | 1.0013 (17 rounds) | 0.9898 (15 rounds) | 0.9976 (17 rounds) | 0.9951 (21 rounds) | **0.9970** | 1.0091 | 1.0006 | 0.50% |
| lnk | 0.9920 (15 rounds) | 0.9964 (15 rounds) | 1.0042 (15 rounds) | 0.9939 (13 rounds) | 0.9970 (15 rounds) | 0.9901 (15 rounds) | 0.9960 (15 rounds) | 0.9958 (13 rounds) | **0.9957** | 1.0042 | 1.0004 | 0.51% |

### `buster-cxx`

Manifest `ef417f9383831df8`, files in `sweep-32f9296de-cxx/`.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| headers | 1.0002 | 0.9970 (21 rounds) | 0.9997 (21 rounds) | 1.0007 (17 rounds) | 0.9961 (21 rounds) | 0.9955 (19 rounds) | 1.0002 (21 rounds) | 1.0030 (19 rounds) | **0.9991** | 1.0030 | 1.0000 | 1.12% |

### What `buster-opt` generates

`objects-32f9296de.txt` is the report of `wf_gates --only build,objcheck` with `--parent-cc` and `--parent-opt`, drivers of `fa15a94c5` with the same
flags. All 1,899 objects at `-O0` and 1,899 at `-O2` are the same, byte for byte: SQLite, its shell, Lua's 33 files, musl's 1,336, c-testsuite's
220, RAD's three units and the samples. They include what the `runtime` programs are made of but `speedtest1.c` itself. The run had `main`'s
versions of three samples (`const_values`, `expr_types`, `tag_scope`), as `main` can't compile the new ones.

## Head `041f205d7` over `ba2f255bd`

### `buster-cc`

Manifest `0bcde3d5027cb5f8`, files in `sweep-041f205d7-cc/`.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0036 (19 rounds) | 0.9962 (19 rounds) | 0.9993 (17 rounds) | 0.9953 (21 rounds) | 1.0010 (19 rounds) | 1.0018 (19 rounds) | 0.9987 (19 rounds) | 1.0013 (17 rounds) | **0.9997** | 1.0036 | 1.0000 | 1.45% |
| shell | 1.0040 (21 rounds) | 0.9986 (17 rounds) | 0.9989 (17 rounds) | 0.9980 (21 rounds) | 1.0010 (17 rounds) | 0.9983 (19 rounds) | 0.9992 (19 rounds) | 0.9949 (17 rounds) | **0.9991** | 1.0040 | 0.9992 | 1.32% |
| lua33 | 0.9959 (17 rounds) | 0.9992 (17 rounds) | 1.0009 (17 rounds) | 0.9944 (21 rounds) | 0.9963 (15 rounds) | 0.9951 (15 rounds) | 0.9973 (17 rounds) | 0.9970 (15 rounds) | **0.9970** | 1.0009 | 1.0008 | 0.49% |
| musl1336 | 0.9964 (21 rounds) | 0.9980 (19 rounds) | 0.9960 (17 rounds) | 1.0046 (19 rounds) | 0.9966 (17 rounds) | 0.9933 (15 rounds) | 0.9954 (19 rounds) | 1.0007 (17 rounds) | **0.9976** | 1.0046 | 1.0014 | 1.44% |
| ctest220 | 0.9869 (21 rounds) | 0.9861 (17 rounds) | 0.9898 (17 rounds) | 0.9853 (19 rounds) | 0.9835 (19 rounds) | 0.9877 (17 rounds) | 0.9872 (19 rounds) | 0.9848 (17 rounds) | **0.9864** | 0.9898 | 1.0060 | 1.23% |
| raddbg | 0.9994 (17 rounds) | 1.0000 (15 rounds) | 0.9999 (15 rounds) | 0.9973 (15 rounds) | 1.0027 (15 rounds) | 0.9981 (15 rounds) | 0.9966 (15 rounds) | 0.9995 (15 rounds) | **0.9992** | 1.0027 | 1.0001 | 0.71% |
| radbin | 0.9948 (21 rounds) | 0.9998 (23 rounds) | 0.9987 (17 rounds) | 0.9968 (19 rounds) | 0.9984 (17 rounds) | 0.9983 (15 rounds) | 0.9982 (15 rounds) | 0.9967 (15 rounds) | **0.9977** | 0.9998 | 1.0004 | 0.59% |
| lnk | 0.9873 (19 rounds) | 0.9943 (17 rounds) | 0.9927 (17 rounds) | 0.9916 (17 rounds) | 0.9965 (15 rounds) | 0.9935 (15 rounds) | 0.9947 (15 rounds) | 0.9946 (15 rounds) | **0.9932** | 0.9965 | 1.0011 | 1.05% |

### `buster-opt -O2`

Manifest `9b7b5fab5c58010e`, files in `sweep-041f205d7-opt/`.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9997 (15 rounds) | 1.0009 (15 rounds) | 1.0076 | 0.9984 (21 rounds) | 0.9981 (15 rounds) | 1.0040 (23 rounds) | 0.9970 (17 rounds) | 0.9955 (15 rounds) | **1.0002** | 1.0076 | 1.0009 | 0.54% |
| shell | 1.0009 (15 rounds) | 1.0017 (15 rounds) | 1.0084 | 0.9998 (15 rounds) | 1.0003 (15 rounds) | 1.0066 (23 rounds) | 1.0014 (19 rounds) | 0.9981 (15 rounds) | **1.0022** | 1.0084 | 0.9998 | 0.56% |
| lua33 | 0.9998 (15 rounds) | 0.9978 (15 rounds) | 1.0032 (15 rounds) | 0.9959 (15 rounds) | 0.9976 (15 rounds) | 0.9996 (15 rounds) | 0.9984 (17 rounds) | 0.9978 (15 rounds) | **0.9988** | 1.0032 | 1.0002 | 0.36% |
| musl1336 | 0.9984 (15 rounds) | 0.9888 (17 rounds) | 1.0059 (23 rounds) | 0.9896 (17 rounds) | 0.9972 (17 rounds) | 0.9939 (19 rounds) | 0.9963 (17 rounds) | 0.9948 (17 rounds) | **0.9956** | 1.0059 | 0.9991 | 1.11% |
| ctest220 | 0.9917 (21 rounds) | 0.9952 (19 rounds) | 0.9952 (19 rounds) | 0.9934 (19 rounds) | 0.9958 (21 rounds) | 0.9963 (21 rounds) | 0.9984 (23 rounds) | 0.9930 (19 rounds) | **0.9949** | 0.9984 | 1.0002 | 0.83% |
| raddbg | 0.9974 (19 rounds) | 1.0060 (23 rounds) | 1.0066 (21 rounds) | 0.9937 (17 rounds) | 0.9958 (15 rounds) | 1.0069 (21 rounds) | 1.0053 (19 rounds) | 0.9935 (17 rounds) | **1.0007** | 1.0069 | 1.0006 | 0.73% |
| radbin | 1.0032 (17 rounds) | 1.0038 (15 rounds) | 1.0013 (21 rounds) | 0.9877 (17 rounds) | 0.9937 (15 rounds) | 1.0011 (23 rounds) | 0.9980 (21 rounds) | 0.9894 (19 rounds) | **0.9973** | 1.0038 | 1.0008 | 0.78% |
| lnk | 0.9986 (15 rounds) | 0.9963 (15 rounds) | 1.0023 (15 rounds) | 0.9874 (17 rounds) | 0.9917 (15 rounds) | 0.9983 (15 rounds) | 0.9952 (15 rounds) | 0.9876 (15 rounds) | **0.9947** | 1.0023 | 1.0003 | 0.46% |

### `buster-cxx`

Manifest `db10640dda2a66e7`, files in `sweep-041f205d7-cxx/`.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| headers | 0.9914 (21 rounds) | 0.9890 (23 rounds) | 0.9979 (21 rounds) | 1.0019 (21 rounds) | 0.9915 (21 rounds) | 0.9914 (21 rounds) | 0.9920 (21 rounds) | 1.0001 (23 rounds) | **0.9944** | 1.0019 | 1.0024 | 4.63% |

### What `buster-opt` generates

`objects-041f205d7.txt` is the report of `wf_gates --only build,objcheck` with `--parent-cc` and `--parent-opt`, drivers of `ba2f255bd` with the same
flags. All 1,899 objects at `-O0` and 1,899 at `-O2` are the same, byte for byte: SQLite, its shell, Lua's 33 files, musl's 1,336, c-testsuite's
220, RAD's three units and the samples. They include what the `runtime` programs are made of but `speedtest1.c` itself: SQLite, Lua and radbin. The run had `main`'s versions of three
samples (`const_values`, `expr_types`, `tag_scope`), as `main` can't compile the new ones.

## Head `e8e533978` over `7bb719935`

### `buster-cc`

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

### `buster-opt`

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

`buster-cc` for x86-64-v3 under callgrind, `e8e533978` over `7bb719935`:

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

## Calls inside one another

Walks of `wf_type_walk_expr` for 8, 16, 32 and 48 calls inside one another in a `sizeof`, by `tests/walks.py`:

| | 8 | 16 | 32 | 48 |
| --- | ---: | ---: | ---: | ---: |
| `h(…)`, overloaded | 9 | 17 | 33 | 49 |
| `(h)(…)` and `(&h)(…)` at `6db295ce2` | 45 | 153 | 561 | 1,225 |
| the same at `32f9296de` | 9 | 17 | 33 | 49 |

## The brace around a tag

Tokens that the search passes in `raddbg_main.c`: 7,159,298 when it goes back to the brace each time, 195,588 when a statement's keyword of the
same depth ends it. Both gave the same answer in 5,024 compiles and in 57,000 programs of `tests/abrt.py` and `tests/crashes.py`.

## Tests

The scripts of the checks that the pull request names are in `tests/`. They have the paths of the session's container in them.

- `cmpq.py`: each object of the corpora and samples from both drivers, head against base. `samefn.py`: the machine code of single functions.
- `tyfuzz.py`: random operands against clang by size, alignment and `_Generic`. `nestfuzz.py`, `values.py`, `crashes.py`: random constants that
  nest and declare. `sizes.py`: random sizes in parameter lists.
- `deep.py`, `deep2.py`, `nest*.py`: time by depth. `slices.py`, `collide.py`: bodies that wait, at each distance between two of them.
- `vecfuzz.py`: random expressions with vectors against `main` and clang, by verdict and object. `newacc.py`: what only the head takes.
- `argfuzz.py`: random calls and assignments in operands that aren't evaluated. `walks.py`: how often `wf_type_walk_expr` runs, by depth of nested calls.
- `shrink.py`, `shrinkv.py`: make a failing program small. `selfdiff.py`, `incl.py`: callgrind's counts by function, head against base.
