# The counting program behind the design, and the handover to today's functions

It lowers the recorded function bodies of a compile with the passes of [part 1](../part-1.md), counts instructions, mispredictions and cycles of each pass with `rdpmc`, and compares
its micro-ops with today's. It is a test program: nothing in the compiler uses it, and the values of names come from a recording.

| file | what it is |
| --- | --- |
| `stream4.h` | tables, the stream pass, the rounds |
| `marks.h` | what declarations, labels and lists drop and where they separate; `EXTRA=-DCAUSES` prints its sections and what goes to the plain walk |
| `vpass.h` | leaves, calls and contexts |
| `pipe4.c` | places and registers, split by kind, the order of the kernels, press, the main program |
| `k3.h`, `k2.h`, `kbin.h` | the kernels |
| `ctl.h` | the tokens that matter for jumps; jumps and labels by a stack (`pc_walk`); the names pass; scopes and slots of locals (`pn_places`) |
| `ctl3.h` | jumps and labels by lists ([part 2](../part-2.md)), and the comparison with today's, function by function |
| `decl.c` | a program of its own: local declarations by lists ([part 2](../part-2.md)), compared with the types and places that today's compiler gives the names |
| `cmp3.h` | compares the micro-ops with today's, statement by statement and, with the handover, over whole functions |
| `leave.h`, `leave_call.h` | the handover ([RESULT-2](../RESULT-2.md)): an operator that leaves its kernel is lowered by today's function, in its own row or a side buffer |
| `leave_full.h` | calls of the rarest forms: the body of buster's `wf_emit_call_full_cold`, changed to take operands that are already lowered |
| `engine.c`, `lib.sh` | today's compiler as a library, `engine.so`: it compiles the source and hands over its tables |
| `wfr.h` | reads the recordings |
| `args/` | the arguments of each compile, one a line, with `SQLITE`, `RADDEBUGGER` and `CLANG` for the places of the sources and of clang's headers |
| `compare.sh`, `differ.sh` | whole functions against today's micro-ops, and examples of what differs |
| `time.sh`, `kinds.sh`, `evaluate.py` | the runs of RESULT-2 and their medians |
| `prof.sh` | samples only the chain with `perf` |
| `ref.h` | a plain recursive parser, which the operators, operands and their order were checked against |
| `hooks.patch`, `record.sh` | make the recordings from a scratch copy of buster's `main` at `9d4cb47a9` |
| `causes.py` | sorts the operators that leave the kernels by cause, from `pipe4`'s output in `NAME.out` |
| `budget.py` | the arithmetic of [`whole.md`](../whole.md)'s budget |
| `limits/` | what the chain needs at least on Zen 4 and Zen 5, instruction by instruction with the costs from uops.info, and the same for today's vector functions: `run.sh`, its output `result.txt`, from before the marks had a pass |

```sh
./record.sh SCRATCH_TREE sqlite3 -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION sqlite3.c -o /dev/shm/x.o
./build.sh BUSTER_TREE
taskset -c 5 ./pipe4 sqlite3 6144 first   # the first pass of a fresh process: the experiment for the 9700X
taskset -c 5 ./pipe4 sqlite3 6144         # a second pass counted, a third compared with today's micro-ops
./lib.sh BUSTER_TREE                      # the handover: engine.so, then NAME.args beside it with this machine's paths
sed "s|^SQLITE/|$HOME/sqlite/|" args/sqlite3.args > sqlite3.args
ENGINE=$PWD taskset -c 5 ./pipe4 sqlite3 6144 first
KINDT=1 ENGINE=$PWD taskset -c 5 ./pipe4 sqlite3 6144 first   # what each kind takes
./compare.sh BUSTER_TREE sqlite3 lnk raddbg
./time.sh 2 OUT 11 sqlite3 raddbg lnk; ./kinds.sh 2 OUT_KINDS; python3 evaluate.py OUT OUT_KINDS
taskset -c 5 ./decl sqlite3 6144          # local declarations; EXTRA=-DDECLS ./build.sh TREE puts the stream pass's share for them into pipe4
```

