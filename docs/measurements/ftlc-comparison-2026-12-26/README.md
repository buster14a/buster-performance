# ftlc and buster compared (2026-12-26)

[ftlc](https://github.com/rysana-os/ftlc) is a C23 and C++23 compiler that came out on 2026-12-25: 258,000 lines of C++ in one static binary, with its own C and C++
libraries. This record compares it with buster's wavefront compiler: how fast each compiles, how fast their code runs, what each accepts, and what
buster can take over. ftlc's code isn't used, only its ideas.

## Answer

**buster compiles far faster in far less memory, and it works with existing objects and libraries. ftlc's optimized code is faster, it accepts more C, and its
errors are better.**

| | buster | ftlc | Better |
| --- | --- | --- | --- |
| SQLite and its test program, source to static executable, one Zen 5 core | 14.5 ms, optimized 41.8 ms | 122 ms, optimized 716 ms | **buster, 8.4 and 17 times** |
| Memory for that | 22 MiB, optimized 46 MiB | 161 MiB, optimized 193 MiB | **buster, 4 to 7 times** |
| Code of `-O0`, cycles over clang -O2's: speedtest1, Lua | 1.80, 1.95 | 2.13, 2.35 | **buster** |
| Optimized code, the same | 1.24, 1.37 | 0.99, 0.86 | **ftlc** |
| 19 array loops, time over clang -O3's for znver5 | 21 | 2.3 | **ftlc, 9 times** |
| GCC's 1,644 execution tests that gcc and clang pass, as they are | 1,047 pass, 594 refused | 1,561 pass, 83 refused | **ftlc** |
| 71 units that break a C17 constraint, refused | 22 | 59 | **ftlc** |
| clang's error lines in 220 programs with up to 3 mistakes each | 7% | 83% | **ftlc** |
| 212 of buster's own value fixtures, clang's output | 211 | 134 | **buster** (its own tests) |
| 605 random programs (Csmith) | all right | all right | even |
| Prebuilt objects, `.a`, `.so`, function pointers as addresses | yes | no | **buster** |
| C++23, C23, other targets | no | yes, targets experimental | **ftlc** |

**What to take over, in this order:**

1. **An error's line, and all errors of a unit** ([#6533](https://github.com/buster14a/buster/issues/6533), new). 476 of buster's 526 error messages in its own test units name no line, and only the first error is reported.
   ftlc carries positions with every token. buster doesn't need to: when a unit fails, its driver can compile prefixes of it and find the shortest one with the same
   message. A prototype outside the compiler gets 64% of clang's error lines that way (75% within a line), where buster has 7% today and ftlc 83%. Correct code pays nothing.
2. **The library builtins** ([#5565](https://github.com/buster14a/buster/issues/5565)). With `__builtin_abort`, `__builtin_memcpy` and the like mapped to the library's functions, buster
   refuses 79 of GCC's 1,563 tests of C99 and later, and 514 without that.
3. **A jump of its own for each `goto *`** ([#6534](https://github.com/buster14a/buster/issues/6534), new). In optimized code all of a function's `goto *` share one indirect jump: Lua's interpreter loop has 77 jumps that lead to
   it. ftlc has 79 indirect ones there, clang 46. With these jumps patched in buster's object, Lua's scripts take
   1.7% ±0.6 fewer cycles.
4. **Frames without `%rbp`** ([#5772](https://github.com/buster14a/buster/issues/5772)). They cost clang 0.9% on speedtest1 and 3.3% on Lua, and ftlc 6.8% and 10.2% with what it leaves out in such functions.
5. **Vectorized loops** ([#6091](https://github.com/buster14a/buster/issues/6091)). By far the largest gap in generated code, but only on array loops.
6. **Values computed once, and live ranges that split.** Each is worth 3.3% to 3.5% of ftlc's cycles on speedtest1 and under 1% on Lua.

[Below](#what-buster-can-take-over) is the full list, with what isn't worth taking over.

## What was compared

| | Revision, flags |
| --- | --- |
| ftlc 0.4.24 | `2233c5577e30965c7735b2ea15bb3e5c34c0a0a5`, built from its source with g++ 14 and then with itself, twice. The two results are equal and have the published SHA-256 `7244508f…9aa7c`. `-O1`, `-O2` and `-O3` give the same program |
| buster | `f7c7ae06`: `buster-wf-cc` (`-O0`), `buster-wf-opt -O2` and `buster-ld`, the Zen 5 version, built with clang 23.1.8 and the release flags |
| References | clang 23.1.8, gcc 14 |
| Programs | SQLite 3.53.2 with speedtest1 (`--size 25 --verify --testset main`), Lua 5.4.8 and buster's five scripts, `tests/wavefront/opt_bench`'s two loop suites |
| Timing | Ryzen 7 9700X, CPU 2, one hold of its lock a run, each under 2 minutes, arms interleaved. User cycles by the kernel's counters |
| Correctness | A cloud container |

- **Same target:** x86-64's baseline for all, unless a row says otherwise. ftlc's default is Haswell. `-march=znver5` only allows it more instructions.
- **Same work:** both make a static executable from C source on one thread (`-j1`). buster's time has its linking of glibc. ftlc compiles its own C library into the program,
  and has the machine code of common functions ready.
- **Same results:** all 65 executables of speedtest1 and Lua print the same. The first loop suite's results are equal bit for bit in all arms.
- **ftlc ran without a network and without the home folder** (`scripts/sandbox.sh`). It is a third party's program.

## Compile time

[results/compile-time.txt](results/compile-time.txt). Milliseconds, medians of 15 rounds (clang and gcc at `-O2`: 3 to 5).

| | ftlc -O0 | ftlc -O3 | buster -O0 | buster -O2 | clang -O0 | clang -O2 | gcc -O2 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| SQLite, one core | 122.2 | 716.1 | **14.5** | **41.8** | 578.8 | 8,292 | 14,166 |
| Lua, 33 units, one core | 45.4 | 212.9 | **31.6** | **46.1** | 590.6 | 2,048 | 3,239 |
| Lua, all units in one command | | | **11.3** | | | | |
| "hello", one core | 1.54 | **1.35** | 2.41 | 2.29 | 22.9 | | |
| SQLite, all 8 cores | 71.8 | 172.7 | **14.1** | **41.1** | 549.6 | | |
| Lua, all 8 cores | 33.9 | 72.5 | **11.3** | **14.7** | 134.4 | 449.7 | 823.6 |

- **buster on one core beats ftlc on eight,** on both programs and at both levels.
- **ftlc wins on tiny programs.** Its library is already lexed and partly compiled inside its binary. buster spends about three quarters of that time linking glibc (3.9 of 5.0 ms in the container).
- **ftlc uses its cores within a unit:** SQLite takes it 4.1 times less at `-O3`. Its functions are optimized and encoded in one parallel step. buster compiles a unit on one
  thread ([#5710](https://github.com/buster14a/buster/issues/5710), [#5226](https://github.com/buster14a/buster/issues/5226)).
- **ftlc's cache isn't needed here.** After a change to one function of SQLite it takes 332 ms in the container with its cache of function code. buster compiles all of it again in 96 ms there.
- **Why ftlc is slower:** its lexer and parser go a token at a time over 24-byte tokens, on one thread. Its optimizer has about 100 passes over rows of 64 bytes linked by
  pointers. At `-O3` inlining alone takes 37% of the time. With the scalar and loop passes left out instead, it still needs 449 ms.

## Speed of the code

[speedtest1.txt](results/speedtest1.txt), [lua.txt](results/lua.txt). User cycles over clang -O2's. Lua is the geometric mean of the five scripts, over three link orders.

| | speedtest1 | Lua | `arithmetic` | `calls` | `closures` | `strings` | `tables` |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| ftlc -O0 | 2.13 | 2.35 | 2.22 | 2.28 | 2.60 | 2.05 | 2.65 |
| buster -O0 | 1.80 | 1.95 | 1.84 | 1.89 | 2.18 | 1.76 | 2.14 |
| **buster -O2** | **1.24** | **1.37** | 1.21 | 1.20 | 1.53 | 1.29 | 1.70 |
| **ftlc -O3** | **0.99** | **0.86** | 0.79 | 1.06 | 0.88 | 0.69 | 0.93 |
| clang -O2 with LTO | 0.98 | 0.95 | 1.01 | 1.02 | 0.92 | 0.95 | 0.85 |
| gcc -O2 | 0.97 | 1.02 | 0.92 | 1.08 | 1.02 | 1.04 | 1.06 |

- **On Lua, 6.6% of ftlc's speed needs the whole program:** inlining from other files and from its C library. Without that it's still ahead of clang there (about 0.92).
- **Array loops** ([array-loops.txt](results/array-loops.txt)): on 19 loops that can be vectorized, buster takes 21 times clang -O3's time for znver5, ftlc 2.3 (it stops at AVX2) and gcc 1.2.
- **Matrix products, filters, compaction, searches, tables and CRC** ([track2.txt](results/track2.txt)): neither compiler vectorizes these 14, nor do clang and gcc. By hand they are 3 to 190 times
  faster.
- **Its placement alone changes a small loop by 1.8 and 1.9 times:** buster's `prefix_sum_i32` and `add_i32` have the same instructions for x86-64 and for znver5, and the copy that crosses a line of 64
  bytes takes nearly twice as long ([#6228](https://github.com/buster14a/buster/issues/6228)).

## What each of ftlc's optimizations is worth

A private copy of ftlc leaves out one family of passes at a time ([scripts/ftlc-ablation.patch](scripts/ftlc-ablation.patch)). Each arm was built with eight seeds, which put 0 to 48 bytes in front of
each function and 0 to 3 stores without a purpose into it. In % of ftlc's user cycles, with the standard error of the mean:

| Left out | speedtest1 | Lua | In buster |
| --- | ---: | ---: | --- |
| Inlining | +10.9 ±0.3 | +17.4 ±0.4 | Built ([#6090](https://github.com/buster14a/buster/issues/6090)) |
| … of functions in other files | +0.3 ±0.2 | +2.8 ±0.3 | Not possible for one unit at a time |
| … of the C library | +0.5 ±0.3 | +3.5 ±0.3 | Not with glibc |
| … of functions over 60 instructions, on top of these two | +1.2 | +0.9 | Limits are similar |
| … of functions over 24 instructions, on top of these two | +2.1 | +7.6 | Allowed in loops and for few calls |
| Frames without a frame pointer, with what depends on them | +6.8 ±0.3 | +10.2 ±0.8 | [#5772](https://github.com/buster14a/buster/issues/5772) |
| Splitting live ranges | +3.5 ±0.2 | +0.8 ±0.2 | Dropped in [#5620](https://github.com/buster14a/buster/issues/5620) after a prototype |
| Value numbering within a function | +3.3 ±0.2 | +0.5 ±0.2 | Left out by plan |
| Aggregates into registers | +1.4 ±0.1 | +0.4 ±0.3 | [#6315](https://github.com/buster14a/buster/issues/6315) |
| Tail calls | +1.2 ±0.4 | +0.1 ±0.2 | None |
| Unrolling | +1.0 ±0.2 | 0.0 ±0.1 | Only in `always_inline` bodies |
| A copy of the interpreter's dispatch for each place | +0.6 ±0.2 | +1.1 ±0.2 | One shared jump |
| Shrink wrapping | +0.3 ±0.3 | +1.6 ±0.2 | [#5772](https://github.com/buster14a/buster/issues/5772) |
| Loads folded into operations | +0.6 ±0.2 | -0.4 ±0.2 | Built |
| Jump threading | 0.0 ±0.2 | +0.7 ±0.2 | |
| Sinking | +0.1 ±0.2 | +0.3 ±0.3 | |
| Small loops moved off a line's end | 0.0 ±0.2 | -0.4 ±0.3 | [#6228](https://github.com/buster14a/buster/issues/6228) |
| Read-modify-write in memory | -0.4 ±0.1 | +0.7 ±0.3 | Built |

- **These were timed at two unit orders only** ([ablation-two-orders.txt](results/ablation-two-orders.txt)) and stay within the error of such a run, which reaches 3.5%: arguments in registers chosen for the whole program,
  summaries of what functions write, constant arguments, moving code out of loops, promoting memory in loops, vectorizing, if-conversion, extensions, and the allocator's second try with
  saves around calls.
- **Two builds say nothing about 1%.** Sinking read 3.5% on Lua and 16% on `closures` with two orders. Over eight seeds it's 0.3% and 0.6%. Small loops read 0.8% on both, and are worth nothing.
- **An ablation says what a pass is worth in that compiler,** with all others tuned around it. It ranks ideas, and doesn't predict buster's gain.
- **For clang the frame pointer costs less:** 0.9% ±0.2 on speedtest1 and 3.3% ±0.3 on Lua, `calls` and `closures` 5.6% each (six placements, [frame-pointer-clang.txt](results/frame-pointer-clang.txt)). ftlc also loses
  shrink wrapping and its early exits then, and its library is compiled with frame pointers as well.

**A mistake to avoid:** ftlc has `__builtin_expect` as a function of its library, and inlines it. So my first arms without inlining called it 33 million times in `arithmetic`, and said that inlining is
worth 69% on Lua. The patch now leaves builtins alone. In `raw/abl.*.raw` the arms `no-inlining` and `no-ipa` still have that mistake.

## What each accepts, and what each gets wrong

| | ftlc -O0 / -O3 | buster -O0 / -O2 |
| --- | --- | --- |
| c-testsuite, 220 programs | 220 / 220 | 220 / 220 |
| GCC's `execute` tests, 1,644 that gcc and clang pass | 1,561 / 1,556 pass | 1,047 / 1,065 pass |
| … refused | 83 / 87, 65 of them without `int` | 594 / 575, 322 at `__builtin_abort` |
| … 1,563 of C99 and later, library builtins mapped for buster | 1,545 / 1,540 pass | 1,472 / 1,471 pass, 79 refused |
| 212 of buster's value fixtures | 134 / 132, 34 refused | 211 / 211 |
| Csmith, seeds 1 to 800, 605 compared | 605 / 605 | 605 / 605 |
| 45 small programs, one C11, C17 or GNU feature each | 40 | 26 / 28 |
| 16 of C23 | 15 | 0: no `-std=c23` |
| RAD's `radbin`, `lnk` and `metagen` | refused: intrinsics and functions missing | built |

- **What buster lacks most:** library builtins, `<stdatomic.h>`, `<tgmath.h>`, `isless` and its kind, `__sync_*`, most inline assembly, many AVX2 and AVX-512 intrinsics, `_Float16`, universal character
  names in identifiers ([results/probe.txt](results/probe.txt)).
- **Its wrong results in GCC's tests are known:** vectors over 64 bytes ([#5573](https://github.com/buster14a/buster/issues/5573)), `switch` on `__int128` ([#6239](https://github.com/buster14a/buster/issues/6239)), `typeof` in `va_arg` (a comment of
  [#5565](https://github.com/buster14a/buster/issues/5565)). The others are gcc's own rules.
- **One mistake is new** ([#6535](https://github.com/buster14a/buster/issues/6535)): `-std=c17` doesn't replace trigraphs, in either compiler: `sizeof "??="` is 4 and not 2.
- **Eight mistakes of ftlc,** each with a small program that clang, gcc and buster agree on ([defects/](defects), [results/defects.txt](results/defects.txt)): it drops reads of `volatile long double` and `volatile __int128`,
  `_Complex long double` has 16 bytes, `__VA_OPT__` beside `##` pastes wrongly, `_Generic` loses a `restrict` behind a pointer, a packed bit-field over nine bytes gets
  another layout, `#` adds a blank at a spliced line, `__LINE__` is one too low behind a spliced `*/`, and an initializer that `goto` runs again reads zeros. They weren't reported to its authors.
- **ftlc can't be a drop-in compiler:** it takes no prebuilt objects and makes no shared libraries, and its function pointers are small numbers, so assembly that calls through one crashes.

## Error messages

ftlc reports every error with its line and column, the source line, a proposal ("did you mean"), and edits that `--fix` applies. As JSON as well, for tools. buster stops at the first one and
prints one sentence. A line comes only with a wrong pair of tokens: 50 of 526 messages in its own test units, always the right line.

**buster can find the line without carrying positions.** The engine reads a unit from start to end and stops at the first error. So the shortest prefix that gives the same message ends in the faulty
line. A search over the line ends finds it, with what is open at each cut closed: brackets, a statement, `#if`. For the next error, the statement is blanked out and the unit compiled
again. Errors about names that a blanked text had are dropped, as ftlc does for names in a declaration that it couldn't read.

`scripts/multi.py` does this from outside, over 220 programs of c-testsuite with up to three mistakes in each: a name, a member, a `;`, a `)` or too many arguments.

| | Lines reported | of clang's 545 | within a line | First error in clang's first line |
| --- | ---: | ---: | ---: | ---: |
| ftlc | 482 | 83% | 88% | 205 of 220 |
| buster today | 107 | 7% | 21% | 17 |
| **buster with the search** | 414 | **64%** | **75%** | **168** |

- **It costs 13 more compiles a program with errors,** 1 ms each here. SQLite would take about 0.3 s for each error. A unit without errors pays nothing.
- **Where it differs from clang:** the engine checks a tile's pairs of tokens before it lowers anything, so a syntax error comes before an earlier wrong type. Static assertions in dead code and long
  initializers are noticed late ([error-lines-one-line-units.txt](results/error-lines-one-line-units.txt)).
- **Not tried:** errors in headers. The search ends at the `#include` line then, and would go on in the header's text.

## One jump for all of a function's `goto *`

B1 sends every `goto *` to one block of the function, `ind_hub_bb`, which holds the only `jmp *%reg`. In `luaV_execute` 77 other places jump to it, with the target already in
`%rcx`. buster's own `-O0` code has 78 indirect jumps there, clang's 46, gcc's 5 and ftlc's 79.

`scripts/patchjmp.py` replaces each of those 77 jumps in the object by `jmp *%rcx`, which is no longer than any of them, and fills the rest up. So no address changes. Over 12 placements (three link orders,
four paddings), medians of 9 rounds, in % of the user cycles ([results/dispatch.txt](results/dispatch.txt)):

| | Change | From, to |
| --- | ---: | --- |
| `arithmetic` | -2.1 ±0.2 | -3.3, -1.1 |
| `calls` | -5.5 ±1.4 | -10.2, +1.3 |
| `closures` | -0.8 ±0.7 | -5.5, +1.9 |
| `strings` | +0.2 ±0.2 | -0.5, +1.9 |
| `tables` | +0.2 ±2.1 | -14.8, +18.9 |
| **All five** | **-1.7 ±0.6** | -6.8, +0.1 |

`tables` depends on its placement far more than on this. It enters `luaV_execute` a million times, and each time 83 label addresses are stored into the frame
([#6065](https://github.com/buster14a/buster/issues/6065) has a branch for that).

## What buster can take over

| | What ftlc does | For buster | Evidence |
| --- | --- | --- | --- |
| **1. Error lines, all errors** | Positions in each token, recovery at statements and declarations, unreadable names kept quiet | The search above, in the drivers' failure path. A `line:column`, the source line and JSON can follow | Prototype, above |
| **2. Library builtins** | All of them | [#5565](https://github.com/buster14a/buster/issues/5565) first | 435 of 514 refusals |
| **3. One indirect jump for each `goto *`** | Copies the dispatch to each place | In K-Emit, a jump to a block that holds only `jmp *%reg` becomes that `jmp`. The code gets no larger | -1.7% ±0.6 on Lua, above |
| **4. No frame pointer** | Frameless functions, frames only where a call needs them | [#5772](https://github.com/buster14a/buster/issues/5772). Its two small wastes first: a leaf function moves `%rsp` for nothing, and all saved registers up to the last used one are pushed | clang: 0.9% and 3.3% |
| **5. Vectorized loops** | Reductions, interleaved data, conditions, a check for overlap at run time | [#6091](https://github.com/buster14a/buster/issues/6091), [#6082](https://github.com/buster14a/buster/issues/6082) | 21 against 2.3 |
| **6. Value numbering** | One hash table a block, extended over branches | buster computes `p[i] * p[i] + p[i]` with three extensions and three loads. A table for addresses and loads within a block, at B1, would be the cheap part | 3.3% and 0.5% in ftlc. Older records found no gain |
| **7. Splitting live ranges** | Splits around busy loops by block frequency, then keeps the cheaper of two whole allocations | A second look at [#5620](https://github.com/buster14a/buster/issues/5620)'s dropped step, after frames. Its prototype gave each part of a variable a register: speedtest1 -1.2%, `calls` +11% | 3.5% and 0.8% in ftlc |
| **8. Tail calls** | Also with frames | Nothing exists. Easier once frames go | 1.2% and 0.1% in ftlc |
| **9. A check on shortcuts** | In its test mode, a pass that a quick test would skip runs anyway, and must change nothing | The same for `buster-wf-opt`'s skipped passes, under `--opt-verify` | Read in the source |
| **10. Decisions as data** | `--facts` writes JSON: what was inlined, vectorized or not, and why | `--opt-report` in that form | Tried |
| **11. A test of `-O0` against `-O3`** | `--diff-opt` runs a program at both and compares | A small option of the driver, for users' bug reports | Tried |
| **12. A reproducible release** | Builds itself three times, publishes the hash, and it checks out | When buster ships binaries | Reproduced |

**Not worth taking over:**

- **The closed world.** Without prebuilt objects ftlc can choose registers for arguments, share code by contents and number its function pointers. All of that together shows no gain here beyond inlining, and it costs
  compatibility.
- **Sinking, moving loops off a line's end, read-modify-write and folding loads** for whole programs: nothing measurable. Placement is still worth it for array loops.
- **Its front end, IR and caches:** slower than compiling again with buster.
- **An own C library:** worth 3.5% on Lua, almost all of it `isdigit` and `tolower` in `strings`.

## Running it again

`S` in the scripts is a scratch folder. `build-ftlc.sh` and `build-buster.sh` make the compilers, `arms.sh` and `variants.sh` the programs, `bench.c` times them (rounds, CPU, a file with one command a line). `ablate.sh`,
`seeds.sh`, `inl.sh`, `fp.sh` and `dispatch.sh` build the arms of the ablation, `seedsumm.py`, `summ.py`, `rtsumm.py`, `loops.py` and `t2.py` make the tables from `raw/`. `ctest.sh`, `values2.sh`, `torture.sh`,
`torture-mapped.sh`, `csmith.sh`, `errors.sh`, `probe.sh` and `repro.sh` are the correctness runs, `errline.py` and `multi.py` the search for error lines.

ftlc is under the MIT license with an exception for its runtime. `ftlc-ablation.patch` has no lines of context.

---
Agent session: [private session](https://claude.ai/code/session_01TiDLnvLMi3jgx5b9YEPGQs)
Model: Anthropic / claude-opus-5-6
