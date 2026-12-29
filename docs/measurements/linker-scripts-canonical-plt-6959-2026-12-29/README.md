# `buster-ld`: values and libraries of linker scripts, canonical PLT stubs (buster#6959)

29 December 2026, Ryzen 7 9700X. [buster#6959](https://github.com/buster14a/buster/pull/6959) with buster#6938 and buster#6948 below it.

**Result:** 34 of the 35 rows of `wf_bench --linker` are within their limits. One is undecided after 20 holds, which isn't a
pass: 128 C++ objects `-O2` on the default lanes, 1.012 [1.003, 1.027] with a limit of 2%. **The owner decided to merge with that
row.** On one lane the same link reads 1.002. Both builds wrote the same files. The tables are in `report.md`.

Head `44cef3e92` over its base `802d7571c`. The merged head is `7cd9d9ce2`; the commit between them changes only how many dynamic
relocations a `-shared -T` link reserves, and no row has such a link.

## The undecided row

`counters/`: 450 links for each of four arms, new copies of the executables every twelve links, four places of the code. Context
switches 1.140 ± 0.009, CPU time 1.004 ± 0.006, user instructions 1.001 ± 0.001; each build against itself is level.

`sleeps/`: the kernel stack of each context switch over 60 links with each build. The lanes sleep 22.7 times in a link on a page of
the linker's code that another lane is mapping, 6.6 times with the base; everything else is level. The new ones are at the first
instruction of `foreign_link_lane`, `foreign_debug_strings_merge` and `foreign_literals_lane`, which kept their size and only moved.
That is buster#6610. The details are in buster#6985.
