`buster-ld`, head `dee482872` over its base `c4efe2b57` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --linker`, `04fd01dcc067d244`). A round has both builds twice, a link's at four places of their code, a relink's as four daemons that start with the round. Its ratio is that of the geometric means. Each cell is the mean of the rounds without their lowest and highest fifth, with the 95% interval of a single look: the rounds', the blocks' and the holds' together. A row's limit is 1%, and 2% for each of the 18 noisy ones, whose mean has 1%.

**Default lanes**

| Input | main, ms | head, ms | head / main | main again / main | head again / head | head / main in each hold | Rounds | Limit | Output |
| --- | ---: | ---: | ---: | ---: | ---: | --- | ---: | ---: | --- |
| hello, PIE | 0.629 | 0.628 | 0.998 [0.990, 1.007] | 1.000 [0.991, 1.008] | 1.002 [0.992, 1.012] | 0.994 0.994 0.995 1.006 1.002 | 2220 | 1% | the same |
| hello, static | 2.002 | 2.006 | 1.001 [0.993, 1.009] | 1.002 [0.995, 1.008] | 0.998 [0.993, 1.004] | 1.002 0.996 0.998 1.000 1.010 | 746 | 1% | the same |
| SQLite `-O2` | 1.595 | 1.593 | 0.999 [0.992, 1.005] | 1.003 [0.994, 1.009] | 1.000 [0.992, 1.008] | 1.006 0.996 0.995 0.996 1.000 | 933 | 1% | the same |
| SQLite `-O2 -g` | 1.589 | 1.590 | 1.000 [0.996, 1.004] | 1.002 [0.998, 1.006] | 1.000 [0.996, 1.004] | 0.996 1.003 0.999 1.002 1.000 | 919 | 2% | the same |
| RAD Debugger `-O0 -g` | 2.348 | 2.342 | 0.999 [0.993, 1.005] | 1.000 [0.990, 1.009] | 1.001 [0.991, 1.011] | 0.997 0.999 1.004 0.994 1.002 | 628 | 1% | the same |
| 512 C objects `-O2` | 17.717 | 17.861 | 1.009 [0.998, 1.020] | 0.998 [0.984, 1.011] | 1.004 [0.987, 1.020] | 1.006 0.988 1.029 1.002 0.989 1.029 1.007 1.012 1.013 1.023 1.000 0.987 1.017 1.029 | 212 | 2% | the same |
| 512 C objects `-O2 -g` | 26.938 | 27.220 | 1.009 [0.999, 1.019] | 1.002 [0.987, 1.018] | 1.000 [0.980, 1.022] | 1.013 1.007 1.009 1.009 1.024 1.012 0.998 1.004 | 80 | 2% | the same |
| buster's 45 objects, static `-g` | 26.525 | 26.473 | 0.997 [0.978, 1.017] | 0.992 [0.969, 1.016] | 0.994 [0.971, 1.018] | 0.999 0.978 1.007 1.010 0.991 | 50 | 2% | the same |
| 128 C++ objects `-O2` | 10.743 | 10.704 | 0.993 [0.975, 1.012] | 1.005 [0.979, 1.031] | 1.017 [0.970, 1.070] | 1.000 0.989 0.987 1.005 0.981 | 126 | 2% | the same |
| 128 C++ objects `-O2 -g` | 54.457 | 53.785 | 0.989 [0.976, 1.005] | 1.002 [0.983, 1.022] | 0.993 [0.973, 1.014] | 0.990 0.997 0.977 1.002 0.985 | 20 | 2% | the same |
| Geometric mean | | | 0.999 | 1.000 | 1.001 | | | | |

**One lane on CPU 2**

| Input | main, ms | head, ms | head / main | main again / main | head again / head | head / main in each hold | Rounds | Limit | Output |
| --- | ---: | ---: | ---: | ---: | ---: | --- | ---: | ---: | --- |
| hello, PIE | 0.388 | 0.387 | 0.999 [0.997, 1.001] | 1.001 [0.999, 1.004] | 0.999 [0.996, 1.002] | 0.999 0.999 0.999 0.998 0.999 | 3142 | 1% | the same |
| hello, static | 1.392 | 1.392 | 1.000 [0.999, 1.002] | 1.000 [0.997, 1.003] | 1.001 [0.999, 1.002] | 1.001 1.001 0.999 1.000 1.001 | 580 | 1% | the same |
| SQLite `-O2` | 0.995 | 0.995 | 1.000 [0.999, 1.002] | 1.000 [0.998, 1.002] | 1.000 [0.998, 1.002] | 0.999 1.001 0.999 1.000 1.001 | 1337 | 1% | the same |
| SQLite `-O2 -g` | 1.684 | 1.683 | 0.999 [0.997, 1.001] | 0.999 [0.998, 1.001] | 1.000 [0.998, 1.002] | 0.998 0.999 1.000 0.997 1.000 | 739 | 1% | the same |
| RAD Debugger `-O0 -g` | 2.792 | 2.791 | 1.000 [0.999, 1.001] | 1.000 [0.998, 1.003] | 1.001 [0.999, 1.003] | 1.001 1.000 1.001 0.999 0.999 | 379 | 1% | the same |
| 512 C objects `-O2` | 45.852 | 45.923 | 1.001 [0.999, 1.004] | 1.000 [0.992, 1.007] | 1.002 [0.997, 1.006] | 1.002 0.999 1.000 1.004 1.000 | 25 | 1% | the same |
| 512 C objects `-O2 -g` | 70.063 | 70.106 | 1.001 [0.994, 1.008] | 0.999 [0.989, 1.013] | 1.001 [0.990, 1.010] | 1.005 0.999 1.001 0.999 1.007 | 20 | 1% | the same |
| buster's 45 objects, static `-g` | 56.757 | 56.761 | 0.998 [0.990, 1.004] | 0.995 [0.990, 1.004] | 1.000 [0.994, 1.006] | 0.998 1.000 1.001 0.989 0.999 | 20 | 1% | the same |
| 128 C++ objects `-O2` | 28.545 | 28.572 | 1.001 [1.000, 1.002] | 1.001 [0.999, 1.003] | 1.000 [0.999, 1.001] | 1.001 1.001 1.001 1.002 1.001 | 45 | 1% | the same |
| 128 C++ objects `-O2 -g` | 147.453 | 147.571 | 1.001 [0.996, 1.007] | 0.999 [0.994, 1.007] | 0.995 [0.987, 1.002] | 1.008 1.005 0.995 1.007 0.997 0.997 1.000 1.005 | 32 | 1% | the same |
| Geometric mean | | | 1.000 | 0.999 | 1.000 | | | | |

**Relinks through the daemon** after an edit of one object, on the default lanes

| Edit | Input | main, ms | head, ms | head / main | main again / main | head again / head | head / main in each hold | Rounds | Limit | Path |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- | ---: | ---: | --- |
| a function's byte | synth_o | 0.175 | 0.174 | 0.993 [0.973, 1.012] | 0.993 [0.975, 1.013] | 1.004 [0.981, 1.028] | 0.997 0.972 0.991 1.007 0.996 | 100 | 2% | patched |
| a function's byte | buster_self | 0.129 | 0.127 | 0.987 [0.968, 1.009] | 1.001 [0.988, 1.015] | 0.999 [0.970, 1.015] | 0.994 0.977 0.988 1.004 0.972 | 60 | 2% | patched |
| a function's byte | synthcpp_g | 0.342 | 0.339 | 0.992 [0.976, 1.012] | 1.002 [0.976, 1.031] | 1.007 [0.965, 1.036] | 0.998 1.005 0.976 1.002 0.989 | 40 | 2% | patched |
| an unwind record | synth_o | 0.289 | 0.288 | 0.995 [0.987, 1.004] | 1.011 [0.993, 1.032] | 1.004 [0.976, 1.028] | 1.003 0.992 0.994 0.994 0.995 | 100 | 2% | patched |
| an unwind record | buster_self | 0.152 | 0.151 | 0.994 [0.981, 1.009] | 0.994 [0.969, 1.023] | 1.001 [0.986, 1.023] | 0.987 1.003 0.986 0.997 0.987 | 60 | 2% | patched |
| a letter of a string of its own | synth_o | 0.281 | 0.281 | 0.999 [0.990, 1.008] | 0.989 [0.977, 1.007] | 1.010 [0.993, 1.028] | 1.008 0.996 0.998 0.998 0.999 | 100 | 2% | patched |
| a letter of a string of its own | buster_self | 0.249 | 0.247 | 0.993 [0.979, 1.013] | 0.996 [0.974, 1.015] | 1.010 [0.994, 1.033] | 0.994 1.009 0.986 0.985 0.993 | 60 | 2% | patched |
| a letter of a string of its own | synthcpp_g | 0.336 | 0.335 | 0.997 [0.982, 1.017] | 1.011 [0.990, 1.026] | 0.997 [0.981, 1.014] | 0.998 0.976 1.019 1.017 1.015 1.001 0.985 0.979 | 64 | 2% | patched |
| a letter of a string that another object has | synth_o | 21.372 | 21.347 | 1.000 [0.984, 1.018] | 0.989 [0.959, 1.024] | 1.010 [0.987, 1.029] | 0.999 1.004 0.993 1.012 0.993 | 40 | 2% | linked in full |
| a letter of a string that another object has | buster_self | 29.011 | 28.882 | 0.996 [0.989, 1.003] | 1.001 [0.990, 1.011] | 1.003 [0.989, 1.020] | 0.996 0.997 0.997 0.997 0.997 | 40 | 1% | linked in full |
| a letter of a string that another object has | synthcpp_g | 52.856 | 52.635 | 0.995 [0.987, 1.003] | 1.001 [0.991, 1.011] | 0.998 [0.988, 1.008] | 0.997 0.995 0.995 0.997 1.007 0.997 0.993 0.992 | 32 | 2% | linked in full |
| a byte of a constant | buster_self | 28.918 | 28.884 | 1.000 [0.992, 1.006] | 0.998 [0.989, 1.008] | 0.998 [0.987, 1.010] | 0.999 0.998 0.997 1.002 1.003 | 40 | 1% | linked in full |
| a string that grows, `--incremental` | synth_o | 21.548 | 21.705 | 1.008 [0.996, 1.019] | 1.013 [0.980, 1.042] | 1.010 [0.977, 1.044] | 1.008 1.010 0.998 1.015 1.006 | 40 | 2% | linked in full |
| a string that grows, `--incremental` | buster_self | 29.772 | 29.756 | 0.996 [0.988, 1.007] | 1.001 [0.991, 1.009] | 1.003 [0.993, 1.013] | 0.997 0.990 1.001 0.998 0.994 | 40 | 1% | linked in full |
| a string that grows, `--incremental` | synthcpp_g | 53.598 | 53.634 | 1.003 [0.996, 1.008] | 1.004 [0.996, 1.012] | 1.005 [0.994, 1.016] | 0.999 0.992 1.003 1.004 0.999 1.003 1.010 1.003 | 32 | 2% | linked in full |

**Whole links:** all 20 rows are within their limits, 14 within 1% and 6 noisy ones within 2%.
**Relinks:** all 15 rows are within their limits, 3 within 1% and 12 noisy ones within 2%.
**Noisy rows together:** within 1%. The mean of all 18 ratios is 0.9974 [0.9921, 1.0032].
evidence result speed buster-ld hello_pie-default within 0.9983 0.9897 1.0065
evidence result speed buster-ld hello_pie-one within 0.9989 0.9972 1.0009
evidence result speed buster-ld hello_static-default within 1.0013 0.9934 1.0088
evidence result speed buster-ld hello_static-one within 1.0004 0.9993 1.0018
evidence result speed buster-ld sqlite_o-default within 0.9985 0.9922 1.0050
evidence result speed buster-ld sqlite_o-one within 1.0002 0.9987 1.0017
evidence result speed buster-ld sqlite_g-default within 1.0002 0.9961 1.0040
evidence result speed buster-ld sqlite_g-one within 0.9990 0.9970 1.0012
evidence result speed buster-ld raddbg-default within 0.9992 0.9930 1.0051
evidence result speed buster-ld raddbg-one within 0.9999 0.9985 1.0011
evidence result speed buster-ld synth_o-default within 1.0086 0.9984 1.0197
evidence result speed buster-ld synth_o-one within 1.0013 0.9985 1.0037
evidence result speed buster-ld synth_g-default within 1.0087 0.9987 1.0189
evidence result speed buster-ld synth_g-one within 1.0007 0.9945 1.0079
evidence result speed buster-ld buster_self-default within 0.9970 0.9778 1.0166
evidence result speed buster-ld buster_self-one within 0.9980 0.9902 1.0037
evidence result speed buster-ld synthcpp_o-default within 0.9933 0.9753 1.0118
evidence result speed buster-ld synthcpp_o-one within 1.0010 1.0002 1.0022
evidence result speed buster-ld synthcpp_g-default within 0.9888 0.9756 1.0053
evidence result speed buster-ld synthcpp_g-one within 1.0006 0.9960 1.0069
evidence result speed buster-ld text-synth_o within 0.9930 0.9732 1.0116
evidence result speed buster-ld text-buster_self within 0.9874 0.9680 1.0086
evidence result speed buster-ld text-synthcpp_g within 0.9922 0.9762 1.0121
evidence result speed buster-ld fde-synth_o within 0.9953 0.9871 1.0035
evidence result speed buster-ld fde-buster_self within 0.9940 0.9806 1.0091
evidence result speed buster-ld letter-synth_o within 0.9991 0.9900 1.0084
evidence result speed buster-ld letter-buster_self within 0.9931 0.9794 1.0131
evidence result speed buster-ld letter-synthcpp_g within 0.9970 0.9817 1.0165
evidence result speed buster-ld shared-synth_o within 1.0002 0.9838 1.0176
evidence result speed buster-ld shared-buster_self within 0.9961 0.9890 1.0033
evidence result speed buster-ld shared-synthcpp_g within 0.9952 0.9874 1.0030
evidence result speed buster-ld constant-buster_self within 0.9996 0.9918 1.0057
evidence result speed buster-ld grown-synth_o within 1.0076 0.9959 1.0186
evidence result speed buster-ld grown-buster_self within 0.9960 0.9884 1.0072
evidence result speed buster-ld grown-synthcpp_g within 1.0027 0.9961 1.0083
evidence input links 3961b433fb9872aa
evidence result speed buster-ld together within 0.9974 0.9921 1.0032

Compared: base `c4efe2b57cc412670dd6cc8d8637672ab20011b7` with the tree `c3ed491064c9ff060647b62c54ab8aff6124965d`, head `dee482872c01d81659fb095bfc4fd04c77572b74` with the tree `46bf528f4d213de6c91f755fd82810bd33264f82`. The manifest `04fd01dcc067d244` has the hashes of what was compared.
evidence base c4efe2b57cc412670dd6cc8d8637672ab20011b7 c3ed491064c9ff060647b62c54ab8aff6124965d
evidence head dee482872c01d81659fb095bfc4fd04c77572b74 46bf528f4d213de6c91f755fd82810bd33264f82
evidence program base buster-ld+0 c28ceee20f075371
evidence program base buster-ld+1 36e3f79c401f873a
evidence program base buster-ld+2 6b35ff8bbca62980
evidence program base buster-ld+3 d51edd3769ace07c
evidence program head buster-ld+0 2caf4a74c2203340
evidence program head buster-ld+1 3d3a26f3456e9ccd
evidence program head buster-ld+2 e9eb39c6e4d02ccb
evidence program head buster-ld+3 5adf73cdb07e5d82
evidence end
