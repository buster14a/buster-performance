# X0.5: the budget with measured rates

**With checking on, the `containers` unit should take about 10.4 ms and LLVM's headers about 19.0 ms** on one 9700X core. The
plan said 8.5 and 16.0. `--unchecked` comes to 5.2 and 6.6 ms, and a header image to 1.3 and 0.4 ms. About 81% of the default
budget now rests on measured rates; before X0 it was 34%.

For scale: `clang -fsyntax-only` takes 244 and 589 ms on the same files, `clang -O0 -c` 281 and 634 ms.

M cycles of one core at 5.46 GHz, cold process ([`budget.py`](budget.py) has each number's source):

| Row | Basis | Containers, default | `--unchecked` | LLVM headers, default | `--unchecked` |
| --- | --- | ---: | ---: | ---: | ---: |
| Text to tape | measured | 12.9 | 12.9 | 21.7 | 21.7 |
| Files and start-up | measured | 4.7 | 4.7 | 6.5 | 6.5 |
| Index | estimate | 0 | 0.6 | 0 | 0.7 |
| Declarations | measured | 14.5 | 2.6 | 22.6 | 3.3 |
| Template definitions | measured | 7.5 | 0.6 | 10.1 | 0.2 |
| Plain bodies | measured | 0.8 | 0.1 | 5.6 | 0.1 |
| Instances copied from the template tape | measured | 1.3 | 0.6 | 3.7 | 0.3 |
| Pauses | measured | 2.0 | 1.0 | 8.8 | 0.8 |
| Fresh memory for the tables | measured | 0.6 | 0.4 | 1.1 | 0.7 |
| Arguments substituted into declarations | measured | 1.7 | 0.7 | 4.9 | 0.3 |
| Overloads chosen, conversions | estimate | 1.8 | 0.3 | 8.2 | 0.2 |
| Classes made: finding the specialization, setting up | estimate | 1.5 | 0.7 | 7.1 | 0.6 |
| Constraint checks | estimate | 5.1 | 1.0 | 0.7 | 0 |
| Constants evaluated | estimate | 0.6 | 0.3 | 2.4 | 0.3 |
| Emission | estimate | 0.7 | 0.7 | 0.1 | 0.1 |
| Object | estimate | 1.2 | 1.2 | 0.4 | 0.4 |
| **Measured rows** | | **46.1** (41 to 67) | **23.6** (19 to 31) | **84.8** (75 to 123) | **33.8** (27 to 43) |
| **Estimated rows** | | **10.9** (6 to 27) | **4.8** (3 to 11) | **19.0** (10 to 41) | **2.3** (1 to 5) |
| **Total** | | **57.0** (47 to 95) | **28.4** (22 to 42) | **103.8** (85 to 165) | **36.2** (29 to 48) |
| **Time** | | **10.4 ms** (8.6 to 17.4) | **5.2 ms** (4.0 to 7.7) | **19.0 ms** (15.5 to 30.1) | **6.6 ms** (5.2 to 8.7) |
| The plan's total | | 46.2 = 8.5 ms | 24.1 = 4.4 ms | 87.4 = 16.0 ms | 32.2 = 5.9 ms |
| Pauses, of the total | | 3.6% | 3.4% | 8.4% | 2.2% |

"Measured" means that the rate was measured, on a prototype where there is no other code yet. The prototype's reader leaves out
checks that a real one makes (access, redeclarations, attributes), so the upper ends allow half as much again for its rows.

With a header image, only the unit's own work is left:

| Row | Basis | Containers | LLVM headers |
| --- | --- | ---: | ---: |
| Start-up | measured | 0.62 | 0.62 |
| Checking each header with statx | measured | 0.58 | 0.79 |
| Mapping the image | estimate | 0.20 | 0.20 |
| Instances copied from the template tape | measured | 0.52 | 0.04 |
| Pauses | measured | 0.81 | 0.11 |
| Arguments substituted into declarations | measured | 0.63 | 0.04 |
| Overloads chosen, conversions | estimate | 0.25 | 0.03 |
| Classes made: finding the specialization, setting up | estimate | 0.61 | 0.08 |
| Constraint checks | estimate | 0.84 | 0.00 |
| Constants evaluated | estimate | 0.22 | 0.04 |
| Emission | estimate | 0.70 | 0.10 |
| Object | estimate | 1.20 | 0.40 |
| **Total** | | **7.2 = 1.3 ms** (0.9 to 2.6) | **2.4 = 0.4 ms** (0.3 to 0.7) |
| The plan's total | | 7.2 = 1.3 ms (0.8 to 2.9) | 3.0 = 0.5 ms (0.4 to 1.0) |

## What moved

- **Reading declarations is now the largest row but the text:** 66 cycles a token against the guess of 40. Only a header image
  or `--unchecked` avoids it.
- **Checking everything needs no index pass.** The reader enters each name as it reads the declaration. `--unchecked` needs it.
- **Instances got cheap:** a class costs 430 to 690 cycles to copy, against 2,500 planned for all of its instantiation. What
  is left of it (finding the specialization, setting the class up) is still an estimate.
- **Pauses and memory are new rows.**

## What a pause costs

| What is interrupted, and by what | Cycles a pause |
| --- | ---: |
| Reading, by reading a class | 437 to 513 |
| Reading, by reading another body | 196 to 360 |
| Reading, by copying a class | 211 to 271 |
| Reading, by copying a body | 75 to 173 |
| Copying a class, by copying another | 17 to 67 |

The plan assumed 100. The same bodies and instances were read apart and nested, with equal results (`pauses.md`). Saving the
reader's state costs little, about 95 instructions. The rest is mispredicts and code that has to come back into the
instruction caches: 7 to 9 and 120 to 200 L1I misses when a class is read in the middle of a body.

- **Most requests don't stop the reader** (`turns.tsv`): of 15,936 on `containers`, 11,276 are one template
  instance or substitution asking for another, which costs 22 cycles there.
- **Together they take 3.6% of `containers` and 8.4% of `llvm`.** The plan's limit was 5%, so `llvm` is over it.
- **Asking for several things at once helps:** with four instances a pause, each costs 0.54 to 0.64 as much.
- **Compiling the reader for less code doesn't:** `-O2` is 0.3% to 1.2% slower than `-O3`, `-Os` 4% to 8%.

Evaluating constants and constraints has no prototype. Pauses for it are counted at the price of reading.

## Where the cycles go

Shares of the dispatch slots, 8 a cycle (`slots.md`):

| Work | Cycles a token | Retired | Front end | Loads | Wrong path |
| --- | ---: | ---: | ---: | ---: | ---: |
| Text, 17 C++ units | 30.8 | 30% | **37%** | 13% | 14% |
| Text, `raddbg_main.c` | 20.3 | 34% | 27% | 21% | 11% |
| Reader: declarations | 66.1 | 27% | 29% | **30%** | 11% |
| Reader: template definitions | 56.4 | 36% | **33%** | 15% | 13% |
| Reader: plain bodies | 58.0 | 38% | **28%** | 19% | 12% |

**Front end** is code that wasn't in the instruction caches, and the restart behind a mispredict. In the text pass it costs
11.6 cycles a token. Units with fewer turns between its stages miss less (correlation 0.65), so larger tiles over many small
headers are the first thing to try there (#4961, #5717).

## Memory

- **Live tables:** 8.1 MiB on `containers`, 13.1 on `llvm`, 1.9 and 3.1 of them the tape and the names (`memory.md`). They fit
  L3, not L2. The lookup tables are nearly empty, 1.1 to 1.3 names in a line for five and 1.6 to 3.6 types in a line for
  sixteen, so that 21% to 27% of the live bytes are unused.
- **Fresh pages are dear.** The prototype's sparse tables in 4 KiB pages cost the kernel 5.1 to 6.7 M cycles (`fresh.md`), 10% to
  18% of the reader's time. Packed into 2 MiB pages, the same data should cost about 0.6 and 1.1 M (from `pages.tsv`). So the
  tables need one packed area.
- **The tape is read from L3 the first time:** the text pass writes the whole unit before the reader starts, so 68% to 73% of the
  declaration pass's visits go back 1.7 to 2.8 MiB. Copies of templates stay close: 71% to 95% of their visits are within 48 KiB.
- **Bytes moved** for each instance that the object needs: 129 to 1,017 by copying, 313 to 3,720 by reading again.
- **Page faults** of the text pass: 972 and 1,089 (`../text/results.md`).

## The design's open questions about Zen 5

| Idea | Answer |
| --- | --- |
| Fetch the lines where the next names will be looked for | **No.** 0.7% to 4% slower in 14 of 15 cases (`slots.md`) |
| Filter overload candidates in vectors | **Rarely worth it.** A call has 2.2 to 3.6 candidates in its callee's class or namespace, one in 29% to 69% of calls and more than eight in 2% to 12% (`calls.tsv`) |
| One line and one compare for a lookup | Works, and is in the prototype. Its table must be denser |
| Bodies read after the declarations stay in L2 | No: see the tape above |

## Still not measured

- Choosing overloads, deduction and conversions: 3,611 choices on `containers`, 16,488 on `llvm`, counted at 500 cycles each.
  At 1,000 they would add 1.8 and 8.2 M cycles.
- Finding a class's partial specialization, and setting up its bases and implicit members.
- Constraint checks and constants; emission and the object, whose rows are the plan's.
- The checks that the prototype leaves out, and what a reader several times its size (75 KB of code) does to the L1I.
- Mapping a header image.

## How it was measured

On the 9700X, under the machine's lock, at eight code placements with 9 or 11 rounds each; the counters ran all the time.
`time.sh` runs the parts. It puts two uncounted runs between the text's processes and the reader's: without them the
kernel had no free 2 MiB pages for the next reader, whose first pass then took 111 cycles a token instead of 66.

```sh
budget/build.sh OUT 528 1056 1584 2112 2640 3168 3696
exclusive.sh budget/time.sh pause PAD       # and split PAD, fresh PAD, pages
budget/pauses.py budget-pause-*.txt > budget/pauses.md        # split.py > slots.md, fresh.py > fresh.md
budget/turns.py UNIT FACTS ... > budget/turns.tsv             # needed.py > needed.tsv
X0_TRACE=TRACE OUT/trace-tape time TAPE KEY HEADERS_KEY cold; OUT/revisits TRACE ... > budget/revisits.tsv
budget/memory.py > budget/memory.md; budget/budget.py > budget/budget.md
```
