# Value numbering: every refinement round groups by the table (#3449)

2026-12-07. [buster14a/buster#3449](https://github.com/buster14a/buster/issues/3449), the GVN item's sort route.

`ir_gvn_refine` grouped each round's keys with a hash table, and after 64 rounds (`sweep_limit`) with a comparison
sort instead, whatever the keys. The sort is also what a grouping falls back to when its probe budget runs out. This
record measures the first use, and the change removes it: every round takes the table, and the sort's one caller is
the probe budget.

## Result

- **Reach:** no function of sqlite3.c, Lua or musl at default Tier 1 asks for a sorted round
  ([census](https://github.com/buster14a/buster-performance/tree/df5482fce/docs/measurements/scalar-paths-removal-2924-2026-11-17/d-gvn-partitions),
  taken on `cc7d4ffb4`). Only the test suite reaches one, so the gate uses fixtures that do.
- **The table against the sort, same binary, every round grouped one way:** 0.214 to 0.947 of the sort's time at all
  48 cells. The ratio falls as the rounds grow.
- **The table against main's rule, same binary:** 0.996 to 1.001 up to 64 rounds, where both run the same code, and
  0.218 to 0.583 from 129 rounds, where main sorts.
- **The change's build against main's:** 0.217 to 0.578 from 129 rounds. Up to 64 rounds the two builds run the same
  source for those rounds (the change only deletes the test of the round count), and the builds are within 0.969
  to 1.033 of each other. The cells above 1 are one fixture at one width (the loop of two recurrences, 4 to 64
  links, 1.008 to 1.033: 38 to 2,414 ticks on cells of 4,940 to 196,630, about 30 ticks a round); the same loop of
  eight recurrences is at 0.979 to 0.995 and the chains at 0.969 to 0.997. One 6-instruction cell reads 1.304 by
  medians because both builds are bimodal by process there (3,800 or 5,500 ticks for the whole pass: 5 of the
  change's 9 processes slow, 3 of main's 12); its fastest processes are at 0.981.
- **What stays:** the sort as the probe budget's bound (a hostile all-collision round), and the per-lane hashing of
  vector-constant and phi keys, both with the numbers in the census record above.
- `test-ir-gvn` on the change's build on the 9700X: 2,189,941 checks, 0 failures (`rounds/change/test-ir-gvn.txt`).

## Fixtures

`ir_gvn_gate_rounds` (`patches/gvn-gate.patch`, run as `test-ir-gvn --gate-rounds`) builds two shapes at widths 2 and
8 and at 1 to 2,048 links, so that refinement takes links + 1 rounds:

- **chains-complete:** `width` equal chains of `links` additions in one block, numbered with `complete` set, so
  every instruction is refined in rounds.
- **loop-production:** a loop of `width` equal recurrences, each a phi and a chain of `links` additions, numbered and
  applied as the optimizer does it (`apply_only`).

Each cell is timed three ways in turn, rotating which goes first: `sweep_limit` 0 (the sort every round), 64 (main)
and `UINT32_MAX` (the table every round). A process's figure is the median of 31 repeats (9 from 256 links, 5 from
1,024), after two untimed ones, in `rdtsc` ticks. The three ways must agree on classes, rounds and removals, or the
run fails.

## Table

Ryzen 7 9700X, Release, each process under the host lock on CPU 2. Main's columns are medians over 12 processes of
`compiler-gg`; the change's over 9 of `compiler-gh`, whose three columns are the same code. The processes of the two
builds alternated in rounds 4 to 12 of main's.

| Fixture | Width | Links | Instructions | Rounds | Sort, ticks | Main, ticks | Table, ticks | Table / sort | Table / main | Change, ticks | Change / main | Fastest process, change / main |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| chains-complete | 2 | 1 | 6 | 2 | 4103 | 3876 | 3876 | 0.945 | 1.000 | 5054 | 1.304 | 0.981 |
| chains-complete | 2 | 2 | 8 | 3 | 4674 | 4388 | 4370 | 0.935 | 0.996 | 4370 | 0.996 | 0.991 |
| chains-complete | 2 | 4 | 12 | 5 | 6954 | 5833 | 5833 | 0.839 | 1.000 | 5814 | 0.997 | 0.980 |
| chains-complete | 2 | 8 | 20 | 9 | 14762 | 10507 | 10507 | 0.712 | 1.000 | 10184 | 0.969 | 0.967 |
| chains-complete | 2 | 16 | 36 | 17 | 39310 | 25156 | 25118 | 0.639 | 0.998 | 24890 | 0.989 | 0.994 |
| chains-complete | 2 | 32 | 68 | 33 | 150613 | 82934 | 82877 | 0.550 | 0.999 | 82080 | 0.990 | 0.988 |
| chains-complete | 2 | 64 | 132 | 65 | 626715 | 307667 | 307686 | 0.491 | 1.000 | 306812 | 0.997 | 0.994 |
| chains-complete | 2 | 128 | 260 | 129 | 3164089 | 2224329 | 1198861 | 0.379 | 0.539 | 1198634 | 0.539 | 0.541 |
| chains-complete | 2 | 256 | 516 | 257 | 13904979 | 11790925 | 4893659 | 0.352 | 0.415 | 4884900 | 0.414 | 0.415 |
| chains-complete | 2 | 512 | 1028 | 513 | 60798802 | 56077816 | 19737713 | 0.325 | 0.352 | 19680352 | 0.351 | 0.353 |
| chains-complete | 2 | 1024 | 2052 | 1025 | 259890968 | 249747951 | 78370782 | 0.302 | 0.314 | 78025057 | 0.312 | 0.313 |
| chains-complete | 2 | 2048 | 4100 | 2049 | 1115089176 | 1092030206 | 313549495 | 0.281 | 0.287 | 311926458 | 0.286 | 0.287 |
| chains-complete | 8 | 1 | 12 | 2 | 4939 | 4483 | 4483 | 0.908 | 1.000 | 4445 | 0.991 | 0.983 |
| chains-complete | 8 | 2 | 20 | 3 | 7466 | 6156 | 6155 | 0.824 | 1.000 | 6042 | 0.981 | 0.982 |
| chains-complete | 8 | 4 | 36 | 5 | 14971 | 10868 | 10849 | 0.725 | 0.998 | 10678 | 0.983 | 0.982 |
| chains-complete | 8 | 8 | 68 | 9 | 44764 | 27018 | 26998 | 0.603 | 0.999 | 26789 | 0.992 | 0.990 |
| chains-complete | 8 | 16 | 132 | 17 | 170430 | 87875 | 87894 | 0.516 | 1.000 | 86982 | 0.990 | 0.988 |
| chains-complete | 8 | 32 | 260 | 33 | 704653 | 320967 | 320985 | 0.456 | 1.000 | 318060 | 0.991 | 0.992 |
| chains-complete | 8 | 64 | 516 | 65 | 3023907 | 1274634 | 1274843 | 0.422 | 1.000 | 1267186 | 0.994 | 0.989 |
| chains-complete | 8 | 128 | 1028 | 129 | 13070669 | 8777487 | 5114210 | 0.391 | 0.583 | 5069504 | 0.578 | 0.579 |
| chains-complete | 8 | 256 | 2052 | 257 | 55341813 | 45393241 | 20264849 | 0.366 | 0.446 | 20088130 | 0.443 | 0.444 |
| chains-complete | 8 | 512 | 4100 | 513 | 235402742 | 213005275 | 80918682 | 0.344 | 0.380 | 80307186 | 0.377 | 0.378 |
| chains-complete | 8 | 1024 | 8196 | 1025 | 1008248471 | 957384996 | 327476514 | 0.325 | 0.342 | 324759476 | 0.339 | 0.340 |
| chains-complete | 8 | 2048 | 16388 | 2049 | 4996459621 | 4606853829 | 1585763142 | 0.317 | 0.344 | 1620417698 | 0.352 | 0.346 |
| loop-production | 2 | 1 | 13 | 2 | 3572 | 3382 | 3382 | 0.947 | 1.000 | 3343 | 0.988 | 0.978 |
| loop-production | 2 | 2 | 15 | 3 | 4066 | 3761 | 3761 | 0.925 | 1.000 | 3648 | 0.970 | 0.980 |
| loop-production | 2 | 4 | 19 | 5 | 5889 | 4940 | 4940 | 0.839 | 1.000 | 4978 | 1.008 | 1.023 |
| loop-production | 2 | 8 | 27 | 9 | 11514 | 8132 | 8132 | 0.706 | 1.000 | 8398 | 1.033 | 1.038 |
| loop-production | 2 | 16 | 43 | 17 | 31369 | 18657 | 18638 | 0.594 | 0.999 | 19114 | 1.024 | 1.023 |
| loop-production | 2 | 32 | 75 | 33 | 118123 | 56240 | 56278 | 0.476 | 1.001 | 57342 | 1.020 | 1.016 |
| loop-production | 2 | 64 | 139 | 65 | 477469 | 196630 | 196441 | 0.411 | 0.999 | 199044 | 1.012 | 1.017 |
| loop-production | 2 | 128 | 267 | 129 | 2094712 | 1371211 | 742634 | 0.355 | 0.542 | 743622 | 0.542 | 0.548 |
| loop-production | 2 | 256 | 523 | 257 | 9924498 | 8323690 | 2884124 | 0.291 | 0.346 | 2868696 | 0.345 | 0.354 |
| loop-production | 2 | 512 | 1035 | 513 | 45052097 | 41535919 | 11412749 | 0.253 | 0.275 | 11354666 | 0.273 | 0.278 |
| loop-production | 2 | 1024 | 2059 | 1025 | 198043440 | 190776302 | 45426111 | 0.229 | 0.238 | 45236492 | 0.237 | 0.240 |
| loop-production | 2 | 2048 | 4107 | 2049 | 852751464 | 837468528 | 182674322 | 0.214 | 0.218 | 181654250 | 0.217 | 0.220 |
| loop-production | 8 | 1 | 25 | 2 | 5776 | 5206 | 5206 | 0.901 | 1.000 | 5168 | 0.993 | 0.993 |
| loop-production | 8 | 2 | 33 | 3 | 8398 | 6915 | 6915 | 0.823 | 1.000 | 6802 | 0.984 | 0.994 |
| loop-production | 8 | 4 | 49 | 5 | 15237 | 11096 | 11095 | 0.728 | 1.000 | 10868 | 0.979 | 0.986 |
| loop-production | 8 | 8 | 81 | 9 | 40241 | 23256 | 23255 | 0.578 | 1.000 | 23066 | 0.992 | 0.998 |
| loop-production | 8 | 16 | 145 | 17 | 136401 | 63345 | 63308 | 0.464 | 0.999 | 62814 | 0.992 | 0.994 |
| loop-production | 8 | 32 | 273 | 33 | 533634 | 206624 | 206529 | 0.387 | 1.000 | 205580 | 0.995 | 0.995 |
| loop-production | 8 | 64 | 529 | 65 | 2189331 | 747460 | 747460 | 0.341 | 1.000 | 741418 | 0.992 | 0.992 |
| loop-production | 8 | 128 | 1041 | 129 | 9253950 | 5723521 | 2915778 | 0.315 | 0.509 | 2888684 | 0.505 | 0.518 |
| loop-production | 8 | 256 | 2065 | 257 | 38923760 | 31497744 | 11431027 | 0.294 | 0.363 | 11323430 | 0.359 | 0.368 |
| loop-production | 8 | 512 | 4113 | 513 | 165800441 | 150667606 | 45196496 | 0.273 | 0.300 | 44858240 | 0.298 | 0.305 |
| loop-production | 8 | 1024 | 8209 | 1025 | 702054179 | 668084327 | 179939918 | 0.256 | 0.269 | 178796042 | 0.268 | 0.272 |
| loop-production | 8 | 2048 | 16401 | 2049 | 2970378793 | 2908746555 | 723938684 | 0.244 | 0.249 | 719887580 | 0.247 | 0.252 |

## Files

- `patches/gvn-gate.patch`: the gate on main `416ec6ff1`. `patches/gvn-change.patch`: the change.
  `patches/gvn-change-gate.patch`: the change with the same gate.
- `scripts/mkg.sh NAME COMMIT PATCH...` builds a tree Release under the lock; `gg.sh` builds main's gate and runs
  rounds 1 to 3; `gh.sh` builds the change's and alternates three rounds of each; `gh2.sh` alternates six more.
  `tabulate.py RECORD` prints the table above.
- `rounds/main/round-NN.txt`, `rounds/change/round-NN.txt`: each process's output.

| Binary | Source | SHA-256 |
| --- | --- | --- |
| `compiler-gg` | `416ec6ff183833f5f9071e668ed7f974cbc7e3b7` + `gvn-gate.patch` | `1678fa803307ea225bcf6dc73b2852dd423e87d822341de612af26737a550e79` |
| `compiler-gh` | `416ec6ff183833f5f9071e668ed7f974cbc7e3b7` + `gvn-change-gate.patch` | `503a999a660a549e3f50b3ad7deee27efaf9a1fc9cf550a1b2df2df78b339629` |
