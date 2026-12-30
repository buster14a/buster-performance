# Strict single-threaded 0C after #6826, for buster#4961

What was measured while making the Wavefront compiler faster for a cold process with one thread, starting from
[#6826](https://github.com/buster14a/buster/pull/6826). The code is on
[`claude/ecstatic-newton-c7koz0`](https://github.com/buster14a/buster/tree/claude/ecstatic-newton-c7koz0) of buster14a/buster.

**The goal was not reached.** It was 1.5 times the speed of `main` before #6826 on 8 of 11 rows, three of the five single files among them, and 1.25 times on
the others. Two rows passed 1.5: c-testsuite and musl with a process a file, at 1.63 and 1.51. Lua's batch
got to 1.46, musl's to 1.43 and Lua's files alone to 1.38. The five single files are at 1.05 to 1.13. The geometric mean of the eleven is 1.265, and 1.235 over the `main` of the last day.

All times are from the Ryzen 7 9700X under its lock, one thread on CPU 2, whole cold processes, objects written to tmpfs, the arms in random order within each
round. They are runs for tuning. The sweep that decides the 1% gate comes after the review and is in the pull request.

**A** is `main` at d916139e51, right before #6826 was merged. **B** is #6826's head, de36fcc4. "main" is ba2f255b, which the branch contains. A row is a corpus: one process for all of its files,
or, with `:1`, one process a file (`musl1336:4`: each fourth file).

| row | A, ms | B | main | this branch | 90% interval | over main |
|---|---:|---:|---:|---:|---:|---:|
| raddbg_main.c | 35.88 | 1.019 | 0.954 | **1.046** | 1.044 to 1.046 | 1.095 |
| radbin_main.c | 10.31 | 1.011 | 0.958 | **1.099** | 1.097 to 1.101 | 1.147 |
| lnk.c | 13.60 | 1.012 | 0.963 | **1.114** | 1.113 to 1.116 | 1.158 |
| sqlite3.c | 9.43 | 1.014 | 0.981 | **1.093** | 1.092 to 1.094 | 1.114 |
| shell.c | 3.68 | 1.025 | 0.992 | **1.132** | 1.131 to 1.135 | 1.143 |
| c-testsuite, 220 files, one process | 2.72 | 1.012 | 0.947 | **1.184** | 1.177 to 1.190 | 1.246 |
| Lua, 33 files, one process | 7.98 | 1.168 | 1.128 | **1.459** | 1.452 to 1.464 | 1.295 |
| musl, 1,336 files, one process | 26.35 | 1.304 | 1.252 | **1.431** | 1.422 to 1.438 | 1.151 |
| c-testsuite, one process a file | 31.22 | 1.095 | 1.044 | **1.631** | 1.628 to 1.634 | 1.561 |
| Lua, one process a file | 26.44 | 1.040 | 1.016 | **1.375** | 1.371 to 1.380 | 1.362 |
| musl, one process a file (each fourth) | 81.07 | 1.111 | 1.084 | **1.511** | 1.508 to 1.514 | 1.393 |
| geometric mean | | 1.070 | 1.025 | **1.265** | | 1.235 |

Medians of 212 rounds in two holds (`h58`, `h59`), each build at four code placements with a file copy of its own for each, all copied anew before each hold. The interval is that of the median, from resampled rounds.

`results/holds.md` has all timing holds with their arms, `builds.tsv` says which commit each build was, `results/raw/` has the samples
(a line for each process or row: wall time, user and kernel cycles, instructions, mispredictions, L1I misses, faults); they were moved off `main`, and `ARCHIVED.tsv` says how to get them.

## Where a compile's time goes now

Milliseconds in A and in this branch, by kind of work: all cycles of the core, sampled every 400,003 (`prF`; `tools/prof.sh`, `tools/profkind.py`), scaled to the times of `h58`. `kernel` is all that the kernel does for the process, from `vfork` to its end;
`kept headers` is what a batch does to keep the headers' declarations for the next file and to look them up.

| row | kernel | kept headers | lexer, names | preprocessor | declarations | bodies | code, object | rest | all |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| raddbg | 4.60 to 4.05 | 0.02 to 0.01 | 7.51 to 7.39 | 6.74 to 6.73 | 5.18 to 5.04 | 8.45 to 7.45 | 1.08 to 1.12 | 2.34 to 2.61 | 35.92 to 34.40 |
| radbin | 1.46 to 1.27 | 0.01 to 0.01 | 1.93 to 1.75 | 2.84 to 2.60 | 1.39 to 1.25 | 1.86 to 1.67 | 0.21 to 0.22 | 0.60 to 0.60 | 10.30 to 9.37 |
| lnk | 1.70 to 1.42 | 0.01 to 0.01 | 2.25 to 2.09 | 3.10 to 2.78 | 2.01 to 1.71 | 3.29 to 2.97 | 0.34 to 0.35 | 0.90 to 0.88 | 13.59 to 12.19 |
| sqlite3 | 0.70 to 0.61 | 0.00 to 0.00 | 1.72 to 1.45 | 1.83 to 1.84 | 1.01 to 0.83 | 3.45 to 3.07 | 0.38 to 0.37 | 0.35 to 0.47 | 9.45 to 8.63 |
| shell | 0.49 to 0.39 | 0.00 to 0.00 | 0.65 to 0.55 | 0.89 to 0.84 | 0.34 to 0.28 | 1.02 to 0.90 | 0.14 to 0.11 | 0.16 to 0.18 | 3.69 to 3.24 |
| ctest220 | 0.76 to 0.64 | 0.17 to 0.20 | 0.25 to 0.22 | 0.60 to 0.46 | 0.33 to 0.26 | 0.27 to 0.25 | 0.08 to 0.07 | 0.27 to 0.20 | 2.73 to 2.31 |
| lua33 | 0.64 to 0.49 | 0.68 to 0.85 | 0.84 to 0.56 | 2.81 to 1.40 | 1.01 to 0.56 | 1.36 to 1.13 | 0.14 to 0.13 | 0.51 to 0.36 | 8.00 to 5.48 |
| musl1336 | 4.68 to 3.01 | 1.72 to 3.09 | 2.53 to 1.51 | 4.57 to 2.19 | 4.32 to 2.57 | 3.58 to 3.01 | 0.68 to 0.62 | 4.26 to 2.58 | 26.35 to 18.58 |
| ctest220_1 | 21.73 to 12.42 | 0.02 to 0.02 | 2.04 to 1.37 | 5.59 to 4.01 | 0.82 to 0.56 | 0.30 to 0.25 | 0.11 to 0.09 | 0.66 to 0.46 | 31.27 to 19.18 |
| lua33_1 | 8.36 to 5.10 | 0.06 to 0.04 | 4.02 to 2.57 | 10.23 to 8.45 | 1.32 to 1.04 | 1.59 to 1.34 | 0.16 to 0.15 | 0.73 to 0.62 | 26.48 to 19.30 |
| musl1336_4 | 47.38 to 27.28 | 0.21 to 0.09 | 8.41 to 5.10 | 17.67 to 15.44 | 3.18 to 2.53 | 1.23 to 1.07 | 0.25 to 0.22 | 2.70 to 1.90 | 81.04 to 53.63 |

A small process of c-testsuite takes 87 µs now and took 142. The kernel has 56 of them (99 in A): its part fell with the page faults, 43 a process instead of 111. In the batches the preprocessor is down to half, by macro plans and conditions; what a batch
does for kept headers costs more than in A, since #6826 brought that part, and saves the reading of the headers.

## What was built, and what each part is worth

"Worth" is the time over the build without the part, each with its own layout, on the 9700X (`h37`, `h39`, `h40`), or over the build before it when it came in. The code's
placement alone moves a build by 0.3 to 0.5%, so smaller numbers mean little.

| part | what it does | worth |
|---|---|---|
| layout | blocks inside functions and the order of functions by a profile that `src/buster/tools/dev/layout.c` makes from the corpora; constants and code in one segment on 64 KiB | ctest220:1 1.13, musl1336:4 1.10, lua33:1 1.05, the batches 1.02 to 1.04, sqlite3 1.01, radbin 1.006 |
| one memory plan | each table starts at the size that nine of ten such units need, in an order that puts together what is touched together, and grows; a small process takes 24 to 43 page faults where A took 109 to 169 | in steps: ctest220:1 1.16, musl1336:4 1.11, lua33:1 1.04 (`h6`, the first form); then ctest220:1 1.020, musl1336:4 1.026, lnk and radbin 1.013 (`h14`) |
| macro plans | what a macro's use becomes is written once, from left to right, and a call then places its arguments by vectors; calls through an argument stay in the plan | lua33 1.055, lua33:1 1.044, ctest220:1 1.016, ctest220 and shell 1.012, radbin 1.009, lnk 1.006, musl 1.00 |
| one planner for macros | `main`'s first plan compiler and its 34 helpers are gone, 3,100 lines less | nothing: 0.9995 over 11 rows (`h51`); musl one file each 0.991, and 0.997 after nested plans shared their arrays (`h52`), since the larger frames had reached below the part of the stack that is ready at the start |
| conditions from packed words | an `#if`'s words and operators are packed to one string and read by one operator-precedence loop; how a macro's call is evaluated is kept for eight macros | the kept calls alone: ctest220:1 1.093, lua33:1 1.064, ctest220 1.032, shell 1.022, lua33 and musl1336:4 1.011; the words before them 1.0075 on average (`h5`) |
| `#define`s that wait for their names | in a small process a `#define` is only noted by its hash until something names it | musl1336:4 1.055, lua33:1 1.025 |
| a macro's first use borrows the tables' entry | nothing is copied for a macro that is used once | ctest220:1 1.013, lua33:1 1.010 |
| include search by cost | a directory is listed only when its misses have cost as much as the list | ctest220:1 1.038, lua33:1 1.024, musl1336:4 1.015 |
| names | a plain name takes a short path, a shorter loop for the others | 1.009 on average (`h24`): musl1336:4 1.033, lua33:1 1.023, raddbg 1.013 |
| declarations | prototypes, members, enumerators and phrases that repeat, read by vectors | 1.013 (`h22`): lua33 1.029, musl1336 1.022, lnk 1.018; runs of enumerators lnk 1.007, radbin 1.006 |
| headers on demand | declarations by masks over one vector | lua33 1.010 |
| the start of a process | no glibc start for `__DATE__` or an asm statement; its own time zone reader | radbin 1.011, lnk 1.007, raddbg 1.004 |
| text checked in front of the lexer | the search for lone carriage returns goes 4 KB ahead of the lexer, not over the whole file before it; lines are counted tile by tile | raddbg 1.014, ctest220 1.011, sqlite3 0.995, the others level (`h43`) |
| functions that an assembler name can mean | the names are looked up once and compared in a column of their own | lnk 1.003, raddbg 1.002 (`h42`) |

`main` itself lost 4% on average between B and ba2f255b, most of it by the new walk over initializers (#6916), and that costs this branch as much.

## Designs that attack more than one stage, and lost

Each has its patch in `rejected/`, or its commit.

| design | expected | measured | why it lost |
|---|---|---|---|
| Headers as an index (`eaf921d8`, `4bbfa7fd`; `header-index-v1.patch.xz`, `-v2`): a system header's declarations wait as text and are read when something names them | 20% on units that include much | v1: radbin +12% instructions, shell +6%; v2: shell 0.998 of the instructions, radbin 1.023, with 8% more mispredictions | units need more of their headers than I had thought (radbin 379 of 6,069 items), and asking whether a name is wanted costs as much as interning it. A free index would bring 1.5% on shell.c and 7.8% on radbin |
| `#define`s that wait in every unit (`ld2`, and again with better tables) | 6 to 10% on the single files | shell.c 0.977 (`h3`), and +2.3 to 3.8% modelled the second time | a large unit uses too many of them: a note costs what the registration costs |
| A directive line from one vector, with one jump on its kind (`647a0870`; `2c0925bd`, `directive-line-from-one-vector.patch.xz`) | 1 to 4% of small processes | 0.990, slower in every row (`h21`), with 21% fewer mispredictions | the jump waits for a chain of some 20 cycles, so each remaining misprediction costs more |
| Functions in an order found by search (`wf0c-next/opus-series` `3d2c1cf2`, 850 lines in `layout.c`) | 2 to 3% | 0.9994 over 11 rows and 200 rounds (`h45`), with 15% fewer modelled L1I misses on sqlite3, 13% on Lua's batch, 12% on radbin | a miss that L2 answers costs next to nothing on Zen 5. Functions on 64 bytes (`h31`) and code fetched ahead (`h27`) say the same |
| A value that begins like the last one in an initializer isn't typed again (`6dc95e21`, 130 lines) | 0.6% of raddbg | 1.002 over four placements, nothing elsewhere (`h48`) | 0.8% fewer instructions, but they were cheap ones |
| A macro's plan only from its second use on | half of the 3 to 5% that small files pay for plans that run once | +2.1% instructions on musl one file each, +5.4% on Lua's, +3.1% on radbin | expanding a call token by token costs more than writing its plan and running it once |
| Header parts as one step for headers on demand (`header-parts.patch.xz`) | half of the 9% that a batch pays for them | none of three forms paid | a part's checks are made of its declarations' |

A bound was enough for these: a batch in stages (3.0% on c-testsuite's batch before a system call that costs 2.5%), unused function bodies as text (6.7% of radbin's user cycles before the scan that finds their
ends), unneeded text of headers left out (13% of radbin; but `main` reports errors in it), one question for each operand (0.5% of sqlite3), data and code fetched ahead in small processes (nothing, `h27`, `h41`), the RAD Debugger's static tables read by columns (`codex/6506-typed-tables`, another session's branch: raddbg 1.024 over its base, lnk 0.995, `h49`), smaller tiles (radbin 1.005, lnk 0.995, the others level, `h53`). `notes/status.md` has all of them,
with what was measured and why.

## How far it can go

**No row is out of reach by a ceiling that I measured. I found no way.** What is missing (`tools/gap.py`):

| row | now, ms | 1.5 times A, ms | missing | the largest parts of today's time |
|---|---:|---:|---:|---|
| raddbg_main.c | 34.30 | 23.92 | 30% | bodies 22%, lexer and names 22%, preprocessor 20%, declarations 15%, kernel 12% |
| radbin_main.c | 9.38 | 6.87 | 27% | preprocessor 28%, lexer and names 19%, bodies 18%, kernel 14%, declarations 13% |
| lnk.c | 12.18 | 9.06 | 26% | bodies 24%, preprocessor 23%, lexer and names 17%, declarations 14%, kernel 12% |
| sqlite3.c | 8.62 | 6.29 | 27% | bodies 36%, preprocessor 21%, lexer and names 17%, declarations 10%, kernel 7% |
| shell.c | 3.24 | 2.45 | 24% | bodies 28%, preprocessor 26%, lexer and names 17%, kernel 12%, declarations 9% |
| c-testsuite, one process | 2.30 | 1.81 | 21% | kernel 28%, preprocessor 20%, declarations 11%, bodies 11%, lexer and names 10% |
| Lua, one process a file | 19.14 | 17.63 | 8% | preprocessor 44%, kernel 27%, lexer and names 13% |
| musl, one process | 18.51 | 17.56 | 5% | kept headers 17%, kernel 16%, bodies 16%, declarations 14%, preprocessor 12% |
| Lua, one process | 5.48 | 5.32 | 3% | preprocessor 26%, bodies 21%, kept headers 16%, lexer and names 10%, declarations 10% |

- *The single files* need a quarter to a third of today's time, and that is a whole part of the compiler for free, or a third of every part. Nothing that I tried took more than 2% from any of them in one step. In sqlite3.c 510,000 mispredictions cost about a third of
  the user cycles: without them, and nothing else changed, it would be at about 1.64 times A. That is the only bound with room. Each design that I built without some branch paid the time back in longer chains of dependent work or in more instructions.
- *A process that does nothing but exit* takes 15.6 µs on this machine, `int x;` 38 µs, and the average file of c-testsuite 87 µs. So the rows with a process a file still have room below them; the kernel's part is mostly `execve`, the end of the address space and the
  faults for pages that are really written.
- *The batches of Lua and musl* were at 1.475 and 1.451 on 29 December. `main`'s new checks of prototypes, tags and scopes, and the repairs of this branch's own faults, took that back since.

## What the last reviews found

When all corpora, all gates and 25 generators were clean, each large part went to a session that hadn't written it. In eight hours these reviews and the generators that came out of them found the faults below, all fixed, nearly all with a
fixture that fails without the fix. `notes/campaign.md` has the generators' runs: more than 1.3 million programs with each of two builds, 135,000 conditions and 77,000 batches.

**This branch's own**, each of which would have been in the pull request:

| fault | effect | found by |
|---|---|---|
| a condition of a large constant under a cast kept its dead arm | a valid program didn't link | `constfuzz.py`, new |
| a mask over four arguments took `]` for `)` and `}` for `,` | `h(q->m, a]);` compiled | `breakfuzz.py`, once it swapped punctuators (`PUNCT=1`) |
| a file's own macros used up the places that the table keeps for a header's waiting ones | other values without a message in 14 of 289 batches, 2 valid files refused | small tables with marked bytes behind them (`BUSTER_WF_CHECK_TABLES=1`) |
| the short way for signatures asked for room before it read what the structures hold, whose members took the room | valid small files refused or another object, 26 of 4,000 | `sigfuzz.py`, new |
| a check compared the numbers of two tokens across the border of a tile | a valid table refused if its rows are as long as a tile | trying 200 lengths |
| the one planner for macros: a name that stands for another macro, a call or a pasted name inside the operand of `##`, a call that leaves nothing in front of a `(`, a macro that stands for `,`, `)` or `(` in the arguments of a call that is still to be made, eleven cases in all | other tokens without a message, 1 in 18,000 of random programs and 5.7% of the short texts made for it | reading it to the end; `callfuzz.py`, `tinymac.py`, `separators.py` and `macall.py`, new |
| a type's name was taken where a value is due, in operands that are only typed | `sizeof(a * T])` and `_Generic(T], ...)` compiled | every string of up to four words in 41 places |
| rows written after their table had moved, addresses kept across a move | none in the shipped build | every table growing by one row and freeing its old place, under ASan (`everymove.py`) |

Seven merges of `main` in that time built and gave equal objects, and each needed something, since the branch's quick readers stand in front of the general ones that `main` had given a new check: overloaded functions, parameters
with an alignment of their own, bodies of structures that are read in place, prototypes that wait, scopes of statements and the ring of micro-ops, `vector_size`, tags that the file declares later. The suites found three of the seven, reading the merge the others.

**`main`'s**, which this branch no longer has, are in the pull request. The silent ones are in the expansion of macros
(`callfuzz.py`: 1 of 870 valid programs made for it), in `#if !!2 == 2`, and in the encoder, whose tables overflow behind 700 conditional calls with arguments on the stack. A third, the `vector_size` that a function's other typedefs took, was repaired in `main` by #6656 meanwhile.

`main` was no cleaner. Of 51,470 valid tiny programs whose macros are made of each other (`tools/tinymac.py`, seed 4), it expands 4 otherwise than clang and gcc, the version of this branch with two planners 3, the one with one planner 2,
and after the repairs none. A second check isn't random: `tools/macall.py` makes every short text over 14 macros that stand for a `,`, a `(`, a `)`, another
macro's name or one that a `##` makes. Of 1,193,311 such texts with two atoms, and 1,185,332 with more or in other places, none is wrong now. The planner of the day before had 5.7% of a sample wrong, `main` has 0.7%.

Letting each system call fail, one at a time and all of a kind (`tools/sysfail.py`), 338 compiles ended with the same object or an error, none by a signal and none with another object but where the clock failed, for which C lets the
implementation choose the date.

## Method

- `tools/cold.c` times: `vfork` to `wait4` of whole processes, with the counters of the CPU. The first process after each change of a row isn't counted.
- `tools/pin/pmu.cpp` counts exact instructions and models mispredictions, L1I, L1D and L2 misses, by function (`cmp3.py`, `dif3.py`, `cats3.py`) and line (`byline.py`). The price of a change: 0.235 cycles an instruction and 29.4 a misprediction. Three changes that
  touched nothing but modelled L1I misses brought nothing. A step came out at about half of the model's gain on the 9700X.
- `variant.sh` builds a commit, or an edit of it, with a layout made for it. `padbuild.sh` builds the placements that `wf_bench --sweep` uses.
- Objects, messages and exit codes were compared with `main`'s on all eight corpora after each step (`chkm.sh`), and random programs with `main`, clang and the same files compiled alone: conditions (`condfuzz3.py`, `condbatch.py`), files in random orders (`batchfuzz.py`),
  definitions (`deffuzz.py`), macros, names, calls, expressions and declarations. Most of them were run on compilers with planted faults as well.
- A file in tmpfs that was swapped out comes back with pages that the kernel's fault-around leaves out, one fault for 4 KB instead of 64: 2,200 more for sqlite3.c. One hold (`h55`) was void for that, with A at 39.1 ms on a row where it has 31.2. `tools/fresh.sh` copies inputs and builds
  anew before each hold and prints the faults of one compile.
- `ringfill.py`, `latetags.py`, `scopefuzz.py`, `structfuzz.py` and `macall.py` came with the last merges and reviews: rings filled to each height, tags declared behind what is read late, scopes of statements, structures of headers, short texts of macros.
- `defmerge.py` merges two branches of which one moved definitions to other files.
