# `wf_equiv`: our machine code against clang's, and how far its proofs can be trusted (buster#6249)

`wf_equiv` compares the code of `buster-wf-cc` and `buster-wf-opt` with clang's at `-O0`, function by function, for every
input. These are the counts of the gate `equiv` on 2026-12-24, at `27d4066` (buster#6289, on `main`'s `98cfd65`). No
throughput claim: no compile runs the checker, and the compilers' sources are unchanged.

| 15,355 functions a compiler | `buster-wf-cc` | `buster-wf-opt -O2` |
| --- | ---: | ---: |
| proved | 11,419 | 11,436 |
| proved to 3 turns | 1,449 | 1,462 |
| proved to fewer turns | 369 | 348 |
| wide (buster#6255) | 100 | 99 |
| order | 94 | 130 |
| undefined | 5 | 5 |
| differs, each with a reason or an issue | 65 | 46 |
| undecided | 1,854 | 1,829 |

Up to 3 turns, that is 82.9% and 82.3% of SQLite's functions, 93.5% and 92.8% of Lua's, 89.0% of musl's, 79% of RAD's, 92% and
95% of c-testsuite's and 81% of the value fixtures'. Of the undecided, 466 for each compiler have a `long double` or `_Float128`
argument or result.

| Machine | clang | Gate | Whole run with builds |
| --- | --- | ---: | ---: |
| 9700X | 23.1.4 (CI's) | 21.6 s | 36.2 s |
| 4-CPU cloud container, Intel at 2.1 GHz, beside another job | 23.1.8 (Ubuntu's) | 94.5 s | 131.8 s |

Both machines print the same verdicts (`logs/`), and so do 1 and 4 workers.

## Is a proof right?

**Random functions** (`fuzz/`). A generator writes C functions and copies of them, 7 in 8 of which have one change. clang at
`-O0` compiles the original, and clang at `-O0` or `-O1`, `buster-wf-cc` or `buster-wf-opt` the copy. `wf_equiv` judges each
pair, and then a program calls both functions of the proved pairs with 20,000 random inputs, compares results, memory and the
arguments of calls, and stops at the first difference.

| Generator | Runs | Pairs proved | Behaved differently | What it led to |
| --- | ---: | ---: | ---: | --- |
| 1: integers, memory, loops, calls | 200 | 14,180 | 3 | A dead division that traps counted as harmless |
| 2: also structs, bit-fields, `double`, switches, static locals | 240 | 9,746 | 1 | A byte copied straight from memory was taken for one that nobody had set |
| 2 | 320 | 13,406 | 0 | Reading the 33 proofs in the gate's set that leave out undefined bits: locals of a frame aligned to more than 16 bytes were misplaced, and no alignment was compared |
| 3: signatures, structs by value, variadic calls | 240 | 6,754 | 0 | |
| 4: also over-aligned locals, struct copies, unions, tables, `memmove`, atomics | 280 | 9,231 | 1 | Of two locals of one size, the smaller alignment was asked for |
| 4 | 200 | 6,529 | 0 | (The run's output has 2 where a table's difference was reported on its own line, which the script then learned.) |
| 5: also 128-bit integers, conversions, larger switches, computed `goto`, variadic functions | 280 | 8,789 | 0 | |
| 2 to 5, new seeds (`runs-1.txt.xz`) | 640 | 19,875 | 0 | |
| 2 to 5, new seeds, after more changes (`runs-2.txt.xz`) | 480 | 15,039 | 0 | |

All four gaps are fixed, each with a pair in the self-test that the old rule got wrong. In the 640 runs, of 4,800 unchanged
functions compiled by our two compilers, 28 are called different and none behaves so. Mostly our code reads 8 bytes
where clang narrowed the load to the 1 to 4 that count.

**Instructions.** The self-test runs every form of instruction that occurs in the gate's code, with its real bytes, on
the processor: 2,641 forms, on an Intel Xeon and on the 9700X.

**Mistakes planted in the rules** (`checks/mutrules.py`): all 33 are noticed by the self-test, one of them by not ending.

**Mistakes planted in our code for Lua** (`checks/mist.py`, `planted-lua.tsv.xz`): one in each of 2,057 functions that were proved.
1,447 differ, 44 differ in order, 326 are undecided, 7 hold for fewer turns, and 233 stay proved. All 233 were read. Most
load a value that the register already holds, or touch bits that nothing reads. Four (`dumpInt`, `loadInt`, `computesizes`,
`packint`) would show after more than 3 turns of a loop, and their verdict is `proved to 3 turns`. Reading them found one more
gap: with the `movl $0, %eax` before `fprintf` left out, `%al` was the low byte of a string's address, which the checker had
placed at a round number. The rule now goes by what was last written to `%eax`.

## Would it have caught bugs?

- **The compilers of 22 December** (`5378fad`), on the 1,792 units that the gate had before `atomic_paths`: 393 differences
  that aren't in `known.tsv` (332 of `buster-wf-cc`, 61 of `buster-wf-opt`), among them musl's `lsearch`, `lfind` and
  `if_nameindex` (buster#5560). `lfind` really missed an element that was there, while every gate passed.
- **Recent reports** (`checks/known-bugs.tsv`): it flags all 28 that were picked before the tool was written: 16 whose program
  runs wrong, and 12 snippets that can't run alone. Of 13 others, which the prototype had not flagged, it flags 9. The four
  left are buster#6028, #6181, #6183 and #6230, the last one a missing `volatile` read.

## The second part (buster#6415) and step 4, vector kernels: 24 and 25 December

buster#6415 lets C's rules decide which order of evaluation is open, and makes a proof say what it leaves out. Step 4 adds `wf_equiv
pair` and `wf_equiv layer`: two versions of a vector kernel, both from clang, one for Zen 5 at `-O0` and one for x86-64-v3 at `-O2`.
As before, this is no throughput claim.

### buster#6415 on its merged head

`0470de69` has `main` with buster#6387, #6361, #6376, #6417 and #6424 in it. buster#6361 changed a rule of the checker, so its controls ran again there,
and the random functions had seeds that no earlier run had.

- **Gates:** all that can run in the container, which leaves out `csmith`, and `build` and `equiv` with both versions of clang.
- **Verdicts** (`checks/verdicts.py`, by unit, compiler and function): of 52,220 at `adfd1e8e`, 52,214 are the same. The other six were `differs`
  because of bugs that buster#6387 fixed. None is weaker or gone, and the merges bring 375 new ones. The merge after it, `5cb3930d`, has buster#6425,
  which changes 120: 83 functions are no longer in our objects, and `pmain` of `luac` is proved for one turn of its loops instead of three.
- **Planted mistakes** (`order/mutorder.py`, `bools/mutbool.py`): 114 of 116 are noticed. `swap-call` would let a read come after the write that
  needs its value, which no code can do. `whole-register` looks at a whole register where clang has extended the byte.
- **ASan and UBSan:** no finding in the self-test, without its processor part, and on 121 units.
- **Other orders of evaluation** (`order/campaigns/`): 5,836 variants that are called proved ran on random states of memory beside orders that C
  allows. 5,835 always do what one of those orders does. The other one is `proved in part`, for the inputs that skip its loop, and the reason says so.
- **A place in the frame that is used twice:** of 20,000 functions, 11,332 behave differently from their original, and none of these is proved.
- **Random functions** (`fuzz/fzall.sh 82001 82030 120`): 480 runs of generators 2 to 5, 15,757 pairs proved, and none behaves differently.

`order/campaigns/results-0470de69.txt` has these counts.

### The AVX2 vector layer of buster#6407

`wf_equiv layer` compares the 242 operations of `host_isa.h` at `ab888db4` with the AVX-512 instructions of their names, with a function for
each immediate that clang accepts. All 2,083 functions are proved:

| Operations | Proved for |
| ---: | --- |
| 238 | Every input. Of `_mm512_castsi128_si512` and `_mm512_castsi256_si512` only the lower part is compared, since the upper one has no defined value |
| 3 | Chosen masks: any half beside an empty or a full other half, and all that repeat 16 bits. These are `_mm512_maskz_loadu_epi8`, `_mm512_mask_storeu_epi8` and `_mm512_mask_storeu_epi16` |
| 1 | Nothing, since `_mm512_undefined_epi32` has no defined result |

Until 25 December this said 239 operations for every input and 1,383 functions. That counted `_mm512_undefined_epi32`, and it had only the first
16, 32 and 20 immediates of `_mm512_alignr_epi32`, `_mm512_rol_epi32` and `_mm512_bslli_epi128`, which take 256 each. `layer.tsv` now has each
operation with its class and its exact immediates, and any difference fails.

**Mistakes planted in the layer** (`pair/mutlayer.py`, seed 7): of 60, 52 are noticed and one doesn't compile. Six more only swap the operands
of a commutative operation. The last one made a loop endless. clang leaves such a function without any code, and `wf_equiv` had passed
over a name without code; that is a difference now. Two more by hand showed that a mistake in the path for a mask of all lanes went
unnoticed, which is why there are the masks beside a full half.

### Is a proof of two kernels right?

**Random kernels** (`pair/gen.py`, `camp.sh`, `many.sh`): functions of AVX-512 intrinsics over 8, 16, 32 and 64-bit lanes, masks,
permutations, shifts, narrowing and masked loads, each beside a copy with one change. `wf_equiv pair` judges both, and then a program
runs both on 60 random inputs.

| Sets | Kernels | Proved | of these, behave differently | Differ | of these, behave the same | Undecided |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 1000 to 1059 | 2,400 | 1,324 | 0 | 837 | 1 (a) | 239 |
| 2000 to 2299 | 12,000 | 6,896 | 0 | 4,045 | 1 (b) | 1,059 |
| 3000 to 3249 | 10,000 | 5,840 | 0 | 3,467 | 1 (b) | 693 |
| 9001 to 9050, on the head that went into the review (`48c6c4c4`) | 4,000 | 2,379 | 0 | 1,348 | 0 | 273 |

(a) A bug of clang 23 (buster#6419), which the run had in its reference as well: a load that is masked by bytes loses its mask when the same
mask also chooses wider lanes. Since then the reference is compiled at `-O0`.
(b) With 2,000,000 inputs instead of 60 they do behave differently.

**Mistakes planted in the rules:** the self-test notices 240 of 243. 84 of the 85 of `pair/mutpair.py`, which are about kernels, all 42 of
`pair/mutlist.py`, about the lists, the layer and the forms that aren't tested, and 114 of the 116 of `order/mutorder.py` and `bools/mutbool.py`,
as above. The one of `mutpair.py` that isn't noticed only makes more terms. At first ten of `mutlist.py`'s went unnoticed, and the self-test got cases and checks for them. One of the ten took away a check itself,
and a mistake that this check has to notice stands in its place now. For speed, the scripts run 2 of the self-test's 40 batches of random cases.
With those, one mistake in the first run went unnoticed that all 40 show, and it has pairs of its own, too.

**Instructions:** 14,898 of 14,954 forms of vector instructions do in the tool what they do on the processor with random operands, on an Intel
Xeon and on the 9700X (`logs/pair-*.txt`). The tool leaves the other 56 undecided. clang doesn't make these for the engine: 36 expansions from
memory, 10 moves of one lane with a mask, 9 `vpermilps` with a vector of indices. The last one is AVX10.2's `vmovd` between vector registers. The
self-test counts them every time, and fails for any other form that it can't test. (Until 25 December it also left out 48 blends without a mask and
24 sums of products with a mask, though its rules for them were right.)

**Time on the 9700X** with the pinned clang: the gate `equiv` takes 34 s (29 s before step 4), all forms of vector instructions 36 s, and the layer
14 s.

**For our compilers' code** no verdict is weaker with step 4's checker: of 60,372 (`48c6c4c4` beside its `main`, `7ae4aa97`), 141 changed, 125 of
them from `undecided` to `proved`.

**Two false proofs that a review and I found late** (buster#6453): a table of exactly 4,096 bytes, the largest one, was read as one of 8,192, and
a static variable that only the second version has was a constant. Both have pairs in the self-test now. No kernel and no operation of the layer
has either.

**A mistake that this found in the tool itself:** the routine that works out a value's bits kept its list in static storage, and a load at a
rounded address entered it a second time. The value was then left without bits. The self-test, half of whose runs had just been
switched to the kernels' settings, and the layer showed it. None of the 8,220 kernels proved until then was wrong.

### What a slot of clang's frame asks for

clang's report of a frame has the size and place of each slot and not its name. Three false proofs came from how the tool took the alignment that a
local needs, all found by reviews on 25 December:

| Code | The tool's rule | Now |
| --- | --- | --- |
| `_Alignas(16) struct C16 a; struct C16 b;` with `a` at a multiple of 1 | a slot asks for the least that any local of its size asks for | buster#6461: the locals are where slots of their sizes follow each other in the IR's order. If that is so at several places, each slot has a least and a most, and where that matters the function is `undecided` |
| `_Alignas(16) char a[16]` at a multiple of 8 | clang aligns every array of 16 bytes or more to 16, so the elements' alignment counted | buster#6466: clang's debug information says what the source asks for, of the variable or in its type |
| the same through a typedef or a member | the same | buster#6466 |
| the same in a kernel, for `wf_equiv pair` | the same | buster#6466 |

If the source may ask for an alignment and clang's IR doesn't say of what, every array that clang aligns to 16 in any case may ask for it, and what depends on
that is `undecided`.

`checks/mutalign.py` plants 18 mistakes in the rules of buster#6466, all of which the self-test notices. For our compilers' code nothing was hidden: of 60,372
verdicts, two of `values/types` that had been wrongly `differs` are right with buster#6461, one of raddbg that was `order` behind an open point is
`undecided`, and buster#6466 changes none.

**The floating-point status isn't compared.** A proof is about the bits of results and about memory. The 32 comparisons of `vcmpsd` ask 16 questions, and of each
two one raises the invalid exception for a quiet NaN. Two kernels with one of each are `proved`. The self-test asks the processor all 32 (`eq_test_signals`).

### How long the gate takes in the merge queue

`logs/queue-times.tsv` has the 16 successful queue runs of 25 December since 09:43 UTC. The item that runs `msan,equiv` took 196 to 277 s, `equiv` itself 95 to
162 s, and the longest wavefront item of the same run 300 to 482 s. So the owner's rule held in each: that item ends before the longest one. Three runs
have step 4 and the vector layer, with 206 of 482 s, 277 of 414 s on a slower processor (EPYC 9V74), and 236 of 422 s.

### What has no model

On buster's `4d91690c`, over 1,832 units with all of RAD's debugger, 2,354 of 30,516 functions are `undecided` with `buster-wf-cc`, and 2,484 of 29,885 with `-O2`. For 959 and
918 of them, the checker has no model for something that they use:

| | `buster-wf-cc` | `-O2` |
| --- | ---: | ---: |
| buster#6467: `long double`, the x87 | 593 | 571 |
| buster#6468: `__float128` | 110 | 110 |
| buster#6469: rotations and vector shifts by a variable | 89 | 96 |
| buster#6470: arrays of variable length, `alloca` | 47 | 47 |
| buster#6471: `cpuid`, `cmpxchg16b`, a few more instructions and result types | 120 | 94 |

22 of the first row's functions need both of the first two. `gaps/functions.tsv` has each function with its unit and reason, and `gaps/x87-and-run-time.txt` counts the
x87 instructions and the run-time functions in the code of clang, `buster-wf-cc` and `buster-wf-opt -O2`.

### Which bytes are `_Bool`s

An `_Atomic _Bool` is 0 or 1, and no sanitizer of clang's checks that. The tool first took each comparison of a byte for one of such a value
if clang's IR tests a loaded `_Bool` at the same place in the text. A review doubted that, and `bools/count.py` shows why it was right:
of 739 such places in the gate's units, 178 have other comparisons in the machine code than in the IR. In
`values/atomic_rmw`, clang's back end has narrowed a comparison of 32 bits to one of a byte. The comparisons that I looked at were of
values that are 0 or 1 anyway. Wrong code didn't get through either: of 430 functions (`bools/functions.c`) in which "our" code used only the
lowest bit of an ordinary byte, 299 behave differently when they are run (`bools/truth.py`), and none of them was proved. Now
the tool adds a call to clang's IR that is given the byte, and clang compiles that. The results for the 430 are the same, and the rule
no longer depends on places.

## Files

- `logs/`: `queue-times.tsv`, and the gate's output on both machines; `pair-*.txt` are step 4's, and `pair-9700x-48c6c4c4.txt` is that of its last head.
- `fuzz/fz1` to `fz5`: the generators, their test programs and `run.sh SEED COUNT HOW`; `mixed.sh` runs one of them. The paths
  in them are the session's. `runs-*.txt.xz` have one line a run.
- `checks/`: the planted mistakes, the scripts for the known reports, and their results. `verdicts.py` compares two outputs of `wf_equiv --all`.
- `order/`, `pair/mut*`: the mistakes planted later, and their results. `order/campaigns/` has the generators of functions with another order of
  evaluation and of reused places, and the programs that run them.
- `pair/gen.py`, `camp.sh`, `many.sh`, `res.*.txt`: the random kernels and their counts.
- `pair/clang-mask/`: clang's bug (`min3.c`), 64 combinations of lane widths (`wa.c`, `wb.c`, `wm.c`), and the search for such places
  in our own compilers (`scan.py`), which have none.
- `gaps/`: the functions that use something without a model, and the two scripts that made the lists. The paths in them are the session's.
- `bools/`: the count of comparisons, the 430 functions, what they do when they are run, and the mistakes planted in the new rule.

---
Agent session: [private session](https://claude.ai/code/session_01TiDLnscv2MBwV6kFktbX6i)
Model: Anthropic / claude-opus-5-6
