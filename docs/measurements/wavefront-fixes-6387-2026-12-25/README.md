# The fixes of buster#6387: nine sweeps, mispredicted branches and the place of the code

buster#6387 changes the parser of declarations and the arguments of calls (transparent unions, buster#6261), the seq_cst stores of atomics
(buster#6301), and the symbols that an object has (buster#6318). `wf_bench --sweep` on the 9700X timed five heads: medians of a build
after itself, in the order main, head, head, main, 4 fresh copies a build, 25 rounds. The limit is 1.01 at the slowest placement.

| Head | `buster-wf-cc`, slowest | `buster-wf-opt -O2`, slowest |
| --- | ---: | ---: |
| `c52080c4` over `681421d5` | 1.0086 | 1.0079 |
| `5198e051` over `ee9bb872` | 1.0123, over it | not timed |
| `20e8baa1` over `ca6d9697` | 1.0088 | 1.0120, over it |
| `04e5c57a` over `9f10350c` | 1.0075 | 1.0084 |
| `bf4e2bed` over `e9155958`: what landed | 1.0056 | 1.0088 |

## `c52080c4`: both within the limit

The first form, before the reviews' tests and before ordinary unions were refused again.

`buster-wf-cc`:

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0018 | 1.0032 | 1.0003 | 1.0017 | 0.9973 | 0.9999 | 1.0037 | 1.0057 | **1.0017** | 1.0057 | 0.9995 | 1.18% |
| shell | 1.0007 | 1.0048 | 1.0032 | 1.0037 | 1.0033 | 1.0003 | 1.0077 | 1.0077 | **1.0039** | 1.0077 | 0.9997 | 3.03% |
| lua33 | 1.0046 | 1.0066 | 1.0034 | 1.0028 | 1.0023 | 1.0085 | 1.0086 | 1.0079 | **1.0056** | 1.0086 | 1.0018 | 1.27% |
| musl1336 | 1.0005 | 1.0007 | 1.0052 | 1.0009 | 1.0008 | 1.0065 | 1.0075 | 1.0037 | **1.0032** | 1.0075 | 0.9999 | 0.72% |
| ctest220 | 1.0016 | 1.0042 | 1.0034 | 1.0011 | 1.0017 | 1.0044 | 1.0073 | 1.0030 | **1.0033** | 1.0073 | 1.0071 | 1.10% |

`buster-wf-opt -O2`:

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0010 | 0.9994 | 1.0020 | 1.0050 | 0.9983 | 1.0003 | 0.9998 | 0.9991 | **1.0006** | 1.0050 | 1.0008 | 0.55% |
| shell | 1.0046 | 1.0006 | 1.0027 | 1.0000 | 0.9983 | 0.9984 | 0.9966 | 1.0001 | **1.0002** | 1.0046 | 1.0004 | 0.60% |
| lua33 | 1.0050 | 1.0022 | 1.0008 | 1.0052 | 0.9958 | 0.9999 | 1.0022 | 1.0057 | **1.0021** | 1.0057 | 1.0002 | 0.72% |
| musl1336 | 1.0047 | 1.0079 | 0.9984 | 1.0057 | 0.9998 | 0.9997 | 1.0028 | 1.0014 | **1.0026** | 1.0079 | 0.9995 | 0.56% |
| ctest220 | 0.9998 | 1.0022 | 1.0010 | 1.0029 | 1.0008 | 1.0000 | 1.0051 | 1.0031 | **1.0019** | 1.0051 | 1.0006 | 0.47% |

## `5198e051`: `buster-wf-cc` over the limit at one placement

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0004 | 1.0037 | 1.0079 | 1.0044 | 0.9989 | 1.0036 | 1.0033 | 1.0026 | **1.0031** | 1.0079 | 1.0005 | 0.55% |
| shell | 1.0052 | 1.0070 | 1.0032 | 1.0067 | 1.0037 | 1.0099 | 1.0030 | 1.0041 | **1.0054** | 1.0099 | 1.0013 | 0.51% |
| lua33 | 1.0039 | 1.0123 (first 1.0127) | 1.0020 | 1.0026 | 1.0056 | 1.0076 | 1.0004 | 1.0013 | **1.0045** | 1.0123 | 1.0020 | 1.70% |
| musl1336 | 1.0059 | 1.0073 | 1.0027 | 1.0061 | 1.0045 | 1.0082 | 1.0008 | 1.0037 | **1.0049** | 1.0082 | 0.9992 | 1.04% |
| ctest220 | 1.0030 | 1.0032 | 1.0023 | 1.0006 | 1.0020 | 1.0046 | 1.0002 | 0.9977 | **1.0017** | 1.0046 | 1.0066 | 1.19% |

**What was changed for it.** The search for `extern` objects that nothing names (buster#6318) looped over the matches among four relocations at
a time, and which of them name a symbol of the searched range is as good as random. `dda89188` lets each relocation mark a slot instead,
and those of other symbols share one that nobody reads.

**Counters**, each head against its own base (`counts.txt`, `counts-final.txt`; `count.sh`: `perf stat -r 15` of the sweeps' own binaries, one core):

| corpus | placement | instructions, `5198e051` | `20e8baa1` | mispredicted branches, `5198e051` | `20e8baa1` |
| --- | --- | ---: | ---: | ---: | ---: |
| sqlite3 | p0 | +99,906 (+0.10%) | +93,205 (+0.09%) | +3,875 | +2,766 |
| sqlite3 | p528 | +99,737 (+0.10%) | +93,037 (+0.09%) | +4,112 | +2,835 |
| shell | p0 | +65,401 (+0.18%) | +57,208 (+0.16%) | +2,660 | +1,483 |
| shell | p528 | +65,394 (+0.18%) | +57,202 (+0.16%) | +1,856 | +2,247 |
| lua33 | p0 | +96,537 (+0.11%) | +102,076 (+0.12%) | +3,059 | +3,752 |
| lua33 | p528 | +96,495 (+0.11%) | +102,033 (+0.12%) | +12,644 | +3,642 |
| musl (string, stdio) | p0 | -55,721 (-0.16%) | -54,264 (-0.15%) | +1,142 | +1,525 |
| musl (string, stdio) | p528 | -55,950 (-0.16%) | -54,491 (-0.15%) | +3,413 | +2,493 |

So the change saved about 1,200 mispredicted branches on `sqlite3.c`, not the 3,000 to 4,000 that its commit message names: that was the whole
difference to `main`, and about 2,800 of it are left. I haven't looked for their source. On Lua it saved none at p0. The 12,644 at p528,
the placement that was over the limit, are gone, but `main` was merged in between, so that may be the placement and not the change.

## `20e8baa1`: `-O2` over the limit at two placements

`buster-wf-cc`:

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0041 | 1.0041 | 1.0032 | 0.9985 | 1.0010 | 0.9973 | 1.0021 | 1.0031 | **1.0017** | 1.0041 | 1.0002 | 0.38% |
| shell | 1.0012 | 1.0036 | 1.0021 | 0.9958 | 0.9995 | 0.9942 | 1.0030 | 1.0013 | **1.0001** | 1.0036 | 1.0026 | 1.66% |
| lua33 | 1.0088 | 1.0057 | 1.0048 | 0.9990 | 0.9946 | 0.9909 | 0.9920 | 0.9997 | **0.9994** | 1.0088 | 1.0015 | 0.64% |
| musl1336 | 1.0045 | 1.0071 | 1.0064 | 1.0012 | 1.0041 | 0.9969 | 0.9983 | 0.9991 | **1.0022** | 1.0071 | 0.9998 | 0.79% |
| ctest220 | 1.0031 | 1.0041 | 1.0046 | 1.0000 | 1.0009 | 0.9916 | 0.9940 | 0.9948 | **0.9991** | 1.0046 | 1.0064 | 1.25% |

`buster-wf-opt -O2`:

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0000 | 1.0009 | 0.9965 | 0.9987 | 1.0033 | 0.9984 | 0.9950 | 1.0007 | **0.9992** | 1.0033 | 0.9994 | 0.72% |
| shell | 1.0005 | 1.0005 | 0.9982 | 0.9978 | 1.0030 | 0.9949 | 1.0000 | 1.0024 | **0.9997** | 1.0030 | 0.9997 | 0.42% |
| lua33 | 0.9932 | 1.0035 | 1.0029 | 1.0033 | 1.0032 | 1.0010 | 1.0011 | 0.9999 | **1.0010** | 1.0035 | 0.9993 | 0.73% |
| musl1336 | 0.9882 | 1.0120 (first 1.0125) | 1.0071 | 1.0115 (first 1.0109) | 1.0086 | 0.9959 | 0.9951 | 0.9973 | **1.0019** | 1.0120 | 0.9994 | 1.45% |
| ctest220 | 0.9907 | 0.9961 | 1.0021 | 1.0037 | 1.0067 | 1.0021 | 1.0037 | 1.0025 | **1.0009** | 1.0067 | 1.0003 | 1.48% |

Both cells over the limit were timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| musl1336 at p528 | 1.0120 | 1.0009 | 0.96% |
| musl1336 at p1584 | 1.0115 | 0.9944 | 0.85% |

**Counters of `-O2` on musl's 1,336 units,** the head over `main` (`musl.sh`, `musl-O2.txt`):

| placement | cycles | instructions | mispredicted branches | misses of the op cache |
| --- | ---: | ---: | ---: | ---: |
| p0 | 0.9825 | 1.00011 | 0.9743 | 0.9356 |
| p528 | 1.0125 | 1.00011 | 1.0119 | 1.0090 |
| p1584 | 1.0095 | 1.00011 | 0.9949 | 1.0591 |

So the change retires 0.011% more instructions there, and the cycles go up at two placements and down at a third, about as the misses of the op
cache do. The symbols showed why: the new cold functions were linked in front of the optimizer's hot code and moved it by 2,752 to
3,120 bytes, so 39% of the cycles were in functions within 400 bytes of their page offset on `main`. By function (`profile-p528.txt`) the largest
rise is in `wf_opt_parse_param_list_flat`, whose source the change doesn't touch.

**A test of that:** the same head with 1,328 bytes of filler behind its cold code (`filled.sh`), which moves most of the hot code by about a page, so
84% of the cycles were in functions within 400 bytes of `main`'s page offset. Four fresh copies each, 11 rounds (`filled-time.sh`):

| placement | the head | with filler | `main` again |
| --- | ---: | ---: | ---: |
| p0 | 0.9850 | 0.9969 | 1.0036 |
| p528 | 1.0121 | 1.0079 | 1.0031 |
| p1584 | 1.0111 | 1.0043 | 1.0019 |

With the hot code back in its place, the head reads 1.0030 on average, and `main`'s own second run 1.0029.

## `04e5c57a`: both within the limit

The new functions and the search are linked behind the hot code, in `.text.wf_cold_end`: 97% (`-O2`) and 99% (`buster-wf-cc`) of the cycles are in
functions within 400 bytes of their page offset on `main`. The search takes 971 bytes instead of 3,283, since its loops aren't unrolled any more.

`buster-wf-cc`:

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9999 | 1.0007 | 0.9983 | 0.9998 (first 1.0119) | 1.0024 | 1.0021 | 1.0013 | 0.9987 | **1.0004** | 1.0024 | 1.0007 | 0.46% |
| shell | 0.9998 | 0.9999 | 1.0028 | 0.9999 | 1.0008 | 0.9981 | 1.0042 | 0.9953 | **1.0001** | 1.0042 | 1.0012 | 1.04% |
| lua33 | 1.0046 | 1.0027 | 1.0013 | 1.0030 | 1.0048 | 1.0032 | 1.0001 | 0.9986 | **1.0023** | 1.0048 | 0.9999 | 1.09% |
| musl1336 | 1.0046 | 1.0047 | 1.0075 | 1.0073 | 1.0009 | 1.0058 (first 1.0100) | 1.0071 | 1.0040 | **1.0052** | 1.0075 | 1.0007 | 0.76% |
| ctest220 | 1.0027 | 1.0022 | 1.0039 | 1.0051 | 1.0024 | 1.0005 | 1.0011 | 1.0019 | **1.0025** | 1.0051 | 1.0029 | 0.87% |

Two cells were timed again:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| sqlite3 at p1584 | 0.9998 | 1.0016 | 0.55% |
| musl1336 at p2640 | 1.0058 | 0.9988 | 0.50% |

`buster-wf-opt -O2`:

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0010 | 0.9955 | 1.0011 | 0.9934 | 0.9954 | 0.9955 | 0.9975 | 0.9964 | **0.9970** | 1.0011 | 1.0019 | 0.97% |
| shell | 1.0005 | 0.9972 | 1.0010 | 0.9972 | 0.9969 | 1.0012 | 0.9999 | 0.9972 | **0.9989** | 1.0012 | 1.0001 | 1.09% |
| lua33 | 1.0010 | 1.0003 | 0.9965 | 0.9974 | 0.9982 | 0.9997 | 0.9988 | 0.9986 | **0.9988** | 1.0010 | 1.0007 | 0.94% |
| musl1336 | 1.0059 | 1.0039 | 0.9935 | 0.9971 | 1.0006 | 0.9988 | 0.9988 | 1.0017 | **1.0000** | 1.0059 | 0.9996 | 1.57% |
| ctest220 | 1.0084 | 0.9996 | 1.0009 | 0.9986 | 0.9987 | 1.0009 | 0.9992 | 0.9974 | **1.0005** | 1.0084 | 1.0000 | 1.78% |

With the code in its place, `buster-wf-cc` shows 0.2% to 0.5% on the corpora of many small files. The search runs once for each file, which is probably what
they pay for; I haven't timed it apart.

## `bf4e2bed`: what landed

buster#6387 was queued before a sweep of its merged revision. So this one ran after it had landed: the merge commit over `main` right before it,
which has buster#6424 and #6383. The merge queue had passed all gates.

`buster-wf-cc`:

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9999 | 0.9995 | 0.9988 | 1.0027 | 0.9957 | 0.9994 | 0.9984 | 1.0002 | **0.9993** | 1.0027 | 1.0009 | 0.70% |
| shell | 0.9976 | 0.9985 | 0.9976 | 1.0009 | 0.9958 | 0.9998 | 0.9995 | 0.9935 | **0.9979** | 1.0009 | 0.9992 | 2.55% |
| lua33 | 0.9969 | 1.0002 | 0.9978 | 1.0018 | 0.9991 | 1.0043 | 1.0000 | 0.9994 | **0.9999** | 1.0043 | 1.0001 | 1.39% |
| musl1336 | 1.0056 | 1.0003 | 1.0001 | 1.0007 | 1.0025 | 1.0046 | 1.0046 | 1.0040 | **1.0028** | 1.0056 | 1.0001 | 0.64% |
| ctest220 | 0.9980 | 1.0014 | 1.0003 | 1.0011 | 1.0006 | 1.0027 | 1.0019 | 1.0013 | **1.0009** | 1.0027 | 1.0038 | 1.05% |

`buster-wf-opt -O2`:

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0021 | 1.0076 | 1.0021 | 1.0012 | 1.0052 | 1.0031 | 1.0007 | 1.0027 | **1.0031** | 1.0076 | 1.0004 | 0.73% |
| shell | 1.0035 | 1.0055 | 1.0034 | 1.0019 | 0.9999 | 1.0016 | 1.0011 | 1.0013 | **1.0023** | 1.0055 | 0.9993 | 0.96% |
| lua33 | 1.0061 | 1.0058 | 0.9994 | 1.0026 | 1.0040 | 1.0011 | 0.9977 | 1.0030 | **1.0025** | 1.0061 | 1.0012 | 0.81% |
| musl1336 | 1.0088 | 1.0088 (first 1.0147) | 1.0055 | 1.0045 | 1.0037 | 1.0018 | 0.9976 | 1.0020 | **1.0041** | 1.0088 | 0.9977 | 1.47% |
| ctest220 | 0.9990 | 1.0075 | 0.9995 | 1.0011 | 1.0056 | 1.0071 | 1.0032 | 1.0025 | **1.0032** | 1.0075 | 1.0006 | 0.74% |

One cell was over the limit at first, and was timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| musl1336 at p528 | 1.0088 | 1.0039 | 1.08% |

So what landed is within the limit in both drivers. The means are 0.2% to 0.4% above 1 for `-O2`, on all five corpora.

## Files

- `cc-*/`, `opt-*/`: each sweep's `manifest` and `machine`. The raw timings (`raw.tar.xz`) are archived: `ARCHIVED.tsv` says how to get
  them back.
- `count.sh`, `counts.txt` (`5198e051`), `counts-final.txt` (`20e8baa1`): the counters of `buster-wf-cc`.
- `musl.sh`, `musl-O2.txt`, `profile-p528.txt`: those of `-O2` on musl. A line of `musl-O2.txt` has the set, the placement, the build, the round,
  and in set A cycles, instructions, mispredicted branches and the kernel's cycles, in set B misses of the op cache, slots without an op from the front end,
  slots that the back end stalled, and ops.
- `filled.sh`, `filled-time.sh`, `filled.tar.xz`: the build with filler and its timings.
- `layout.sh`, `layout.py`: how far the hot code moved between two checkouts, without the 9700X. Worth a minute before a sweep of a change that adds
  cold code.

---
Agent session: [private session](https://claude.ai/code/session_01TiDLnscv2MBwV6kFktbX6i)
Model: Anthropic / claude-opus-5-6
