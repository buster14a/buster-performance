# The last serial walks of the linker's regression since #4871 (buster#5991, PR buster#6022)

2026-12-22, Ryzen 7 9700X, every run under `exclusive.sh`. The inputs and the harness (`linkbench`) are those of
[linker-matrix-5842-2026-12-22](../linker-matrix-5842-2026-12-22/README.md). Every timed link exited 0.

- PR: `578bdce99`. Main: `c574726fc`, which that head has merged (with #5906). #4871's build: `87f541638`.
- Both builds of the comparison are linked at four 16-byte offsets, with `objcopy --set-section-alignment .text=16` on the
  linker's object and the pads in `scripts/p*.s`. #4871's build has one placement.
- A round runs every configuration once in a shuffled order; its ratio is the geometric mean over the offsets. The
  interval is a bootstrap's 95% over the rounds' median. 43 to 533 rounds an input (`results/gate/*.h6.tsv`).

## Against main

| Input | Lanes | This PR / main, mean of four offsets | Each offset | #4871 / main |
| --- | --- | ---: | --- | ---: |
| hello_pie | 1t | 1.010 [1.001, 1.019] | 1.015 1.008 1.001 1.001 | 0.902 |
| hello_pie | mt | 0.999 [0.984, 1.012] | 1.001 1.014 0.985 0.996 | 0.927 |
| hello_static | 1t | 0.948 [0.945, 0.956] | 0.946 0.949 0.951 0.957 | 0.859 |
| hello_static | mt | 0.958 [0.952, 0.966] | 0.950 0.958 0.967 0.960 | 0.872 |
| sqlite_o | 1t | 0.990 [0.976, 0.997] | 0.996 0.994 0.984 0.995 | 0.940 |
| sqlite_o | mt | 0.995 [0.983, 1.004] | 0.986 1.005 0.983 1.007 | 0.962 |
| sqlite_g | 1t | 0.997 [0.992, 1.001] | 0.999 0.995 0.996 0.995 | 0.949 |
| sqlite_g | mt | 0.995 [0.988, 1.001] | 0.995 0.989 0.990 0.991 | 0.935 |
| raddbg | 1t | 0.991 [0.987, 0.995] | 0.993 0.998 0.983 0.993 | 0.869 |
| raddbg | mt | 0.993 [0.982, 0.998] | 0.998 0.983 0.999 0.995 | 0.856 |
| buster_self | 1t | 0.955 [0.953, 0.957] | 0.989 0.971 0.941 0.922 | 0.939 |
| buster_self | mt | 0.898 [0.889, 0.909] | 0.906 0.903 0.887 0.884 | 0.821 |
| synth_o | 1t | 0.980 [0.978, 0.982] | 0.989 0.980 0.976 0.976 | 0.961 |
| synth_o | mt | 0.950 [0.942, 0.960] | 0.958 0.956 0.951 0.936 | 0.916 |
| synth_g | 1t | 0.995 [0.994, 0.997] | 1.006 0.988 0.993 0.993 | 0.988 |
| synth_g | mt | 0.970 [0.962, 0.979] | 0.973 0.968 0.974 0.968 | 0.942 |
| synthcpp_o | 1t | 0.992 [0.991, 0.994] | 0.993 0.992 0.988 0.993 | 0.954 |
| synthcpp_o | mt | 0.996 [0.981, 1.006] | 0.980 0.978 1.000 0.975 | 0.915 |
| synthcpp_g | 1t | 1.002 [1.000, 1.003] | 1.043 1.011 1.002 0.956 | 1.027 |
| synthcpp_g | mt | 1.000 [0.996, 1.007] | 1.013 0.994 1.009 0.982 | 0.968 |

`hello_pie` on one lane passed +1% by its upper bound there, so it ran again with one lane setting a hold
(`*.h7`, `*.h8`, `*.h9`): 0.999 [0.995, 1.003] on one lane over 2,048 rounds in two holds, 0.999 [0.993, 1.005] on
default lanes over 1,024. `scripts/hp.py` prints them.

## Against #4871's build

Geometric means over the ten inputs (`scripts/gap.py`): main takes 1.099 of its time on default lanes and 1.067 on one;
the PR 1.069 and 1.050.

## Steps

Medians of `--time`, ms: #4871's build, main, the PR (`results/phases8`, `scripts/steps.py`; one placement each).

| Step | 512 C objects, default lanes | buster, default lanes | buster, one lane | hello static, one lane | RAD Debugger, one lane |
| --- | ---: | ---: | ---: | ---: | ---: |
| `write.count` | 0.51, 0.90, 0.65 | 0.50, 1.30, 1.25 | 1.24, 2.04, 2.03 | 0.04, 0.13, 0.12 | 0.10, 0.14, 0.13 |
| `write.layout` | 0.03, 0.24, 0.04 | 0.05, 0.27, 0.05 | 0.08, 0.32, 0.08 | 0.01, 0.02, 0.01 | 0.01, 0.03, 0.02 |
| `convert.names` | 0.68, 1.04, 0.84 | 0.02, 0.30, 0.02 | 0.04, 0.65, 0.05 | 0.02, 0.09, 0.02 | 0.01, 0.03, 0.01 |
| `convert.relocations` | 1.81, 1.96, 1.79 | 1.76, 1.92, 1.74 | 5.54, 5.85, 5.46 | 0.11, 0.11, 0.11 | 0.18, 0.17, 0.17 |
| `resolve.load` | 0.01, 0.02, 0.02 | 0.06, 0.06, 0.07 | 0.02, 0.02, 0.02 | 0.01, 0.01, 0.01 | 0.00, 0.27, 0.28 |
| `convert.sections` | 0.74, 0.74, 0.75 | 2.10, 2.11, 2.17 | 2.69, 3.28, 2.88 | 0.09, 0.12, 0.12 | 0.07, 0.08, 0.07 |
| `write.lanes+symbols` | 0.39, 0.39, 0.37 | 0.27, 2.59, 0.65 | 0.99, 2.71, 1.26 | 0.01, 0.02, 0.01 | 0.02, 0.03, 0.03 |

Built in a cloud container with clang 23.1.8 for `znver5`; SHA-256s in `results/binaries.sha256` (`base1` is main, `head6`
the PR, at their own placement).

---
Agent session: [private session](https://claude.ai/code/session_01TiDLnvoWbXHPfhHiGrrCn4)
Model: Anthropic / claude-opus-5-6