The engine must be built from the checkout that made the recordings, and compile the same source with the same arguments; `pipe4` checks the numbers of names and types. Without `ENGINE` the program is the one of RESULT-1.

Counted without the handover on a Ryzen 9 7940HS (Zen 4) on 1 January 2027, 6,144 tokens a chunk, second pass, instructions / mispredictions a thousand body tokens:

| pass | `sqlite3.c` | `lnk.c` | `raddbg_main.c` |
| --- | ---: | ---: | ---: |
| stream | 5.43 / 0.2 | 5.44 / 0.2 | 5.44 / 0.2 |
| leaves | 1.70 / 0.8 | 1.52 / 1.0 | 1.48 / 0.9 |
| rounds | 6.79 / 1.8 | 7.78 / 2.3 | 8.13 / 2.2 |
| calls | 2.89 / 5.6 | 2.75 / 6.9 | 2.57 / 5.2 |
| places, contexts, registers | 9.21 / 3.4 | 8.93 / 3.1 | 8.81 / 3.3 |
| split by kind | 2.43 / 0.5 | 2.36 / 0.4 | 2.39 / 0.5 |
| kernels | 10.53 / 13.5 | 10.20 / 12.6 | 10.29 / 11.7 |
| press | 1.43 / 0.4 | 1.43 / 0.4 | 1.44 / 0.4 |
| **sum** | **40.4 / 26.0** | **40.4 / 26.9** | **40.5 / 24.3** |
| cycles a body token here, median of five runs | 20.1 | 20.0 | 20.6 |
| the same before version 5 | 42.5, 22.7 cycles | 42.5, 22.7 cycles | 42.7, 23.8 cycles |
| statements without an operator that leaves, and the same micro-ops in | 36,603, 99.3% | 11,671, 95.9% | 23,364, 91.6% |

The first pass of a fresh process needs the same instructions, and 30 / 28 / 24 mispredictions.

Jumps and labels by lists: 9.08 / 5.7, 7.04 / 6.3 and 5.42 / 5.8, the same as today's in 1,190 of 1,195, 736 of 747 and 908 of 1,050 functions. By a stack: 4.29 / 57.6, 3.44 / 29.0, 2.85 / 24.7.

Marks: 6.77 / 10.8, 7.78 / 22.6 and 8.15 / 17.5, in 2.36, 2.89 and 2.98 cycles; `pipe4` prints them on a line of their own and sums them up in the line "WITH THE MARKS".

Names: 2.26 / 10.0, 2.05 / 7.4 and 1.74 / 3.8; scopes and slots 0.77 / 0.6, 1.37 / 1.2 and 1.65 / 1.2. Of 53,273, 46,922 and 106,172 uses of locals none finds another declaration than today's compiler.

Local declarations, without the stream's 0.71: 4.59, 5.58 and 5.32 instructions a body token, 279, 247 and 271 a local; 0.13, 0.09 and 0.09 mispredictions a local (up to 0.18 in other runs). Same type and place as today: 99.45%, 98.86%
and 98.65% of the 98.5%, 89.7% and 88.1% of the locals that it handles. Functions longer than 6,144 tokens are left out there.

The recordings that `decl` reads (`.loc`) hold for each function how many registers and how much of the frame are taken when its body starts, and for each token the value that today's compiler binds to the name declared there.

Two programs that weren't looked at while the passes were written, 6,144 tokens a chunk: SQLite's `shell.c` (149,341 body tokens) and `radbin_main.c` (309,838).

| | `shell.c` | `radbin_main.c` |
| --- | ---: | ---: |
| chain, instructions / mispredictions / cycles here | 41.8 / 27 / 19.4 | 38.5 / 28 / 18.5 |
| statements without an operator that leaves, and the same micro-ops in | 7,435, 98.9% | 7,422, 92.5% |
| operators that leave, a body token | 0.052 | 0.092 |
| the same jumps and labels | 248 of 248 functions | 227 of 234 |
| uses of locals bound to another declaration than today | 0 of 13,004 | 0 of 30,187 |
| locals with the same type and place | 99.77% of 1,725 | 99.12% of 3,084 |
