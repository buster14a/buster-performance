`buster-ld`, head `76da16cf5` over its base `d7d6075c3` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --linker`, `66cc5d58e2d8cf7a`). A round has both builds twice, a link's at four places of their code, a relink's as four daemons that start with the round. Its ratio is that of the geometric means. Each cell is the mean of the rounds without their lowest and highest fifth, with the 95% interval of a single look: the rounds', the blocks' and the holds' together.

**One lane on CPU 2**

| Input | main, ms | head, ms | head / main | main again / main | head again / head | head / main in each hold | Rounds | Output |
| --- | ---: | ---: | ---: | ---: | ---: | --- | ---: | --- |
| hello, static | 1.320 | 1.345 | 1.018 [1.017, 1.020] | 1.000 [0.998, 1.002] | 1.000 [0.999, 1.002] | 1.019 1.018 1.018 1.018 1.019 | 674 | the same, **over 1%** |
| SQLite `-O2` | 0.980 | 1.005 | 1.026 [1.024, 1.027] | 1.000 [0.997, 1.003] | 0.999 [0.997, 1.001] | 1.025 1.026 1.025 1.025 1.026 | 1344 | the same, **over 1%** |
| SQLite `-O2 -g` | 1.614 | 1.639 | 1.016 [1.014, 1.017] | 1.000 [0.998, 1.003] | 1.000 [0.999, 1.002] | 1.017 1.015 1.015 1.016 1.015 | 748 | the same, **over 1%** |
| Geometric mean | | | 1.020 | 1.000 | 1.000 | | | |

**Whole links: not within 1%.** Of 3 rows 3 are over it, 0 undecided after 20 holds and 0 at fault.
**Relinks:** not timed. The pull request has to say why the change can't touch them.
evidence result speed buster-ld hello_static-one over 1.0184 1.0172 1.0200
evidence result speed buster-ld sqlite_o-one over 1.0257 1.0243 1.0270
evidence result speed buster-ld sqlite_g-one over 1.0155 1.0145 1.0171
evidence input links 20d7288419605a49

Compared: base `d7d6075c3e5d7bd157021c6c7c8153ec508f2e3e` with the tree `8a370a9455882a80863dc1199a60a2231ef14931`, head `76da16cf5dbcd7b201df547ad3d05d21c00ddce0` with the tree `9ecd105181f676f3683381170486466f56ceda17`. The manifest `66cc5d58e2d8cf7a` has the hashes of what was compared.
evidence base d7d6075c3e5d7bd157021c6c7c8153ec508f2e3e 8a370a9455882a80863dc1199a60a2231ef14931
evidence head 76da16cf5dbcd7b201df547ad3d05d21c00ddce0 9ecd105181f676f3683381170486466f56ceda17
evidence program base buster-ld+0 0e2e94b050fa6495
evidence program base buster-ld+1 1e61ef7232667ce5
evidence program base buster-ld+2 ed465a02f048ed2c
evidence program base buster-ld+3 b13cccce1182c463
evidence program head buster-ld+0 52896db77691e51a
evidence program head buster-ld+1 0b5cc4317b2d6aef
evidence program head buster-ld+2 1e69cc9a0986ab23
evidence program head buster-ld+3 51445294f5a06776
evidence end
