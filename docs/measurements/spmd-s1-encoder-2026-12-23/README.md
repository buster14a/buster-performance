# S1's encoder: vector and mask instructions in `buster-wf-opt` (2026-12-23)

Part of [buster#6125](https://github.com/buster14a/buster/issues/6125). The optimizing path's encoder learns 248 AVX, AVX-512 and mask
instructions, which no pass makes yet. So a compile must take as long as before.

Ryzen 7 9700X (`benchpress`) under `exclusive.sh`, CPU 2. `main` is `e9e6fbd88`, `head` is `af5e9ff18`. Both were built in a cloud
container with clang 23.1.8 and the Zen 5 version's flags, then stripped (`scripts/build1.sh`, `binaries.sha256`).

## Compile time of `buster-wf-opt -O2`

The gate is 1%. `wf_bench --pair` at the guide's eight placements, arms main, head, head, main, three fresh copies of each file, seven
rounds, runs after a run of the same file (`scripts/bal.sh`, `scripts/sum.py`).

| | main | head / main, mean | slowest placement | main's second arm / its first |
| --- | ---: | ---: | ---: | ---: |
| `sqlite3.c` | 45.76 ms | 1.0012 | 1.0058 | 0.9984 |
| Lua, 33 units in one process | 66.26 ms | 1.0005 | 1.0020 | 0.9996 |
| RAD's `radbin_main.c` | 34.10 ms | 1.0007 | 1.0026 | 1.0000 |
| RAD's `lnk.c` | 48.63 ms | 0.9996 | 1.0016 | 1.0008 |

Head runs 0.02% to 0.05% more user instructions (`counters.txt`). `compile-time.txt` has each copy's median, `pair-raw.tar.xz` every run.

**The first version was 4.4% slower on Lua,** at every placement (`compile-time-own-buffer.txt`). It gave the encoder a buffer of 16 MB
that no ordinary function touches. But the buffer lay between two arrays that every unit touches, so each unit had one more huge page to
clear. Now the buffer is the room of four arrays that are only written later.

## The encoder alone

User cycles of a pass over a stream, warm, by difference of 1,100 and 100 passes, five times an arm in turn (`scripts/enc.sh`,
`enc.txt`).

| Stream | Arm | Cycles a pass | An instruction | To main |
| --- | --- | ---: | ---: | ---: |
| SQLite's, 166,204 scalar ones | main | 1,519,655 | 9.14 | |
| | head | 1,554,886 | 9.36 | 1.023 |
| | head, scanning after the loop | 1,593,148 | 9.59 | 1.048 |
| 59,520 vector ones, each of the 248 | head | 710,476 | 11.94 | |

What head adds to the scalar stream is a scan for vector instructions. The stream has 2.7 MB, more than the L2 cache, so the scan waits
for memory. In a compile the ops were just written. In the cloud container (an Intel Xeon) scanning after the loop had looked faster,
4% over main against 14%. Here it isn't, so the scan stays first.

## Small units spend most of their time clearing huge pages, on `main` too

`main`'s compiler as it is, and with huge pages turned off for its process (`scripts/nothp.c`, `scripts/thp.sh`, `thp.txt`; medians of
three times five runs).

| `-O2` | User + kernel cycles | Without huge pages | Ratio |
| --- | ---: | ---: | ---: |
| Lua, 33 units in one process | 137 M + 233 M | 125 M + 51 M | 0.48 |
| Lua's `lapi.c` alone | 8.1 M + 10.6 M | 8.6 M + 4.4 M | 0.69 |
| `sqlite3.c` | 228 M + 25 M | 229 M + 22 M | 0.99 |
| `radbin_main.c` | 154 M + 32 M | 156 M + 30 M | 1.00 |

The optimizing path maps its arenas for each unit and unmaps them after it, and asks for huge pages in all of them. A small unit touches
the start of each of their arrays.

## Other checks in this record

- `scripts/mutate.py` plants mistakes in the encoder's tables and code and runs its self-test: 129 of 129 caught on `af5e9ff18` (seed 3).
- `scripts/objs.sh` compiles SQLite (`-O1`, `-O2`, `-march=x86-64-v3` and `-v4`), Lua's 33 units, RAD's five programs and musl's
  1,355 units with each arm. 1,396 of 1,397 objects are the same, and `lnk.o` differs in the time of day that it holds.
- `scripts/fdiff.sh` and `allfuncs.py` compare machine code with addresses masked: the encoder's functions of `main` are unchanged.
