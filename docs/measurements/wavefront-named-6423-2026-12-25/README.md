# buster#6423: a function that is only asked about leaves no symbol

[buster#6461](https://github.com/buster14a/buster/pull/6461) fixes buster#6423 and five faults around it. Four sweeps, a random test for uses of an
address behind a test, and mistakes planted in the new code.

| Head | `buster-wf-cc`, slowest placement | `buster-wf-opt -O2`, slowest placement |
| --- | ---: | ---: |
| `b4163a32` over `f0a7898c`: the first version, which had a fault | 1.0041 | 1.0066 |
| `ffa30f15` over `ec2e73d7`: what the pull request has | 1.0059 | 1.0070 |

The limit is 1.01. `wf_bench --sweep` on the Ryzen 7 9700X, medians of a build after itself in the order main, head, head, main, 4 fresh copies a build,
25 rounds. `973008f3`, the head behind it, changes only the main program of a test.

## `ffa30f15`

`buster-wf-cc`:

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0007 | 1.0027 | 1.0018 | 1.0040 | 1.0026 | 1.0012 | 1.0028 | 1.0017 | **1.0022** | 1.0040 | 1.0005 | 0.45% |
| shell | 1.0058 | 0.9995 | 1.0054 | 1.0028 | 1.0014 | 1.0017 | 1.0029 | 1.0059 | **1.0032** | 1.0059 | 1.0025 | 0.77% |
| lua33 | 0.9975 | 1.0030 | 1.0038 | 1.0001 | 0.9998 | 1.0045 | 0.9999 | 1.0011 | **1.0012** | 1.0045 | 0.9995 | 1.12% |
| musl1336 | 1.0021 | 0.9987 | 1.0029 | 0.9980 | 0.9986 | 1.0022 | 1.0039 | 1.0018 | **1.0010** | 1.0039 | 0.9986 | 0.62% |
| ctest220 | 1.0019 | 1.0055 | 1.0003 | 0.9984 | 0.9997 | 1.0003 | 1.0025 | 0.9897 | **0.9998** | 1.0055 | 1.0031 | 1.12% |

`buster-wf-opt -O2`:

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0005 | 1.0007 | 1.0012 | 0.9985 | 1.0010 | 1.0051 | 1.0028 | 0.9999 | **1.0012** | 1.0051 | 0.9999 | 0.64% |
| shell | 0.9983 | 1.0039 | 1.0000 | 1.0009 | 0.9999 | 1.0022 | 1.0032 | 1.0006 | **1.0011** | 1.0039 | 1.0007 | 0.48% |
| lua33 | 0.9993 | 0.9991 | 0.9999 | 1.0028 | 1.0030 | 0.9994 | 0.9945 | 0.9988 | **0.9996** | 1.0030 | 0.9995 | 0.65% |
| musl1336 | 1.0059 | 0.9947 | 1.0015 | 1.0037 | 0.9939 | 1.0069 | 1.0007 | 0.9979 | **1.0007** | 1.0069 | 1.0004 | 1.37% |
| ctest220 | 1.0070 | 1.0013 | 0.9974 | 1.0067 | 1.0044 | 1.0043 | 1.0016 | 0.9988 | **1.0027** | 1.0070 | 0.9981 | 0.75% |

## `b4163a32`, the first version

`buster-wf-cc`:

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9959 | 0.9992 | 1.0027 | 1.0008 | 1.0008 | 1.0041 | 0.9988 | 1.0010 | **1.0004** | 1.0041 | 1.0014 | 1.80% |
| shell | 0.9999 | 0.9966 | 1.0008 | 1.0020 | 1.0022 | 0.9997 | 1.0003 | 1.0008 | **1.0003** | 1.0022 | 1.0012 | 0.77% |
| lua33 | 1.0023 | 1.0015 | 0.9985 | 1.0010 | 1.0014 | 0.9991 | 1.0017 | 1.0005 | **1.0007** | 1.0023 | 1.0008 | 0.74% |
| musl1336 | 1.0040 | 1.0000 | 0.9998 | 1.0014 | 1.0019 | 1.0009 | 1.0010 | 0.9996 | **1.0011** | 1.0040 | 0.9989 | 0.96% |
| ctest220 | 1.0012 | 1.0001 | 0.9999 | 0.9999 | 1.0006 | 1.0001 | 1.0006 | 0.9987 | **1.0001** | 1.0012 | 1.0010 | 0.75% |

`buster-wf-opt -O2`:

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0062 | 1.0056 | 1.0007 | 1.0031 | 1.0005 | 1.0063 | 1.0013 | 1.0013 | **1.0031** | 1.0063 | 1.0001 | 0.95% |
| shell | 1.0042 | 1.0051 | 0.9997 | 1.0017 | 1.0018 | 1.0044 | 1.0000 | 0.9997 | **1.0021** | 1.0051 | 0.9996 | 0.70% |
| lua33 | 1.0007 | 1.0041 | 1.0014 | 1.0006 | 0.9999 | 1.0024 | 1.0048 | 0.9965 | **1.0013** | 1.0048 | 1.0015 | 1.34% |
| musl1336 | 1.0065 | 0.9937 | 1.0007 | 1.0066 | 0.9962 | 1.0058 | 1.0020 | 1.0029 | **1.0018** | 1.0066 | 0.9998 | 3.73% |
| ctest220 | 0.9993 | 0.9981 | 0.9953 | 0.9954 | 1.0046 | 0.9984 | 1.0048 | 0.9991 | **0.9994** | 1.0048 | 1.0015 | 0.92% |

**The place of the code.** Additions of 730 bytes to seven cold functions in front of the hot code had moved `memset`, `memmove` and `wf_lower_tile`
by 752 bytes in both drivers. Each addition went into a helper in `.text.wf_cold_end`, so that both builds of a sweep have the hot code at nearly the
same places. In `ffa30f15` 98% of `buster-wf-cc`'s cycles are within 64 bytes of `main`'s place in the page, and in `buster-wf-opt` 95% within 400.
`layout.sh` and `layout.py` of [wavefront-fixes-6387](../wavefront-fixes-6387-2026-12-25) say how far, and `moved.py` which functions.

## Is a tested address used again?

The address of a function that isn't weak is never null, so for `!f` or `if (f)` a load of 1 is as good, and leaves no symbol. The first version
looked for such loads in the encoded bytes: `lea`, then `test` or `cmp $0`. A review asked what makes sure that nothing uses the register afterwards.
Nothing did: `(double)(unsigned long)f` tests the sign and goes on with the value, so that it became 1.0. All 14 gates had passed.

`random/gen.py SEED COUNT OUT` writes functions with any use of such addresses, before and after tests, in expressions, conditions, loops, `switch`,
conversions and assignments. Each function is there twice, once with the functions' names and once with volatile pointers to them. Both must
return the same, so no other compiler is needed. The functions are defined elsewhere, weak and there, weak and missing, defined below their uses, static, and
weak only by a later declaration. `random/run.sh` compiles, links and runs units of 60 such functions:

| Compiler | Units | Functions | Wrong |
| --- | ---: | ---: | ---: |
| the first version, `buster-wf-cc` | 12 | 720 | 3 |
| clang 23.1.8 `-O0`, `-O2` (without the late weak ones, which clang takes to be there) | 24 | 1,440 | 0 |
| the second version, `buster-wf-cc` | 300 | 18,000 | 0 |
| the second version, `-O1`, `-O2` | 300 | 18,000 | 0 |
| `ffa30f15`, `buster-wf-cc` | 300 | 18,000 | 0 |
| `ffa30f15`, `-O1`, `-O2` | 300 | 18,000 | 0 |

**Mistakes planted in the marking** (`mutations/mut.py`, `results.txt`): 17 of 21 are noticed by the fixture `function_truth`, the programs of
`references/named.txt`, `wf_objcheck`, `wf_equiv` or the random test. The other four change nothing that a program can see: no lowering loads an address straight into a
variable's home, a sign test of an address gives the same as one of 1, a test is always followed by its jump or `setcc`, and marking objects
as well is right, too.

## Also found

- The gate with other tile sizes showed that the new loop skipped one group of eight micro-ops in 256: BZHI looks at the low 8 bits of its
  count. Of the 248 uses of BZHI in `src/buster` and `tools` one more had that, `wf_pp_hs_ids_have`, which was wrong code on `main` for macros nested over 255 deep.
- `wf_equiv` took the weakest alignment that any local of a size asks for. Of 60,372 verdicts three change with the new rule.

## Files

- `cc/`, `opt/`, `first-cc/`, `first-opt/`: each sweep's `manifest` and `machine`. The raw timings (`raw.tar.xz`) are archived: `ARCHIVED.tsv` says how to get
  them back.
- `random/`, `mutations/`: the scripts, whose paths are the session's, and their results.

---
Agent session: [private session](https://claude.ai/code/session_01TiDLnscv2MBwV6kFktbX6i)
Model: Anthropic / claude-opus-5-6
