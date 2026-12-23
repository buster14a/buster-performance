# X0.5: the budget with measured rates

**With checking on, the `containers` unit should take about 10.6 ms and LLVM's headers about 19.7 ms** on one 9700X core. The
plan said 8.5 and 16.0. `--unchecked` comes to 5.3 and 6.7 ms, and a header image to 1.4 and 0.5 ms. About 81% of the default
budget now rests on measured rates; before X0 it was 34%.

**Corrected on 2026-12-23:** the first version (commit `598b34146e`) had 10.4 and 19.0 ms, and pauses at 3.6% and 8.4%. All
timings here were repeated with the prototype as corrected in [`../templates`](../templates), and with the same uncounted run in
front of every measured one.

For scale: `clang -fsyntax-only` takes 244 and 589 ms on the same files, `clang -O0 -c` 281 and 634 ms.

M cycles of one core at 5.46 GHz, cold process ([`budget.py`](budget.py) has each number's source):

| Row | Basis | Containers, default | `--unchecked` | LLVM headers, default | `--unchecked` |
| --- | --- | ---: | ---: | ---: | ---: |
| Text to tape | measured | 12.9 | 12.9 | 21.7 | 21.7 |
| Files and start-up | measured | 4.7 | 4.7 | 6.5 | 6.5 |
| Index | estimate | 0 | 0.6 | 0 | 0.7 |
| Declarations | measured | 14.5 | 2.6 | 24.1 | 3.5 |
| Template definitions | measured | 8.3 | 0.7 | 9.8 | 0.2 |
| Plain bodies | measured | 0.8 | 0.1 | 5.8 | 0.1 |
| Instances copied from the template tape | measured | 1.6 | 0.8 | 4.5 | 0.3 |
| Pauses | measured | 2.4 | 1.2 | 10.5 | 0.9 |
| Fresh memory for the tables | estimate | 0.6 | 0.4 | 1.1 | 0.7 |
| Arguments substituted into declarations | measured | 1.6 | 0.7 | 4.8 | 0.3 |
| Overloads chosen, conversions | estimate | 1.6 | 0.3 | 8.0 | 0.2 |
| Classes made: finding the specialization, setting up | estimate | 1.5 | 0.7 | 7.1 | 0.6 |
| Constraint checks | estimate | 5.1 | 1.0 | 0.7 | 0 |
| Constants evaluated | estimate | 0.6 | 0.3 | 2.4 | 0.3 |
| Emission | estimate | 0.7 | 0.7 | 0.1 | 0.1 |
| Object | estimate | 1.2 | 1.2 | 0.4 | 0.4 |
| **Measured rows** | | **46.9** (42 to 64) | **23.6** (19 to 29) | **87.6** (77 to 122) | **33.6** (27 to 39) |
| **Estimated rows** | | **11.3** (6 to 33) | **5.1** (3 to 14) | **19.8** (11 to 47) | **3.0** (2 to 9) |
| **Total** | | **58.1** (48 to 97) | **28.8** (22 to 43) | **107.4** (88 to 170) | **36.5** (29 to 48) |
| **Time** | | **10.6 ms** (8.8 to 17.7) | **5.3 ms** (4.1 to 7.9) | **19.7 ms** (16.0 to 31.1) | **6.7 ms** (5.3 to 8.8) |
| The plan's total | | 46.2 = 8.5 ms | 24.1 = 4.4 ms | 87.4 = 16.0 ms | 32.2 = 5.9 ms |
| Pauses, of the total | | 4.2% | 4.1% | 9.7% | 2.6% |

"Measured" means that the rate was measured, on a prototype where there is no other code yet. **Fresh memory is an estimate:** it applies `pages.tsv`, which times the pages alone,
to the prototype's live bytes. No packed reader was run. The prototype's reader leaves out
checks that a real one makes (access, redeclarations, attributes), so the upper ends allow half as much again for its rows.

With a header image, only the unit's own work is left:

| Row | Basis | Containers | LLVM headers |
| --- | --- | ---: | ---: |
| Start-up | measured | 0.62 | 0.62 |
| Checking each header with statx | measured | 0.58 | 0.79 |
| Mapping the image | estimate | 0.20 | 0.20 |
| Instances copied from the template tape | measured | 1.07 | 0.19 |
| Pauses | measured | 1.00 | 0.13 |
| Arguments substituted into declarations | measured | 0.59 | 0.04 |
| Overloads chosen, conversions | estimate | 0.21 | 0.03 |
| Classes made: finding the specialization, setting up | estimate | 0.61 | 0.08 |
| Constraint checks | estimate | 0.84 | 0.00 |
| Constants evaluated | estimate | 0.22 | 0.04 |
| Emission | estimate | 0.70 | 0.10 |
| Object | estimate | 1.20 | 0.40 |
| **Total** | | **7.8 = 1.4 ms** (1.0 to 2.7) | **2.6 = 0.5 ms** (0.3 to 0.8) |
| The plan's total | | 7.2 = 1.3 ms (0.8 to 2.9) | 3.0 = 0.5 ms (0.4 to 1.0) |

## What moved

- **Reading declarations costs more than the text itself:** 14.5 and 24.1 M cycles against 12.9 and 21.7 M. It takes 66 to 71
  cycles a token, and the guess was 40. Only a header image or `--unchecked` avoids it.
- **Checking everything needs no index pass.** The reader enters each name as it reads the declaration. `--unchecked` needs it.
- **Instances got cheap:** a class costs 420 to 620 cycles to copy, against 2,500 planned for all of its instantiation. What
  is left of it (finding the specialization, setting the class up) is still an estimate.
- **Pauses and memory are new rows.**

## What a pause costs

| What is interrupted, and by what | Cycles a pause |
| --- | ---: |
| Reading, by reading a class | 477 to 630 |
| Reading, by reading another body | 183 to 388 |
| Reading, by copying a class | 215 to 275 |
| Reading, by copying a body | 119 to 216 |
| Copying a class, by copying another | 32 to 95 |

The plan assumed 100. The same bodies and instances were read apart and nested, with equal results (`pauses.md`). Saving the
reader's state costs little, about 95 instructions. The rest is mispredicts and code that has to come back into the
instruction caches: 7 to 9 and 140 to 250 L1I misses when a class is read in the middle of a body.

- **Most requests don't stop the reader** (`turns.tsv`): of 15,936 on `containers`, 11,276 are one template
  instance or substitution asking for another, which costs 32 cycles there.
- **Together they take 4.2% of `containers` and 9.7% of `llvm`.** The plan's limit was 5%, so `llvm` is over it.
- **Asking for several things at once helps:** with four instances a pause, each costs 0.53 to 0.65 as much.
- **Compiling the reader for less code doesn't:** `-O2` is as fast as `-O3`, and `-Os` 3% to 6% slower.

Evaluating constants and constraints has no prototype. Pauses for it are counted at the price of reading.

## Where the cycles go

Shares of the dispatch slots, 8 a cycle (`slots.md`):

| Work | Cycles a token | Retired | Front end | Loads | Wrong path |
| --- | ---: | ---: | ---: | ---: | ---: |
| Text, 17 C++ units | 30.8 | 30% | **38%** | 13% | 14% |
| Text, `raddbg_main.c` | 20.3 | 34% | 27% | 21% | 11% |
| Reader: declarations | 67.3 | 27% | **31%** | 29% | 10% |
| Reader: template definitions | 58.2 | 36% | **35%** | 14% | 13% |
| Reader: plain bodies | 59.7 | 38% | **30%** | 18% | 12% |

**Front end** is code that wasn't in the instruction caches, and the restart behind a mispredict. In the text pass it costs
11.6 cycles a token. Units with fewer turns between its stages miss less (correlation 0.65), so larger tiles over many small
headers are the first thing to try there (#4961, #5717).

## Memory

- **Live tables:** 8.1 MiB on `containers`, 13.1 on `llvm`, 1.9 and 3.1 of them the tape and the names (`memory.md`). They fit
  L3, not L2. The lookup tables are nearly empty, 1.1 to 1.3 names in a line for five and 1.6 to 3.6 types in a line for
  sixteen, so that 21% to 27% of the live bytes are unused.
- **Fresh pages are dear.** The prototype's sparse tables in 4 KiB pages cost the kernel 5.3 to 6.8 M cycles (`fresh.md`), 10% to
  18% of the reader's time. Packed into 2 MiB pages, the same data should cost about 0.6 and 1.1 M (from `pages.tsv`). So the
  tables need one packed area.
- **The tape is read from L3 the first time:** the text pass writes the whole unit before the reader starts, so 68% to 73% of the
  declaration pass's visits go back 1.7 to 2.8 MiB. Copies of templates stay close: 71% to 95% of their visits are within 48 KiB.
- **Bytes moved** for each instance that the object needs: 129 to 1,017 by copying, 313 to 3,720 by reading again.
- **Page faults** of the text pass: 972 and 1,089 (`../text/results.md`).

## The design's open questions about Zen 5

| Idea | Answer |
| --- | --- |
| Fetch the lines where the next names will be looked for | **No.** It gains nothing in declarations (0.999 to 1.017) and costs 2% to 3% in bodies (`slots.md`) |
| Filter overload candidates in vectors | **Rarely worth it.** A call has 2.2 to 3.6 candidates in its callee's class or namespace, one in 29% to 69% of calls and more than eight in 2% to 12% (`calls.tsv`) |
| One line and one compare for a lookup | Works, and is in the prototype. Its table must be denser |
| Bodies read after the declarations stay in L2 | No: see the tape above |

## Still not measured

- Choosing overloads, deduction and conversions: 3,134 choices on `containers`, 15,962 on `llvm` (`choices.tsv`), counted at
  500 cycles each. At 1,000 they would add 1.6 and 8.0 M cycles.
- Finding a class's partial specialization, and setting up its bases and implicit members.
- Constraint checks and constants; emission and the object, whose rows are the plan's.
- The checks that the prototype leaves out, and what a reader several times its size (75 KB of code) does to the L1I.
- Mapping a header image.

## How it was measured

On the 9700X, under the machine's lock, at eight code placements with 9 rounds each; the counters ran all the time. `time.sh`
runs the parts. Every measured run of the reader comes right after the same uncounted one. Whether a process gets 2 MiB pages
for its tables depends on what ran before it: right after the text's processes the reader's first pass took 111 cycles a token
instead of 66, every time, with the same instructions.

```sh
budget/build.sh OUT 528 1056 1584 2112 2640 3168 3696
exclusive.sh budget/time.sh pause PAD       # and split PAD, fresh PAD, pages
budget/pauses.py budget-pause-*.txt > budget/pauses.md        # split.py > slots.md, fresh.py > fresh.md
budget/turns.py UNIT FACTS ... > budget/turns.tsv             # needed.py > needed.tsv
X0_TRACE=TRACE OUT/trace-tape time TAPE KEY HEADERS_KEY cold; OUT/revisits TRACE ... > budget/revisits.tsv
budget/memory.py > budget/memory.md; budget/budget.py > budget/budget.md
```
