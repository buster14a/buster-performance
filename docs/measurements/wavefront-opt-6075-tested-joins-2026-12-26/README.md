# Conditions that branch at once

For [buster#6075](https://github.com/buster14a/buster/issues/6075), 26 December 2026. A `?:`, `&&` or `||` in parentheses made a number, 1 or 0, that the branch behind it
tested again. Now each side branches where it is. This replaces step 2 of [buster#5620](https://github.com/buster14a/buster/issues/5620).

**The result is [the head that is to be merged](#the-head-that-is-to-be-merged).** Its run times are those of [the first merged pair](#the-merged-pair), whose timed objects are the same bit for bit. The sections
behind that are of the commits before the merge, with each part alone.

## The head that is to be merged

- **Head:** `ad0ee5c4aed2b81fbe676ff7840d9da377207156`. **Base:** `2d0e870dd76f07e3493006fb913e93b388fc36db`, `main` on 27 December.
- **New in it:** `main` once more, and a compile-time saving that pays for what the change costs small files.

### The saving

`wf_opt_record_file_decl_cold` was the largest function in the c-testsuite's files, 6.3% of all instructions by single steps over 25 of them. 3.9% was one loop that looked for the end of a declaration token by
token. It ran for every prototype with something behind its parameters, such as the `__attribute__` in glibc's headers. `wf_opt_decl_item_end` gets the brackets and separators of 64 tokens as masks and looks only
at those. `wf_opt_find_matching_rparen` uses such masks too.

| Instructions, single steps | `main` | Change alone | And the first walk | And the search for `)` |
| --- | ---: | ---: | ---: | ---: |
| c-testsuite, 13 files | 7,956,792 | +0.01% | -2.28% | **-2.61%** |
| c-testsuite, 12 files | 4,789,444 | +0.02% | -1.86% | **-2.07%** |
| musl, 14 files | | 13,694,564 | -0.04% | +0.46% |

The musl row is against the change alone. Its headers have no attributes and short parameter lists, and the search has a fixed cost of 62 instructions. It mispredicts less, so the files don't take longer.

**Three versions in one hold,** four placements with four fresh copies each ([samples](raw/compile/h1.txt), [and](raw/compile/h2.txt), [tables](raw/compile/h.table.txt)), user cycles against `main`:

| | Change alone | With the saving |
| --- | ---: | ---: |
| c-testsuite, two holds | -0.03%, +0.17% | **-2.34%, -2.19%** |
| c-testsuite at p2112 | -1.11%, -0.79% | **-3.31%, -2.91%** |
| Lua | +0.13% | **-1.22%** |
| musl | +0.82% | **+0.19%** |

### Compile time

`wf_bench --sweep`, `buster-wf-opt -O2`, eight placements, four fresh copies a build, 25 rounds, in three parts ([samples, manifests and reports](sweep), `x1` to `x3`). **Every reading is within 1.01:**

| Corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | Mean | Slowest | `main` again | Copies of `main` apart |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| lua33 | 1.0033 | 0.9917 | 0.9913 | 0.9871 | 0.9877 | 0.9902 | 0.9874 | 0.9874 | **0.9908** | 1.0033 | 1.0011 | 0.49% |
| ctest220 | 0.9864 | 0.9843 | 0.9797 | 0.9790 | 0.9705 | 0.9848 | 0.9791 | 0.9796 | **0.9804** | 0.9864 | 1.0007 | 1.93% |
| musl1336 | 1.0000 | 0.9894 | 0.9923 | 0.9946 | 0.9996 | 0.9946 | 0.9916 | 0.9890 | **0.9939** | 1.0000 | 0.9987 | 1.64% |
| sqlite3 | 0.9976 | 0.9979 | 0.9997 | 0.9964 | 0.9969 | 0.9921 | 0.9985 | 1.0005 | **0.9975** | 1.0005 | 1.0013 | 0.78% |
| shell | 0.9951 | 0.9963 | 0.9972 | 0.9951 | 0.9919 | 0.9926 | 0.9911 | 0.9904 | **0.9937** | 0.9972 | 1.0004 | 0.73% |
| radbin | 1.0015 | 0.9989 | 0.9976 | 0.9932 | 0.9953 | 0.9999 | 0.9955 | 0.9926 | **0.9968** | 1.0015 | 0.9995 | 0.63% |
| raddbg | 0.9990 | 0.9960 | 1.0038 | 0.9978 | 0.9974 | 0.9961 | 0.9978 | 0.9954 | **0.9979** | 1.0038 | 0.9993 | 0.55% |
| lnk | 0.9956 | 0.9969 | 0.9944 | 0.9925 | 0.9974 | 0.9976 | 0.9953 | 0.9932 | **0.9954** | 0.9976 | 0.9996 | 0.74% |

**`-O0`:** `wf_cc.o` and `buster-wf-cc` of head and base are the same bit for bit (`c25cb66ca9570d336bbc4f1ccdf4c8dbef08dc23bb9d51643d3c14fba3732e17` and
`a49b16aa565efc9efaa514e3ff4567927e52dea6a786a0827c5bf5ccb9d776e2`, `vector` target, flags of `tools/wavefront/drivers.flags`).

### Run time

**The run times of [the first merged pair](#run-time-of-the-merged-pair) are those of this one.** All 37 objects of the timed programs (Lua, SQLite with speedtest1, `radbin`, `radlink`) are the same bit for bit in both bases,
and in both heads ([timed.sh](scripts/timed.sh)). So the two readings over #5520's limits at single placements stay as well. David granted the exception for this pull request on 27 December: its limits count over twelve builds.

### Checks

- **Same result as the old walks:** 6 million random token lists for the first and 8 million for the second, with brackets that don't match and lengths across blocks of 64 ([walkcmp.c](scripts/walkcmp.c), [rpcmp.c](scripts/rpcmp.c)). A build that ran old and new
  side by side found no difference in any declaration of the c-testsuite, Lua, musl, SQLite, RAD's tools and the fixtures. All 1,866 objects are the same with and without the saving.
- **`opt1_decl_item_end`** in `wf_opt_test`: 24 token lists with their ends worked out by hand, each stretched by up to 130 names at each place. It finds all 14 mistakes that were planted in the walks ([wfaults.py](scripts/wfaults.py)).
- **`wf_gates` in full,** all 20 groups. `build.sh check-call-graph` finds no recursion. `wf_host_isa_test` passes, and the AVX2 version builds.
- **Random programs on the head:** 3,600 functions of [conds.py](scripts/conds.py) and 2,400 large ones of [stress.py](scripts/stress.py) at `-O2`, Csmith's seeds 27001 to 27300 (269 right) and YARPGen's 6301 to 6600 (226 right, 8 refused for
  too many parameters), both at `-O0` to `-O3`. None is wrong.


## The merged pair

- **Head:** `28f29cf9605fbfa5dccf79047cb3f7268fee0cec`, with `main` merged. The commit behind it, `0f5ff57b4`, changes a document only.
- **Base:** `8ce35e5c6d68b77114af33c8c161b360173c8e02`, `main` of that evening.

New since `c716debfa`: nested joins are walked with an explicit stack instead of recursion, which writes the same objects for 260 units (Lua, the c-testsuite, SQLite with shell and speedtest1, RAD's three tools),
and `main` brought [#6531](https://github.com/buster14a/buster/pull/6531), which changes generated code, and #6527.

### Compile time of the merged pair

`wf_bench --sweep`, `buster-wf-opt -O2`, eight placements, four fresh copies a build, 25 rounds, in three parts ([samples, manifests and reports](sweep), `w1` to `w3`):

| Corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | Mean | Slowest | `main` again | Copies of `main` apart |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| lua33 | 0.9968 | 1.0029 | 0.9985 | 0.9999 | 1.0002 | 0.9963 | 0.9980 | 0.9955 | **0.9985** | 1.0029 | 1.0002 | 0.86% |
| ctest220 | 1.0038 | 1.0060 | 0.9944 | 0.9994 | 1.0145 (first 1.0128) | 1.0008 | 0.9998 | 1.0054 | **1.0030** | 1.0145 | 1.0006 | 1.17% |
| musl1336 | 0.9968 | 1.0011 | 1.0035 | 1.0030 | 0.9956 | 1.0001 | 1.0014 | 1.0014 | **1.0004** | 1.0035 | 1.0020 | 1.36% |
| sqlite3 | 0.9985 | 1.0024 | 0.9998 | 1.0016 | 1.0005 | 1.0013 | 1.0041 | 0.9978 | **1.0008** | 1.0041 | 1.0000 | 0.63% |
| shell | 0.9972 | 0.9967 | 0.9985 | 0.9990 | 0.9996 | 0.9942 | 1.0004 | 0.9993 | **0.9981** | 1.0004 | 1.0000 | 0.77% |
| radbin | 0.9949 | 0.9937 | 0.9981 | 1.0021 | 0.9999 | 0.9915 | 1.0000 | 1.0030 | **0.9979** | 1.0030 | 1.0002 | 0.66% |
| raddbg | 0.9998 | 0.9992 | 0.9994 | 1.0039 | 1.0015 | 0.9980 | 1.0014 | 1.0018 | **1.0006** | 1.0039 | 0.9998 | 0.50% |
| lnk | 0.9998 | 0.9953 | 0.9997 | 1.0019 | 1.0007 | 0.9964 | 0.9992 | 1.0024 | **0.9994** | 1.0024 | 0.9983 | 0.81% |

**One reading is over 1.01: the c-testsuite at p2112, 1.0145, timed twice (first 1.0128).** The sweep before the merge had 1.0118 at p528 and 1.0128 at p2112.

**A small part of that is real, and it isn't explained.** In one hold with the sweep's own binaries, 16 fresh copies each ([table](raw/compile/g1.table.txt), [samples](raw/compile/g1.txt)), the head
takes 0.74% more user cycles and 1.0% more kernel cycles on average over p0, p528, p2112 and p3696; at p2112 1.8% of both. Single copies of one binary differ by up to 3.7%. The two sweeps' means over eight
placements say 1.0016 and 1.0030. What was looked at:

- **Instructions:** +0.08% by the processor's counter, +0.01% and +0.02% by single steps over 25 files ([exact counts](raw/compile/exact.txt)).
- **Code touched:** 0.1% to 0.2% more lines of 64 bytes and 0.3% more pages, by the addresses of an exact count of the version before.
- **Page faults** are the same within 3 of 1,100, and so are the system calls but for 4 `ftruncate`, since four objects are shorter now.
- **Micro-op cache misses** go from -1.9% to +5.1% by placement, on average +1.4%.

### Run time of the merged pair

Six holds, arms in turn, no run failed. All outputs are the same but for the order in which RAD's linker prints its "File ... written" lines, which changes with `main`'s build too.

**Twelve builds of each kind,** six runs each, mean with its standard error. Seeded ([samples](raw/merged/seeded.txt)):

| User cycles, 12 seeds | Today, M | With the change |
| --- | ---: | ---: |
| arithmetic | 213 | -7.5 ±0.6 |
| calls | 125 | -0.7 ±1.3 |
| closures | 382 | -3.6 ±0.7 |
| strings | 251 | -0.7 ±0.4 |
| tables | 299 | -2.8 ±0.3 |
| **Lua, all five** | 1271 | -3.2 ±0.3 |
| **speedtest1** | 1500 | -0.4 ±0.1 |
| `radbin` | 214 | -0.3 ±0.2 |
| `radlink` | 2317 | -0.8 ±0.4 |

Plain ([samples](raw/merged/plain.txt), the holds with twelve seeds):

| User cycles, 12 seeds | Today, M | With the change |
| --- | ---: | ---: |
| arithmetic | 216 | -9.0 ±0.5 |
| calls | 128 | -8.0 ±1.3 |
| closures | 374 | -3.6 ±0.5 |
| strings | 249 | +1.3 ±0.9 |
| tables | 297 | -3.9 ±0.9 |
| **Lua, all five** | 1263 | -4.1 ±0.3 |
| **speedtest1** | 1490 | -0.5 ±0.2 |
| `radbin` | 212 | -0.8 ±0.3 |
| `radlink` | 2310 | -1.1 ±0.3 |

Instructions: Lua -3.8%, speedtest1 -0.8%, `radbin` -1.7%, `radlink` -1.6%.

**The rule of [buster#5520](https://github.com/buster14a/buster/issues/5520):** medians of 26 interleaved pairs at each of three placements ([guard.py](scripts/guard.py)). The last column is the mean over all twelve plain builds.

| | Limit | Placement 1 | 2 | 3 | Geometric mean of the three | Twelve builds |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| speedtest1 | 1.01 | **1.0152** | 0.9881 | 0.9942 | 0.9991 | 0.9952 ±0.0026 |
| `radbin` | 1.01 | 0.9975 | 0.9696 | 1.0045 | 0.9904 | 0.9937 ±0.0029 |
| `arithmetic` | 1.02 | 0.8849 | 0.9122 | 0.9029 | 0.8999 | 0.9087 ±0.0054 |
| `calls` | 1.02 | 0.8886 | 0.8821 | 0.8990 | 0.8899 | 0.9200 ±0.0126 |
| `closures` | 1.02 | 0.9798 | 0.9959 | 0.9748 | 0.9834 | 0.9684 ±0.0070 |
| `strings` | 1.02 | 1.0009 | **1.0521** | 1.0007 | 1.0176 | 1.0127 ±0.0088 |
| `tables` | 1.02 | 0.9731 | 0.9729 | 0.9753 | 0.9738 | 0.9663 ±0.0027 |
| `radlink` | 1.01 | 0.9648 | 0.9924 | 0.9886 | 0.9819 | 0.9893 ±0.0029 |

**Two of the 24 readings are over their limits:**

- **speedtest1 at placement 1** is one build of twelve. The other eleven with the change lie between -1.3% and -0.3% of `main`'s mean.
- **`strings` at placement 2** isn't alone. Five of the twelve plain builds with the change take 2.4% to 4.0% more than `main`'s mean, the others between -2.8% and +1.2%. `main`'s own go from -2.1% to +1.8%.
  Over seeded builds, which also vary the number of stores, the script is 0.7% ±0.4 faster. So its two states depend on where the code lies, and in plain builds the change meets the slow one more often.

Over twelve builds all programs are within the limits.

### Checks of the merged pair

- **`wf_gates` in full:** `build`, `opt`, `san`, `self`, `tile`, `ctest`, `sqlite`, `lua`, `musl`, `rad`, `skip`, `objcheck`, `cxx`, `calls`, `msan`, `equiv`, `tsan`, `csmith`, `number` and `gen`. `build.sh check-call-graph` finds no recursion.
- **The list of blocks with direct phis,** which the review asked about. B1 lists up to 64 of them, and a join that is taken back takes its entry out. If one was missing or there twice, a join that stays would have its values exchanged.
  [stress.py](scripts/stress.py) makes large functions in which joins that stay alternate with ones that go, each with another value on each way, up to 190 such blocks. 5,520 of them agree with clang, in a
  build that also compares the list with the blocks at the end of each function ([dphi.patch.py](scripts/dphi.patch.py)). That build compiled SQLite, Lua and RAD's tools as well.
- **Three mistakes planted in that bookkeeping** ([lists.sh](scripts/lists.sh)): an entry too many goes, the entry stays, a list that overflowed counts as whole again. 60, 1 and 20 of 60 random programs show them, all through the
  check of the IR. The new family `many_joins` catches each.
- **Random conditions** on the merged head: 14,400 functions at `-O2` and 3,000 at `-O0` give clang's answers. 8,400 and 1,800 of them come from [conds.py](scripts/conds.py), the others from [stress.py](scripts/stress.py).
- **Planted faults** ([faults.py](scripts/faults.py), [result](raw/faults.merged.txt)): 30 of 33 are caught, 26 of them by the families. Four of the 33 are in the new walk. The three that aren't caught can't change what a program does, for the reasons given below.

# Before the merge

Compared: `T` is `main` at `9ef886cfb`. `P` adds [the finished change of `codex/wf-pred-20261226`](../wavefront-opt-6075-predicate-values-2026-12-26), which uses a
comparison directly that was made into an `int` and is tested right away (`91af11429`). `Q` also takes such joins back.

**Two commits stand for `Q`.** The programs that were timed come from `27a937057`. The compile time, the gates, the faults and the last random programs are of the final code, `c716debfa`.
It writes the same objects bit for bit for all timed programs and for SQLite's shell and `raddbg`, 40 in all. The commits behind it change documents only.

## Run time

Ryzen 7 9700X, CPU 2, under the lock, in four holds ([hold-v.sh](scripts/hold-v.sh)). Twelve builds of each kind, four runs each, arms in rotating order. All
2,304 runs ended with 0. The outputs of the scripts and of speedtest1 are the same in all arms, and so are the files that `radlink` and `radbin` write ([runs.py](scripts/runs.py)).

"Seeded" builds differ in placement and in the number of stores ([vary.py](scripts/vary.py)), as described in
[the design](https://github.com/buster14a/buster/blob/main/docs/wavefront-registers.md#timing-generated-code-on-zen-5). [Samples](raw/seeded.txt).

| User cycles, 12 seeds | Today, M | `P`: comparisons used directly | `Q`: also joins taken back |
| --- | ---: | ---: | ---: |
| arithmetic | 215 | -3.0 ±0.4 | -7.8 ±0.4 |
| calls | 125 | -1.5 ±0.9 | -1.5 ±1.1 |
| closures | 382 | -3.3 ±0.8 | -3.3 ±0.4 |
| strings | 252 | +0.2 ±0.5 | -1.0 ±0.5 |
| tables | 298 | -1.7 ±0.4 | -2.6 ±0.3 |
| **Lua, all five** | 1272 | -2.0 ±0.3 | -3.3 ±0.2 |
| **speedtest1** | 1498 | +0.2 ±0.2 | -0.4 ±0.1 |
| `radbin` | 225 | +0.0 ±0.3 | -0.7 ±0.2 |
| `radlink` | 2348 | -0.3 ±0.3 | -0.3 ±0.2 |

"Plain" builds differ only in placement. [Samples](raw/plain.txt).

| User cycles, 12 seeds | Today, M | `P`: comparisons used directly | `Q`: also joins taken back |
| --- | ---: | ---: | ---: |
| arithmetic | 216 | -3.4 ±0.6 | -9.3 ±0.4 |
| calls | 127 | -6.0 ±1.2 | -6.9 ±1.1 |
| closures | 376 | -1.7 ±1.1 | -3.4 ±0.6 |
| strings | 250 | +0.2 ±1.0 | +0.3 ±0.9 |
| tables | 294 | -1.4 ±0.2 | -2.8 ±0.2 |
| **Lua, all five** | 1262 | -2.0 ±0.4 | -3.9 ±0.3 |
| **speedtest1** | 1497 | +0.0 ±0.4 | -0.6 ±0.3 |
| `radbin` | 220 | +0.8 ±0.5 | +0.1 ±0.2 |
| `radlink` | 2350 | -0.9 ±0.3 | -1.0 ±0.3 |

Taking joins back, over `P` alone: Lua -1.3% ±0.3 and -1.9% ±0.4, speedtest1 -0.5% ±0.2 and -0.6% ±0.3, `radbin` -0.7% ±0.3 and -0.7% ±0.6, `radlink` +0.1% ±0.3 and 0.0% ±0.3.

Instructions: Lua -2.4% with `P` and -3.8% with `Q`, speedtest1 -0.4% and -0.8%, `radbin` -0.7% and -1.7%, `radlink` -1.0% and -1.6%.

[raw/first](raw/first) has the same comparison of an earlier version on `2949fc9c4`: Lua -4.2% ±0.5 and -4.0% ±0.3 with both changes.

## What changes in the code

| | `T` | `P` | `Q` |
| --- | ---: | ---: | ---: |
| `lvm.c`: instructions | 9,264 | 9,125 | 8,711 |
| `lvm.c`: places that test a constant they have just made ([jj.py](scripts/jj.py)) | 93 | 95 | 8 |
| `luaV_execute`: variables that something may read before any write, of 67 ([early.py](scripts/early.py)) | | 29 | 0 |
| `sqlite3.c`: instructions | 246,724 | 246,046 | 244,664 |

In `sqlite3.c` `Q` leaves 351 such places, `P` 330. The nine of `sqlite3FixTriggerStep` are results of inlined functions: `sqlite3WalkExpr` returns 0 or a call's value,
and its caller tests that. This change doesn't reach them, since the inliner writes such a result to a variable.

[tn.c](scripts/tn.c) is the shape of Lua's number macro in a loop with a call. With `P` both numbers live in memory, `-0x50(%rbp)` and `-0x40(%rbp)`, since they look alive
over the call. With `Q` they're in `xmm0` and `xmm1`.

## Compile time

`wf_bench --sweep` with `buster-wf-opt -O2`, `c716debfa` over its base `9ef886cfb`, in three parts, eight placements, four fresh copies a build, 25 rounds:

| Corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | Mean | Slowest | `main` again | Copies of `main` apart |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| lua33 | 0.9993 | 1.0067 | 0.9988 | 0.9979 | 0.9998 | 0.9992 | 0.9981 | 1.0010 | **1.0001** | 1.0067 | 1.0002 | 0.49% |
| ctest220 | 0.9993 | 1.0118 (first 1.0136) | 0.9908 | 0.9955 | 1.0128 (first 1.0116) | 1.0069 | 1.0002 | 0.9956 | **1.0016** | 1.0128 | 1.0018 | 1.20% |
| musl1336 | 1.0008 | 1.0043 | 0.9972 | 0.9978 | 0.9928 | 0.9991 | 1.0056 | 1.0085 | **1.0008** | 1.0085 | 1.0014 | 1.78% |
| sqlite3 | 0.9952 | 1.0009 | 0.9973 | 0.9931 | 0.9970 | 1.0006 | 0.9977 | 1.0028 | **0.9981** | 1.0028 | 1.0008 | 0.69% |
| shell | 0.9976 | 1.0010 | 0.9955 | 0.9953 | 0.9896 | 0.9978 | 0.9959 | 0.9970 | **0.9962** | 1.0010 | 1.0021 | 1.92% |
| radbin | 0.9950 | 0.9951 | 0.9986 | 0.9942 | 0.9995 | 0.9964 | 1.0027 | 1.0046 | **0.9983** | 1.0046 | 0.9985 | 0.74% |
| raddbg | 1.0017 | 1.0020 | 0.9986 | 0.9996 | 0.9993 | 0.9994 | 0.9995 | 1.0038 | **1.0005** | 1.0038 | 0.9995 | 0.47% |
| lnk | 0.9924 | 1.0000 | 0.9971 | 0.9964 | 0.9993 | 0.9979 | 0.9992 | 1.0035 | **0.9982** | 1.0035 | 1.0000 | 0.58% |

**Two readings of the c-testsuite are over 1.01,** 1.0118 and 1.0128, each timed twice. The other seven corpora are within the limit at every placement.
[Samples, manifests and reports](sweep).

### The c-testsuite

- **Its mean is `main`'s,** 1.0016 against 1.0018 for `main` over itself.
- **Work:** 0.02% and 0.03% more instructions, counted by single steps over 25 of its 220 files in two halves ([many.sh](scripts/many.sh), [sum.py](scripts/sum.py)), against `opt-X`, which differs
  from the final code by one inlined comparison.
- **Placement:** in one hold with four fresh copies ([ps8.sh](scripts/ps8.sh)) `main` alone varies by 1.1% to 1.5% between four placements. The misses of the micro-op cache against `main`
  read -0.7%, +7.7%, -4.5% and +7.3% at these placements, and the cycles -0.8%, +1.5%, -0.2% and +0.7% ([table](raw/compile/f1.table.txt)). The branch misses are the same.

### What the first versions cost, and why

| `sqlite3.c`, over the finished branch alone | Cycles |
| --- | ---: |
| `e5cff2b64`, the first version | +0.70% |
| With one comparison instead of a search | +0.38% |
| With nothing new on the common paths | +0.01% |

([c1](raw/compile/c1.table.txt) and [c2](raw/compile/c2.table.txt), four placements each.) The first version's sweep read 1.0053 for `sqlite3.c` on average and 1.0150 at the slowest placement of the
c-testsuite. The second's, `27a937057`, had `sqlite3.c` at 1.0006 but the c-testsuite at 1.0062 and 1.0237 ([report](sweep/missed/27a937057-part1.txt)). It ran hardly more instructions, but the start of an `if`
had grown by 262 bytes, the end of a block by 101, and 3.5 KB of rare functions lay between B1's warm ones. In the final code these are +88 and -155 bytes, and the rare ones lie with the other cold code.

## Checks

- **`wf_gates` in full** on `c716debfa`: `build`, `opt`, `san`, `self`, `tile`, `ctest`, `sqlite`, `lua`, `musl`, `rad`, `skip`, `objcheck`, `cxx`, `calls`, `msan`, `equiv`, `tsan`, `csmith`, `number` and `gen`.
- **The family `tested_joins`** in `wf_opt_b1_test`: 23 functions with the order of their side effects from clang and gcc, the joins and branches that may be left, worked out by hand, no variable alive
  before a write, and no block that nothing leads to but that leads somewhere. Without the change it fails.
- **Random conditions** ([conds.py](scripts/conds.py)): nested ones with side effects, assignments to locals, to a global, a volatile, a bit-field and array elements and through a pointer, statement expressions, jumps out, calls
  that don't return and long chains. 24,600 functions at `-O2` and 3,600 at `-O0` give clang's answers with the final code, and 24,600 with an earlier version. The first version of the generator only assigned to local variables and missed two mistakes that lost a store.
- **Planted faults** ([faults.py](scripts/faults.py), [result](raw/faults.txt)): 26 of 29 are caught, 22 of them by the family. The other three can't change what a program does: a counter that is too high costs a later step time, a join of two
  equal constants comes out right, and the low half of a value with open edges never equals a join's, since rows always stand between them.
- **Random programs,** at `-O0` to `-O3` against clang: with the final code Csmith's seeds 26001 to 26600, 513 right, and YARPGen's 5601 to 6300, 540 right and 16 refused at known limits. None is wrong. With `27a937057` Csmith's 24801 to 26000, 1,051 right, and YARPGen's 4201 to 5600, 1,089 right and 18 refused at known
  limits. YARPGen's seed 5367 ran out of time at two levels while that run was paused; the same binaries give clang's answer.
