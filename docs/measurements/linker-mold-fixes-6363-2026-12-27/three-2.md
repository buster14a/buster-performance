`buster-ld`, head `0ce2c1e0e` over its base `703deb72c` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --linker`, `acd30d6887793d39`). A round has both builds twice, a link's at four places of their code, a relink's as four daemons that start with the round. Its ratio is that of the geometric means. Each cell is the mean of the rounds without their lowest and highest fifth, with the 95% interval of a single look: the rounds', the blocks' and the holds' together.

**Default lanes**

| Input | main, ms | head, ms | head / main | main again / main | head again / head | head / main in each hold | Rounds | Output |
| --- | ---: | ---: | ---: | ---: | ---: | --- | ---: | --- |
| hello, PIE | 0.937 | 0.940 | 1.002 [0.997, 1.008] | 1.001 [0.996, 1.006] | 1.002 [0.997, 1.007] | 1.009 1.005 1.000 1.004 1.003 1.012 0.993 0.995 | 1970 | other bytes, runs the same |
| hello, static | 2.104 | 2.109 | 1.004 [1.000, 1.007] | 0.995 [0.990, 1.001] | 1.001 [0.996, 1.005] | 1.002 1.007 0.996 1.006 0.999 1.005 1.005 1.009 | 1592 | other bytes, runs the same |
| SQLite `-O2` | 1.832 | 1.829 | 0.999 [0.991, 1.009] | 0.997 [0.991, 1.004] | 1.001 [0.994, 1.008] | 1.000 0.993 1.007 1.001 | 836 | other bytes, runs the same |
| SQLite `-O2 -g` | 1.972 | 1.976 | 1.001 [0.996, 1.007] | 1.000 [0.995, 1.005] | 0.999 [0.995, 1.005] | 1.006 0.999 0.999 1.002 | 2451 | other bytes, runs the same |
| RAD Debugger `-O0 -g` | 2.615 | 2.614 | 1.001 [0.993, 1.008] | 1.000 [0.990, 1.011] | 1.002 [0.990, 1.014] | 1.004 0.997 1.005 0.996 | 734 | other bytes |
| 512 C objects `-O2` | 17.880 | 17.940 | 1.003 [0.999, 1.008] | 0.998 [0.991, 1.005] | 1.001 [0.994, 1.008] | 1.003 1.001 1.006 1.004 | 556 | other bytes, runs the same |
| 512 C objects `-O2 -g` | 27.152 | 27.290 | 1.005 [1.002, 1.009] | 0.996 [0.991, 1.001] | 0.999 [0.994, 1.004] | 1.002 1.006 1.006 1.008 | 411 | other bytes, runs the same |
| buster's 45 objects, static `-g` | 25.938 | 26.105 | 1.005 [1.000, 1.011] | 1.001 [0.994, 1.006] | 1.000 [0.997, 1.004] | 1.001 1.008 1.005 1.009 1.016 0.996 1.001 1.011 | 850 | other bytes, runs the same, *undecided* |
| 128 C++ objects `-O2` | 10.472 | 10.538 | 1.006 [1.003, 1.010] | 1.003 [0.998, 1.007] | 1.000 [0.994, 1.005] | 1.011 1.008 1.004 1.003 1.015 1.003 1.002 1.006 | 1545 | other bytes, runs the same, *undecided* |
| 128 C++ objects `-O2 -g` | 53.885 | 54.034 | 1.003 [0.999, 1.008] | 0.999 [0.996, 1.003] | 1.003 [0.998, 1.007] | 1.000 1.002 1.006 1.005 | 233 | other bytes, runs the same |
| Geometric mean | | | 1.003 | 0.999 | 1.001 | | | |

**One lane on CPU 2**

| Input | main, ms | head, ms | head / main | main again / main | head again / head | head / main in each hold | Rounds | Output |
| --- | ---: | ---: | ---: | ---: | ---: | --- | ---: | --- |
| hello, PIE | 0.479 | 0.481 | 1.005 [1.000, 1.009] | 0.994 [0.988, 1.000] | 1.003 [0.997, 1.009] | 1.005 1.003 0.996 1.010 1.002 1.012 1.009 1.000 | 2146 | other bytes, runs the same |
| hello, static | 1.638 | 1.643 | 1.004 [1.000, 1.006] | 1.001 [0.997, 1.004] | 1.001 [0.989, 1.013] | 1.005 1.001 1.004 1.003 | 857 | other bytes, runs the same |
| SQLite `-O2` | 1.173 | 1.171 | 0.999 [0.990, 1.008] | 0.996 [0.987, 1.004] | 1.006 [0.998, 1.012] | 0.994 0.999 0.996 1.006 | 932 | other bytes, runs the same |
| SQLite `-O2 -g` | 1.850 | 1.850 | 1.000 [0.996, 1.004] | 1.001 [0.996, 1.007] | 0.999 [0.991, 1.008] | 1.003 0.999 0.999 0.999 | 827 | other bytes, runs the same |
| RAD Debugger `-O0 -g` | 2.962 | 2.962 | 0.999 [0.997, 1.001] | 0.999 [0.991, 1.006] | 0.999 [0.991, 1.007] | 0.999 0.999 1.001 0.998 | 696 | other bytes |
| 512 C objects `-O2` | 45.815 | 45.782 | 1.000 [0.995, 1.004] | 1.001 [0.997, 1.005] | 1.000 [0.997, 1.003] | 1.001 1.002 0.997 0.998 | 85 | other bytes, runs the same |
| 512 C objects `-O2 -g` | 69.950 | 69.909 | 1.000 [0.998, 1.003] | 1.000 [0.996, 1.003] | 0.997 [0.993, 1.002] | 0.999 1.002 0.999 1.001 | 57 | other bytes, runs the same |
| buster's 45 objects, static `-g` | 57.367 | 57.313 | 0.999 [0.998, 1.001] | 1.000 [0.997, 1.003] | 1.001 [0.998, 1.004] | 1.000 1.000 0.998 1.000 | 69 | other bytes, runs the same |
| 128 C++ objects `-O2` | 29.182 | 29.179 | 1.000 [0.999, 1.002] | 0.999 [0.998, 1.001] | 0.999 [0.998, 1.000] | 1.001 1.000 1.001 0.999 | 127 | other bytes, runs the same |
| 128 C++ objects `-O2 -g` | 147.284 | 147.126 | 0.999 [0.995, 1.003] | 1.002 [0.993, 1.011] | 1.002 [0.996, 1.009] | 0.997 1.002 1.000 0.997 | 40 | other bytes, runs the same |
| Geometric mean | | | 1.000 | 0.999 | 1.001 | | | |

**Relinks through the daemon** after an edit of one object, on the default lanes

| Edit | Input | main, ms | head, ms | head / main | main again / main | head again / head | head / main in each hold | Rounds | Path |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- | ---: | --- |
| a function's byte | synth_o | 0.181 | 0.180 | 1.000 [0.993, 1.008] | 1.002 [0.990, 1.015] | 1.001 [0.990, 1.011] | 1.004 0.995 1.004 0.997 | 416 | patched |
| a function's byte | buster_self | 0.134 | 0.134 | 1.002 [0.999, 1.007] | 0.998 [0.994, 1.005] | 1.002 [0.997, 1.007] | 1.008 0.995 0.999 1.004 1.005 1.006 0.999 1.001 | 1368 | patched |
| a function's byte | synthcpp_g | 0.337 | 0.337 | 1.000 [0.995, 1.004] | 1.006 [1.000, 1.012] | 1.006 [0.999, 1.012] | 1.011 0.994 0.999 0.997 1.001 0.995 0.997 1.003 | 796 | patched |
| an unwind record | synth_o | 0.296 | 0.295 | 1.000 [0.994, 1.007] | 1.001 [0.988, 1.016] | 1.006 [0.999, 1.014] | 0.997 1.001 1.002 1.000 | 416 | patched |
| an unwind record | buster_self | 0.157 | 0.157 | 1.001 [0.997, 1.006] | 0.995 [0.991, 1.000] | 0.998 [0.994, 1.002] | 1.003 1.009 0.992 1.002 1.006 0.999 0.995 1.003 | 1372 | patched |
| a letter of a string of its own | synth_o | 0.288 | 0.289 | 1.003 [0.997, 1.008] | 0.997 [0.986, 1.008] | 0.999 [0.993, 1.005] | 1.000 1.000 1.007 1.004 | 1224 | patched |
| a letter of a string of its own | buster_self | 0.260 | 0.260 | 1.001 [0.994, 1.006] | 1.002 [0.986, 1.019] | 0.997 [0.983, 1.012] | 1.003 1.002 0.997 1.000 | 680 | patched |
| a letter of a string of its own | synthcpp_g | 0.330 | 0.330 | 0.999 [0.992, 1.006] | 1.006 [0.995, 1.017] | 0.998 [0.991, 1.006] | 1.000 1.001 1.003 0.993 | 400 | patched |
| a letter of a string that another object has | synth_o | 21.339 | 21.343 | 1.000 [0.993, 1.007] | 1.000 [0.995, 1.005] | 1.000 [0.992, 1.008] | 1.007 0.998 0.998 0.998 | 352 | linked in full |
| a letter of a string that another object has | buster_self | 28.955 | 28.985 | 1.001 [0.998, 1.005] | 0.996 [0.989, 1.004] | 0.996 [0.990, 1.004] | 0.999 1.003 1.003 1.001 | 80 | linked in full |
| a letter of a string that another object has | synthcpp_g | 52.236 | 52.281 | 1.001 [0.997, 1.005] | 1.000 [0.996, 1.005] | 1.002 [0.997, 1.007] | 1.001 0.998 1.001 1.004 | 48 | linked in full |
| a byte of a constant | buster_self | 28.968 | 29.033 | 1.001 [0.992, 1.009] | 0.999 [0.994, 1.005] | 1.001 [0.994, 1.010] | 0.992 1.004 1.002 1.004 | 80 | linked in full |
| a string that grows, `--incremental` | synth_o | 21.661 | 21.714 | 1.003 [0.999, 1.007] | 0.999 [0.994, 1.005] | 1.001 [0.989, 1.014] | 1.003 1.002 1.001 1.005 | 352 | linked in full |
| a string that grows, `--incremental` | buster_self | 29.822 | 29.847 | 1.000 [0.997, 1.006] | 0.999 [0.994, 1.003] | 0.998 [0.990, 1.006] | 1.002 0.998 1.000 1.001 | 80 | linked in full |
| a string that grows, `--incremental` | synthcpp_g | 52.827 | 52.914 | 1.000 [0.996, 1.005] | 0.998 [0.993, 1.003] | 0.999 [0.995, 1.003] | 0.998 1.000 0.998 1.003 | 48 | linked in full |

**Whole links: not within 1%.** Of 20 rows 0 are over it, 2 undecided after 8 holds and 0 at fault. Undecided: buster_self-default, synthcpp_o-default.
**Relinks:** within 1%, all 15 rows.
evidence result speed buster-ld hello_pie-default within 1.0025 0.9970 1.0080
evidence result speed buster-ld hello_pie-one within 1.0047 1.0001 1.0094
evidence result speed buster-ld hello_static-default within 1.0037 0.9999 1.0073
evidence result speed buster-ld hello_static-one within 1.0035 0.9998 1.0062
evidence result speed buster-ld sqlite_o-default within 0.9994 0.9911 1.0093
evidence result speed buster-ld sqlite_o-one within 0.9988 0.9902 1.0075
evidence result speed buster-ld sqlite_g-default within 1.0014 0.9959 1.0070
evidence result speed buster-ld sqlite_g-one within 0.9997 0.9959 1.0042
evidence result speed buster-ld raddbg-default within 1.0006 0.9929 1.0080
evidence result speed buster-ld raddbg-one within 0.9994 0.9972 1.0013
evidence result speed buster-ld synth_o-default within 1.0033 0.9989 1.0078
evidence result speed buster-ld synth_o-one within 0.9996 0.9955 1.0036
evidence result speed buster-ld synth_g-default within 1.0055 1.0016 1.0095
evidence result speed buster-ld synth_g-one within 1.0002 0.9978 1.0027
evidence result speed buster-ld buster_self-default undecided 1.0055 1.0002 1.0111
evidence result speed buster-ld buster_self-one within 0.9994 0.9976 1.0011
evidence result speed buster-ld synthcpp_o-default undecided 1.0064 1.0027 1.0104
evidence result speed buster-ld synthcpp_o-one within 1.0000 0.9986 1.0016
evidence result speed buster-ld synthcpp_g-default within 1.0032 0.9990 1.0076
evidence result speed buster-ld synthcpp_g-one within 0.9990 0.9950 1.0031
evidence result speed buster-ld text-synth_o within 1.0004 0.9927 1.0083
evidence result speed buster-ld text-buster_self within 1.0025 0.9987 1.0066
evidence result speed buster-ld text-synthcpp_g within 0.9995 0.9950 1.0043
evidence result speed buster-ld fde-synth_o within 0.9998 0.9945 1.0070
evidence result speed buster-ld fde-buster_self within 1.0013 0.9966 1.0059
evidence result speed buster-ld letter-synth_o within 1.0026 0.9972 1.0083
evidence result speed buster-ld letter-buster_self within 1.0006 0.9940 1.0059
evidence result speed buster-ld letter-synthcpp_g within 0.9993 0.9923 1.0060
evidence result speed buster-ld shared-synth_o within 1.0004 0.9932 1.0070
evidence result speed buster-ld shared-buster_self within 1.0009 0.9982 1.0050
evidence result speed buster-ld shared-synthcpp_g within 1.0007 0.9968 1.0049
evidence result speed buster-ld constant-buster_self within 1.0009 0.9916 1.0095
evidence result speed buster-ld grown-synth_o within 1.0026 0.9986 1.0065
evidence result speed buster-ld grown-buster_self within 1.0005 0.9969 1.0057
evidence result speed buster-ld grown-synthcpp_g within 1.0003 0.9958 1.0048
evidence input links 3961b433fb9872aa

Compared: base `703deb72c2ab403a902c382efd7ca4311764371c` with the tree `b98d102ad1cef04d5934240ad3f4c5b8fb0e51da`, head `0ce2c1e0e2f7a44e186b9f1e302504e38c107771` with the tree `a9f4847c8cb0356bf3fbbd7a37c342406c42439b`. The manifest `acd30d6887793d39` has the hashes of what was compared.
evidence base 703deb72c2ab403a902c382efd7ca4311764371c b98d102ad1cef04d5934240ad3f4c5b8fb0e51da
evidence head 0ce2c1e0e2f7a44e186b9f1e302504e38c107771 a9f4847c8cb0356bf3fbbd7a37c342406c42439b
evidence program base buster-ld+0 305e7639ab7236c4
evidence program base buster-ld+1 f800cb9fb6295594
evidence program base buster-ld+2 493843c680ee2c6b
evidence program base buster-ld+3 386961a31ddeef90
evidence program head buster-ld+0 b65e41fff5d109de
evidence program head buster-ld+1 371833af37c9b9a1
evidence program head buster-ld+2 64c7f4d86ad189f4
evidence program head buster-ld+3 b2550f47438631e3
evidence end
