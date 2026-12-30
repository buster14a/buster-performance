# What the review of buster#6997 asked for

All of it is about buster-cc as the pull request ships it, on `fde5f7b1` unless a line says otherwise. None of it is a timing.

| question | answer | from |
|---|---|---|
| Does `strncmp(a, b, 0)` read? | It did, one byte: the old loop faults where a mapping ends. Now 21,812,982 comparisons are right, for Zen 5 and AVX2: each length to 140, each distance of both strings to the end of a mapping, each count from 0 | `strcmp_at_the_end.c` |
| Is a profile with line numbers one of the shipped file? | Yes. Without `-Wl,--strip-debug` the three loaded segments, the program headers and all functions with their addresses are the same | `sameimage.txt`, `../tools/sameimage.py` |
| What is read-only in the process, and when? | The same as on `main`, by section, from `/proc/PID/maps` of six links. `main`'s page also has the first 24 bytes of `.got.plt`, which a static program doesn't use | `protected.txt`, `../tools/protected.py` |
| What if `mprotect` fails? | `buster-cc: error: what glibc's start has written can't be made read-only`, exit status 1 (`strace -e inject=mprotect:error=ENOMEM`; `main` ends with 127). An ordinary compile makes no such call | |
| What does the protection cost? | Nothing: 0.997 to 1.000 of the time without it in 305 paired rounds. LLD's `-z relro` takes 1.007 to 1.030 | `h65` in `../results/holds.md` |
| Are the programs of the `runtime` profile the same? | Yes: speedtest1, radbin and Lua at three levels, objects and linked files. A unit counts only if both compilers exit with 0 and leave a new object; the script tests itself with a file that both refuse, a compiler that writes nothing, and one that writes another object | `same-objects.tsv`, `../tools/sameobj.py` |
| Does a change below a kept macro text reach it? | `values/pp_nested_change.c` in buster: 144 values equal clang's and gcc's, alone, in a batch, with `--wf-pipe` and in small tiles, also with tables that always move. A check that always says yes gives 110 other values, one that asks only the first name 94. Redefining a name that none of them needs keeps all 62 plans, redefining a nested one makes four new ones | |
