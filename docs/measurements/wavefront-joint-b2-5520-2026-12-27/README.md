# Choosing instructions and registers together in B2 (buster#5520)

**Don't build this.** A backend that chooses instruction forms and registers together, one bounded region at a time, compiles slower than K-Match
with K-RA and makes slower and larger programs. Its output is correct. Nothing in buster changed.

| Against main at `e03e5b4b8`, on the 9700X | Prototype |
| --- | ---: |
| Compiling at `-O2`, eight corpora at eight placements | **+0.6% to +15.2%** (SQLite +13.6%, RAD Debugger +15.2%) |
| Running six programs, equal weights, eight layouts | **+4.8% ±0.2** cycles, +9.5% instructions |
| Machine code of SQLite, `lvm.c` and RAD Debugger | **+11.8%, +8.7% and +5.5%** |

± is a 95% interval over the layouts. Compile times are wall time, run times user cycles.

## What was tried

`joint` walks a function backwards in regions of up to 32 IR rows. It knows where the code behind needs each value, picks the form of an
instruction from what is free there, and writes allocated machine operations at once. No virtual operations and no separate allocation exist
outside the checker's records. Blocks agree on places by the first request; edge moves repair the rest. Liveness, the encoder and the checker are main's.

`blind` is the control: the same regions and registers, but it picks an integer operation's form without looking at the registers.

## Why it loses

**Blocks don't agree on where a value lives.** Each block chooses for itself, so values move on edges. K-RA gives a value
one place for its whole life and has a ninth of those moves. Other region lengths than 32 weren't tried.

| SQLite, 2,544 functions | Bytes | Edge moves | Spills and reloads, edges included |
| --- | ---: | ---: | ---: |
| main | 847,694 | 3,000 | 14,082 |
| `local`: the first request decides, nothing is remembered | +90.0% | 127,773 | 111,140 |
| `hinted`: a value prefers the place it had | +128.2% | 171,530 | 149,489 |
| `sticky`: only where the successor asks for nothing | +39.0% | 62,066 | 55,304 |
| `lease`: a value keeps its slot until its definition | +27.3% | 46,068 | 39,288 |
| `hard`: and edges ask for it there | +14.5% | 28,848 | 28,675 |
| `value`: a write to a variable ends that | +11.8% | 26,917 | 24,863 |
| **`joint`**: and compares whole integer operations | **+11.8%** | 26,900 | 24,846 |
| `blind` | +11.9% | 26,918 | 24,993 |

`sqlite3VdbeExec` alone goes from 122 edge moves to 3,026 and from 40,970 bytes to 56,127. Every step that helped made places more global.

**Choosing the form together gains nothing.** `joint` is within 0.1% of `blind` in size, and +0.3% ±0.3 in cycles. In Lua's `arithmetic` it's
7.6% ±1.2 slower than `blind`, with 174% more mispredicted branches than main. Nobody looked into why.

## Compile time

[All cells](results/sweep.md), by `wf_bench --sweep`, with 25 rounds and up to 4 copies a build. The gate is 1%.

| sqlite3 | shell | lua33 | musl1336 | ctest220 | raddbg | radbin | lnk |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| +13.6% | +10.0% | +2.0% | +2.0% | +0.6% | +15.2% | +11.4% | +14.2% |

It wasn't profiled. More code to encode, 4,107 stubs on edges where main has one, and 41% more arena bytes over SQLite's functions are candidates, not findings.

## Run time

| program | joint / main cycles | layouts' range | joint / blind cycles | instructions joint/main | branches | misses |
| --- | --- | --- | --- | --- | --- | --- |
| speedtest1 | +10.2% ±0.5 | +9.3% to +11.7% | -0.6% ±0.6 | +16.0% | +5.3% | +0.1% |
| Lua arithmetic | +12.3% ±1.4 | +10.0% to +15.1% | +7.6% ±1.2 | +19.5% | +20.7% | +174.0% |
| Lua calls | +9.9% ±0.6 | +8.7% to +10.5% | +0.3% ±0.5 | +9.4% | +14.1% | +0.2% |
| Lua closures | +2.9% ±1.5 | +0.2% to +5.9% | -0.4% ±0.6 | +7.8% | +7.7% | -1.1% |
| Lua strings | +6.2% ±1.4 | +4.0% to +8.8% | +0.1% ±1.6 | +11.4% | +2.9% | +4.2% |
| Lua tables | +2.9% ±1.9 | +0.1% to +7.0% | -0.6% ±0.8 | +11.3% | +7.8% | -0.3% |
| bzip2 | +4.5% ±1.2 | +2.6% to +6.6% | +0.9% ±0.6 | +11.7% | +1.5% | +0.4% |
| zlib | +2.3% ±0.8 | +0.5% to +3.5% | +0.4% ±0.8 | +7.4% | +38.4% | -0.2% |
| radbin | +2.5% ±0.9 | +0.5% to +4.2% | +0.2% ±0.7 | +5.9% | +3.6% | -2.7% |
| radlink | +3.0% ±0.8 | +1.5% to +4.5% | -0.2% ±0.5 | +4.7% | +3.1% | +3.9% |
| **Lua, five scripts** | +6.8% ±0.5 | +5.4% to +7.4% | +1.4% ±0.4 | +11.8% | +10.5% | +23.1% |
| **six programs, equal weights** | +4.8% ±0.2 | +4.6% to +5.3% | +0.3% ±0.3 | +9.5% | +9.7% | +3.8% |

Eight layouts, six rounds each, one hold of 25 s a layout. All 1,440 outputs equal those of Clang's build. zlib's 38% more branches are probably
jumps through edge stubs.

## Is it correct?

- **B2's checker accepts all 6,031 functions**, and equal code comes out with and without its records, also under ASan and UBSan.
- **All 41,868 generated functions** give the IR's results, as operations and as native code, over 3.2 million inputs.
- **Both backends got the same input:** the IR of all 3,819 functions of the six programs is byte-identical. 3,818 were lowered directly. The one
  exception calls `setjmp`, and main's path compiles it. Functions with vectors over 16 bytes or masks would take main's path too.
- **The checker rejects planted mistakes in its code:** 26,252 of 26,560 in SQLite and 12,711 of 12,747 in `lvm.c`. The others change nothing.
- **`--exec --every-fault` fails**: no test input notices 282 of
  4,704 dropped edge moves and 8 of 7,865 wrong immediates. On main it notices all. Whether each of the 290 is harmless wasn't shown.
- **One self-test fails:** a fixture for ties expects a copy that the prototype doesn't need.

One failure in that run is main's own: "dropped spill store" in `over_random_108_beside`. The store is of a division's unused result, so the
checker is right to accept its loss and the test was too strict.

## State

The question is answered and the claim on #5520 is released. [RECOVERY.md](RECOVERY.md) says how the lost session's work came back and what is
missing. [REPRODUCE.md](REPRODUCE.md) has the commands, `kit` the code, and `kit/stages` the earlier variants.

The compile times are the lost session's own run. The run times are new, from its executables; [its pilot](results/pilot.tsv) had two rounds
of one layout and says the same.
