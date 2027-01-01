# The counting program behind the design

It lowers the recorded function bodies of a compile with the passes of [part 1](../part-1.md), counts instructions, mispredictions and cycles of each pass with `rdpmc`, and compares
its micro-ops with today's. It is a test program: nothing in the compiler uses it, and the values of names come from a recording.

| file | what it is |
| --- | --- |
| `stream4.h` | tables, the stream pass, the rounds |
| `vpass.h` | leaves, calls and contexts |
| `pipe4.c` | places and registers, split by kind, the order of the kernels, press, the main program |
| `k3.h`, `k2.h`, `kbin.h` | the kernels |
| `ctl.h` | jumps and labels: by a stack (`pc_walk`) and by lists (`pc_bulk`); the names pass |
| `cmp3.h` | compares the micro-ops statement by statement with today's |
| `ref.h` | a plain recursive parser, which the operators, operands and their order were checked against |
| `hooks.patch`, `record.sh` | make the recordings from a scratch copy of buster's `main` at `9d4cb47a9` |
| `causes.py` | sorts the operators that leave the kernels by cause, from `pipe4`'s output in `NAME.out` |
| `budget.py` | the arithmetic of [`whole.md`](../whole.md)'s budget |

```sh
./record.sh SCRATCH_TREE sqlite3 -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION sqlite3.c -o /dev/shm/x.o
./build.sh BUSTER_TREE
taskset -c 5 ./pipe4 sqlite3 6144 first   # the first pass of a fresh process: the experiment for the 9700X
taskset -c 5 ./pipe4 sqlite3 6144         # a second pass counted, a third compared with today's micro-ops
```

Counted on a Ryzen 9 7940HS (Zen 4) on 1 January 2027, 6,144 tokens a chunk, second pass, instructions / mispredictions a thousand body tokens:

| pass | `sqlite3.c` | `lnk.c` | `raddbg_main.c` |
| --- | ---: | ---: | ---: |
| stream | 5.43 / 0.2 | 5.44 / 0.3 | 5.44 / 0.2 |
| leaves | 1.70 / 0.8 | 1.52 / 0.9 | 1.48 / 0.9 |
| rounds | 7.35 / 1.8 | 8.42 / 2.3 | 8.80 / 2.2 |
| calls | 2.89 / 5.8 | 2.75 / 7.1 | 2.57 / 5.0 |
| places, contexts, registers | 9.92 / 11.4 | 9.59 / 10.3 | 9.55 / 7.7 |
| split by kind | 4.09 / 0.5 | 3.99 / 0.4 | 4.03 / 0.4 |
| kernels | 10.63 / 16.6 | 10.35 / 16.8 | 10.40 / 14.0 |
| press | 1.43 / 0.5 | 1.43 / 0.4 | 1.44 / 0.4 |
| **sum** | **43.4 / 37.5** | **43.5 / 38.5** | **43.7 / 30.7** |
| statements without an operator that leaves, and the same micro-ops in | 36,603, 99.2% | 11,671, 95.9% | 23,364, 91.6% |

The first pass of a fresh process needs the same: 43.4 / 37.4 on `sqlite3.c`.
