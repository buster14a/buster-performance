`buster-ld`, head `823e8dc95` over its base `afae25a2c` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --linker`, `90cbba44b5c58bf4`). A round has both builds twice, a link's at four places of their code, a relink's as four daemons that start with the round. Its ratio is that of the geometric means. Each cell is the mean of the rounds without their lowest and highest fifth, with the 95% interval of a single look: the rounds', the blocks' and the holds' together.

**Default lanes**

| Input | main, ms | head, ms | head / main | main again / main | head again / head | head / main in each hold | Rounds | Output |
| --- | ---: | ---: | ---: | ---: | ---: | --- | ---: | --- |
| hello, PIE | 0.941 | 0.944 | 1.002 [0.998, 1.006] | 1.000 [0.995, 1.005] | 0.998 [0.991, 1.005] | 1.009 0.999 0.998 1.006 1.004 1.006 0.997 0.997 | 1962 | other bytes, runs the same |
| hello, static | 2.042 | 2.039 | 0.999 [0.993, 1.005] | 1.000 [0.994, 1.006] | 1.000 [0.986, 1.015] | 0.996 1.000 1.004 0.996 | 802 | other bytes, runs the same |
| SQLite `-O2` | 1.861 | 1.862 | 1.001 [0.995, 1.006] | 1.000 [0.989, 1.011] | 1.000 [0.995, 1.006] | 1.005 0.997 1.002 0.999 | 828 | other bytes, runs the same |
| SQLite `-O2 -g` | 1.988 | 1.988 | 1.000 [0.993, 1.008] | 0.996 [0.991, 1.002] | 1.004 [0.996, 1.013] | 1.002 1.003 0.994 1.003 | 2441 | other bytes, runs the same |
| RAD Debugger `-O0 -g` | 2.625 | 2.624 | 0.998 [0.993, 1.004] | 1.001 [0.988, 1.014] | 1.000 [0.992, 1.007] | 1.001 1.001 0.997 0.994 | 731 | other bytes |
| 512 C objects `-O2` | 18.163 | 18.274 | 1.006 [1.001, 1.010] | 0.998 [0.993, 1.004] | 1.001 [0.996, 1.007] | 0.998 1.012 1.002 1.002 1.003 1.010 1.008 1.011 | 1097 | other bytes, runs the same, *undecided* |
| 512 C objects `-O2 -g` | 27.266 | 27.439 | 1.007 [1.003, 1.012] | 1.003 [0.999, 1.007] | 1.000 [0.996, 1.004] | 1.002 1.019 1.004 1.001 1.012 1.006 1.007 1.008 | 819 | other bytes, runs the same, *undecided* |
| buster's 45 objects, static `-g` | 25.960 | 26.068 | 1.004 [0.999, 1.009] | 0.997 [0.987, 1.007] | 0.999 [0.984, 1.014] | 1.000 1.003 1.007 1.005 | 423 | other bytes, runs the same |
| 128 C++ objects `-O2` | 10.552 | 10.619 | 1.007 [1.002, 1.012] | 1.003 [0.998, 1.007] | 1.001 [0.996, 1.005] | 1.021 1.005 1.003 1.005 1.011 1.005 1.003 1.004 | 1533 | other bytes, runs the same, *undecided* |
| 128 C++ objects `-O2 -g` | 54.019 | 54.197 | 1.003 [1.000, 1.006] | 0.999 [0.996, 1.003] | 0.999 [0.990, 1.008] | 1.002 1.001 1.004 1.005 | 232 | other bytes, runs the same |
| Geometric mean | | | 1.003 | 1.000 | 1.000 | | | |

**One lane on CPU 2**

| Input | main, ms | head, ms | head / main | main again / main | head again / head | head / main in each hold | Rounds | Output |
| --- | ---: | ---: | ---: | ---: | ---: | --- | ---: | --- |
| hello, PIE | 0.482 | 0.484 | 1.003 [0.997, 1.008] | 1.000 [0.992, 1.007] | 0.997 [0.992, 1.003] | 1.012 0.998 1.003 1.001 0.996 1.009 0.995 1.008 | 2144 | other bytes, runs the same |
| hello, static | 1.565 | 1.574 | 1.004 [0.999, 1.010] | 1.000 [0.995, 1.006] | 0.999 [0.993, 1.004] | 1.005 1.001 1.003 1.009 | 868 | other bytes, runs the same |
| SQLite `-O2` | 1.173 | 1.172 | 1.001 [0.993, 1.008] | 0.999 [0.991, 1.006] | 1.001 [0.995, 1.009] | 0.994 1.000 1.004 1.005 | 932 | other bytes, runs the same |
| SQLite `-O2 -g` | 1.878 | 1.884 | 1.004 [0.999, 1.009] | 0.999 [0.991, 1.007] | 0.999 [0.994, 1.005] | 1.007 1.004 1.005 0.999 | 822 | other bytes, runs the same |
| RAD Debugger `-O0 -g` | 2.922 | 2.923 | 1.000 [0.998, 1.002] | 1.001 [0.996, 1.007] | 0.999 [0.994, 1.003] | 1.000 1.000 1.002 0.998 | 700 | other bytes |
| 512 C objects `-O2` | 45.790 | 45.736 | 0.998 [0.996, 1.000] | 0.999 [0.995, 1.001] | 0.999 [0.996, 1.001] | 1.000 0.998 0.997 0.998 | 85 | other bytes, runs the same |
| 512 C objects `-O2 -g` | 70.401 | 70.232 | 0.998 [0.995, 1.000] | 0.999 [0.998, 1.001] | 1.000 [0.997, 1.003] | 0.998 0.998 0.996 0.998 | 56 | other bytes, runs the same |
| buster's 45 objects, static `-g` | 58.469 | 58.501 | 1.000 [0.998, 1.002] | 1.000 [0.998, 1.002] | 1.001 [0.997, 1.004] | 1.001 1.002 1.000 0.999 | 68 | other bytes, runs the same |
| 128 C++ objects `-O2` | 29.546 | 29.556 | 1.000 [0.999, 1.001] | 1.000 [0.999, 1.001] | 1.000 [0.998, 1.001] | 1.001 0.999 1.000 1.000 | 124 | other bytes, runs the same |
| 128 C++ objects `-O2 -g` | 165.016 | 164.671 | 0.998 [0.995, 1.001] | 1.003 [0.998, 1.007] | 1.000 [0.994, 1.005] | 0.999 1.001 0.996 0.996 | 40 | other bytes, runs the same |
| Geometric mean | | | 1.001 | 1.000 | 0.999 | | | |

**Relinks through the daemon** after an edit of one object, on the default lanes

| Edit | Input | main, ms | head, ms | head / main | main again / main | head again / head | head / main in each hold | Rounds | Path |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- | ---: | --- |
| a function's byte | synth_o | 0.181 | 0.182 | 1.003 [0.998, 1.009] | 1.000 [0.994, 1.007] | 1.006 [1.000, 1.013] | 0.994 1.013 1.003 1.007 0.996 1.001 1.002 1.011 | 832 | patched |
| a function's byte | buster_self | 0.134 | 0.134 | 0.999 [0.993, 1.004] | 0.998 [0.986, 1.010] | 0.997 [0.987, 1.006] | 0.999 1.001 1.001 0.996 | 664 | patched |
| a function's byte | synthcpp_g | 0.336 | 0.337 | 1.004 [0.998, 1.009] | 0.995 [0.987, 1.004] | 0.998 [0.981, 1.017] | 1.001 1.003 1.006 1.003 | 400 | patched |
| an unwind record | synth_o | 0.296 | 0.295 | 0.998 [0.993, 1.003] | 0.998 [0.991, 1.006] | 0.998 [0.981, 1.015] | 0.996 1.000 0.997 0.998 | 416 | patched |
| an unwind record | buster_self | 0.157 | 0.157 | 1.001 [0.996, 1.005] | 1.002 [0.997, 1.006] | 1.001 [0.995, 1.007] | 1.000 1.009 1.006 0.994 1.003 0.994 1.000 1.001 | 1344 | patched |
| a letter of a string of its own | synth_o | 0.288 | 0.289 | 1.002 [0.994, 1.009] | 1.001 [0.994, 1.006] | 0.999 [0.989, 1.010] | 0.998 1.007 0.997 1.004 | 1224 | patched |
| a letter of a string of its own | buster_self | 0.258 | 0.259 | 1.002 [0.996, 1.008] | 1.005 [0.999, 1.011] | 0.999 [0.994, 1.004] | 0.999 1.003 0.992 1.015 0.997 1.005 0.996 1.008 | 1320 | patched |
| a letter of a string of its own | synthcpp_g | 0.334 | 0.333 | 0.995 [0.983, 1.007] | 1.000 [0.992, 1.008] | 0.997 [0.986, 1.008] | 1.007 0.990 0.992 0.991 | 400 | patched |
| a letter of a string that another object has | synth_o | 21.339 | 21.424 | 1.003 [0.998, 1.007] | 0.999 [0.987, 1.010] | 0.999 [0.993, 1.005] | 1.004 1.005 1.004 1.000 | 352 | linked in full |
| a letter of a string that another object has | buster_self | 29.147 | 29.116 | 0.998 [0.993, 1.003] | 1.004 [0.998, 1.011] | 0.997 [0.993, 1.001] | 1.002 0.999 0.995 0.996 | 80 | linked in full |
| a letter of a string that another object has | synthcpp_g | 52.242 | 52.280 | 1.002 [0.998, 1.006] | 0.998 [0.993, 1.003] | 0.999 [0.993, 1.005] | 1.001 1.003 1.000 1.005 | 48 | linked in full |
| a byte of a constant | buster_self | 28.995 | 29.020 | 1.000 [0.996, 1.004] | 1.002 [0.998, 1.006] | 0.996 [0.989, 1.003] | 1.000 1.002 0.998 1.000 | 80 | linked in full |
| a string that grows, `--incremental` | synth_o | 21.724 | 21.744 | 1.002 [0.998, 1.006] | 1.001 [0.987, 1.016] | 1.000 [0.995, 1.007] | 1.003 1.002 1.005 1.000 | 348 | linked in full |
| a string that grows, `--incremental` | buster_self | 29.625 | 29.648 | 1.000 [0.995, 1.004] | 1.002 [0.996, 1.008] | 1.000 [0.992, 1.007] | 1.000 1.004 0.998 0.999 | 80 | linked in full |
| a string that grows, `--incremental` | synthcpp_g | 52.983 | 53.011 | 1.000 [0.996, 1.005] | 1.001 [0.995, 1.008] | 0.998 [0.993, 1.003] | 1.000 1.001 0.999 1.001 | 48 | linked in full |

**Whole links: not within 1%.** Of 20 rows 0 are over it, 3 undecided after 8 holds and 0 at fault. Undecided: synth_o-default, synth_g-default, synthcpp_o-default.
**Relinks:** within 1%, all 15 rows.
evidence result speed buster-ld hello_pie-default within 1.0021 0.9981 1.0061
evidence result speed buster-ld hello_pie-one within 1.0028 0.9974 1.0081
evidence result speed buster-ld hello_static-default within 0.9988 0.9928 1.0051
evidence result speed buster-ld hello_static-one within 1.0044 0.9988 1.0100
evidence result speed buster-ld sqlite_o-default within 1.0005 0.9948 1.0064
evidence result speed buster-ld sqlite_o-one within 1.0010 0.9933 1.0083
evidence result speed buster-ld sqlite_g-default within 1.0004 0.9932 1.0076
evidence result speed buster-ld sqlite_g-one within 1.0038 0.9985 1.0089
evidence result speed buster-ld raddbg-default within 0.9985 0.9929 1.0041
evidence result speed buster-ld raddbg-one within 1.0000 0.9976 1.0025
evidence result speed buster-ld synth_o-default undecided 1.0057 1.0012 1.0101
evidence result speed buster-ld synth_o-one within 0.9984 0.9963 1.0002
evidence result speed buster-ld synth_g-default undecided 1.0074 1.0027 1.0123
evidence result speed buster-ld synth_g-one within 0.9976 0.9953 0.9997
evidence result speed buster-ld buster_self-default within 1.0042 0.9990 1.0090
evidence result speed buster-ld buster_self-one within 1.0003 0.9984 1.0023
evidence result speed buster-ld synthcpp_o-default undecided 1.0069 1.0021 1.0123
evidence result speed buster-ld synthcpp_o-one within 1.0001 0.9987 1.0014
evidence result speed buster-ld synthcpp_g-default within 1.0031 1.0005 1.0058
evidence result speed buster-ld synthcpp_g-one within 0.9983 0.9946 1.0015
evidence result speed buster-ld text-synth_o within 1.0034 0.9979 1.0090
evidence result speed buster-ld text-buster_self within 0.9993 0.9928 1.0036
evidence result speed buster-ld text-synthcpp_g within 1.0035 0.9981 1.0090
evidence result speed buster-ld fde-synth_o within 0.9979 0.9927 1.0034
evidence result speed buster-ld fde-buster_self within 1.0009 0.9964 1.0051
evidence result speed buster-ld letter-synth_o within 1.0016 0.9943 1.0089
evidence result speed buster-ld letter-buster_self within 1.0018 0.9956 1.0081
evidence result speed buster-ld letter-synthcpp_g within 0.9950 0.9826 1.0073
evidence result speed buster-ld shared-synth_o within 1.0032 0.9975 1.0068
evidence result speed buster-ld shared-buster_self within 0.9980 0.9929 1.0032
evidence result speed buster-ld shared-synthcpp_g within 1.0020 0.9981 1.0060
evidence result speed buster-ld constant-buster_self within 0.9998 0.9957 1.0042
evidence result speed buster-ld grown-synth_o within 1.0024 0.9976 1.0059
evidence result speed buster-ld grown-buster_self within 1.0002 0.9949 1.0040
evidence result speed buster-ld grown-synthcpp_g within 1.0005 0.9959 1.0051
evidence input links 3961b433fb9872aa

Compared: base `afae25a2cfdcaa8aee6354ef988c7c01085ee021` with the tree `eb5b8a3b545f670b59199ae527c2a2f4c2eac2d0`, head `823e8dc956dabcde74bd6f331403d22768f0d109` with the tree `709615e0857718a48ea54bf9c1e4577b77bc794b`. The manifest `90cbba44b5c58bf4` has the hashes of what was compared.
evidence base afae25a2cfdcaa8aee6354ef988c7c01085ee021 eb5b8a3b545f670b59199ae527c2a2f4c2eac2d0
evidence head 823e8dc956dabcde74bd6f331403d22768f0d109 709615e0857718a48ea54bf9c1e4577b77bc794b
evidence program base buster-ld+0 305e7639ab7236c4
evidence program base buster-ld+1 f800cb9fb6295594
evidence program base buster-ld+2 493843c680ee2c6b
evidence program base buster-ld+3 386961a31ddeef90
evidence program head buster-ld+0 e6dcd9f7bb87f862
evidence program head buster-ld+1 685e95362340008b
evidence program head buster-ld+2 d2a06b21fbd80e51
evidence program head buster-ld+3 32224e28d5f19b5c
evidence end
