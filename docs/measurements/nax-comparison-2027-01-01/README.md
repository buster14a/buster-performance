# nax and buster compared (2027-01-01)

[nax](https://github.com/naxlang/nax) (Apache-2.0, commit `dff57b1b`, v0.8.0) is a language with its own compiler in C: front end, optimizer, register allocator, encoders for x86-64, AArch64 and
RISC-V, and linkers for ELF, Mach-O and PE. buster is `0552739f`. No code of nax's is used here or proposed, only ideas.

The question was what buster can learn from it. nax compiles another language, so the two are compared on eleven small kernels written in both, on nax's own C sources as input for buster, and on nax's linker tests.

## Answer

| | buster | nax |
| --- | --- | --- |
| Machine code made per second, one CPU of the Xeon | **2.8 MB** (`buster-opt -O2` on nax's C) | 0.35 MB (its 46-screen program) |
| Time of the code, 11 kernels, Xeon | 1.34 times nax's | **better on 9 of 11** |
| Code for other processors and systems | x86-64 Linux | **three processors, three systems, each linked by itself** |
| One large program on several cores | one core | **2.6 times as fast on 4 CPUs, the same bytes** |

**What to take over, in this order:**

1. **Five optimizations as one piece of work,** because [they pay together and not alone](#they-pay-together-not-alone): loops whose test is at the end
   ([#6076](https://github.com/buster14a/buster/issues/6076)), division by constants ([#7019](https://github.com/buster14a/buster/issues/7019)), reuse of values and loads
   ([#7029](https://github.com/buster14a/buster/issues/7029), [#7063](https://github.com/buster14a/buster/issues/7063)), conditional moves
   ([#7020](https://github.com/buster14a/buster/issues/7020)) with `lea` for small multiplications ([#7032](https://github.com/buster14a/buster/issues/7032)), and invariant values out of loops
   ([#7030](https://github.com/buster14a/buster/issues/7030)). All are open and unclaimed.
2. **What nax's C sources showed:** [three gaps in buster](#nax-as-input-for-buster).
3. **For compiling one unit on several cores** ([#5226](https://github.com/buster14a/buster/issues/5226)): [an order that the threads can't change](#one-program-on-several-cores).

**What not to take over:** nax's branch threading, instruction scheduling and address folding changed none of the eleven kernels.

## Generated code

Eleven kernels, [`k.c`](kernels/k.c) and [`kx.x`](kernels/kx.x), one function each. They are small loops, so they show what an optimization can do and not what it does for a whole program.

On the **9700X**, `buster-opt -O2` takes 1.57 times as long as clang's scalar code (geometric mean, [table](results/kernels-9700x.txt)):

| Kernel | `buster-cc` | `buster-opt -O2` | clang `-O2`, scalar | What is missing |
| --- | ---: | ---: | ---: | --- |
| `digits`, `x / 10` and `x % 10` | 0.184 s | 0.181 | 0.035 | division by a constant, twice |
| `common`, `(a[i]+a[i-1])` three times | 0.211 | 0.116 | 0.049 | six loads instead of two |
| `matmul` | 0.120 | 0.041 | 0.019 | not examined |
| `collatz` | 0.152 | **0.168** | 0.092 | loop layout, conditional move, `lea` |
| `sort`, insertion | 0.232 | 0.136 | 0.075 | `a[j]` loaded twice, loop layout |
| `sieve` | 0.116 | **0.117** | 0.076 | loop layout |
| `advance`, n-body | 0.965 | 0.181 | 0.122 | loads not reused |
| `fib`, `scale`, `fnv` | | | | within 5% of clang |
| `maxsum` | 0.098 | **0.087** | 0.133 | faster than clang's scalar code |

**`-O2` gains nothing over `-O0` in two of them.** In both, buster-opt puts the end of the outer loop between the inner loop's test and its body, so each turn takes two jumps or more.

**Which passes give nax its lead** ([results](results/kernels-xeon.txt), on a Xeon, since nax wasn't run on the 9700X). Each was switched off alone in a copy of nax:

| Pass | Where it shows | Without it |
| --- | --- | --- |
| Division by constants | `digits` | 3.4 times as long |
| Reuse of values and loads | `common`, `sort`, `advance` | 1.7, 1.5, 1.2 |
| Invariant values out of loops | `scale` | 1.17 |
| Conditional moves | `collatz` | 1.17 |
| Branch threading, scheduling, address folding | nowhere | 1.0 |

With the first four off at once, nax is as fast as buster-opt on `digits`, `scale`, `sort` and `advance`, to 5%.

### They pay together, not alone

`collatz` with buster-opt's own instructions, changed by hand ([variants](kernels/layout_variants.s)). Means over four offsets in a cache line, 9700X ([all numbers](results/layout.txt)):

| Change | ms | |
| --- | ---: | ---: |
| none | 35.7 | |
| `lea` for `x * 3 + 1` alone | 35.7 | 1.00 |
| test at the loop's end alone | 34.1 | 1.05 |
| test at the end and a conditional move | 33.1 | 1.08 |
| **all three** | **20.6** | **1.73** |

Tested one at a time, each of these would be rejected, as [an earlier pilot](../wavefront-opt-5520-handoff-2026-12-26/PILOTS.md) did with conditional moves (D1, 0.9988). `sieve` gains 1.17 times from the
layout alone. The Xeon shows 1.34 to 1.36 times for the layout in both, so its numbers overstate that part.

## nax as input for buster

nax's compiler, its tests and its runtime with mbedTLS are 725 C files and one of assembly, and buster had never compiled them.

- **715 compile with both drivers, and `--opt-strict` finds no function that falls back to `-O0`** ([buster-cc](results/nax-buster-cc.txt), [buster-opt](results/nax-buster-opt-strict.txt)).
- **The nax that `buster-opt -O2` builds passes the same 372 of its 378 tests as gcc's** and fails the same six, for lack of network, a model file and its package manager. The compiler, the tests and 159 of the
  runtime's 170 objects were buster's ([script](scripts/relink.sh)).
- **With `buster-cc` it's one fewer:** a test that includes a header with an unused `static` function doesn't link, which is a row of [#6456](https://github.com/buster14a/buster/issues/6456). gcc `-O0` does the same.
- **Speed:** 5.5 ms a file with `buster-cc` and 8.6 ms with `buster-opt -O2`, against 92 and 447 ms with clang `-O0` and `-O2` (one process a file, one CPU of the Xeon, clang on every sixth file).

What was refused:

| Files | Why | Issue |
| --- | --- | --- |
| llhttp, Node.js's HTTP parser | a function with more than 512 labels (`buster-cc`) or 1,024 (`buster-opt`) | [#7217](https://github.com/buster14a/buster/issues/7217) |
| 3 of the runtime | nax uses `_Atomic` only where `__clang__` is defined. buster doesn't define it, but its `<stdatomic.h>` refuses plain objects, as clang's does | [#7218](https://github.com/buster14a/buster/issues/7218) |
| 6: `mov %%rbp, %0` three times, `rep movsb`, `cpuid`, a `mulq` loop | inline assembly outside buster's list | [#6957](https://github.com/buster14a/buster/issues/6957) |

An output file that can't be written gives `wavefront compile failed (e.c): memory/io`, without the file's name ([#7219](https://github.com/buster14a/buster/issues/7219)).

## The linkers

nax's tests build small ELF objects by hand. 34 of those x86-64 links were recorded and repeated with `buster-ld`, lld and GNU ld ([results](results/linker-cases.txt)). Only the exit status was compared.

`buster-ld` refuses nine inputs that both others link. It names the reason each time, and none came from a real compiler: `.eh_frame` records without a `z` augmentation (five), relocations without addends, an IFUNC
without glibc's start, a relocation in a section without contents, and a PC-relative reference to an undefined weak symbol in a PIE. Nothing was filed for them.

## One program on several cores

nax inlines and compiles all functions of a program side by side. The result doesn't depend on the threads, by three rules (`src/inline.c`, `src/parallel.h`):

1. **Each function has a turn,** fixed before the threads start: one level of the call graph after the other, callees first.
2. **A function sees only what has an earlier turn.** It waits for that, and treats everything else as unknown, even if it's already there.
3. **Names and errors go into a copy** that belongs to the function, and are joined in the order of the functions.

Its 46-screen program takes 11.2 s on one CPU, 7.0 on two and 4.2 on four, with the same bytes each time. That is the contract [#5226](https://github.com/buster14a/buster/issues/5226) asks for, without its
step of checking results again and repeating stale ones.

## Not done

- **nax's passes on a whole program.** The pass table rests on the kernels alone.
- **`buster-ld` on programs that nax compiled.** 42 links were recorded, but not run.
- **Inlining by call site.** nax scores each call (a constant that decides a branch, a loop, a path that ends in a panic), where buster decides once for each function. Whether that helps C programs wasn't measured.
