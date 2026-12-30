# `vector_size` in every declarator and type name

For [buster#5573](https://github.com/buster14a/buster/issues/5573): what the change does against clang 23.1.8 and gcc 13, and what it
costs `buster-cc` and `buster-opt`. Base is `7ea5acc44`, head is `6970ebb63`.

## Against clang and gcc

Each row is one small program that all four drivers compile. It counts as right if ours gives what clang gives, or what gcc gives
where the two differ. `checks/all.sh` runs them all, with `BASECC`, `BCC` and `BOPT` for main's `buster-cc`, the head's and the
head's `buster-opt`; `checks/all.txt` is its output.

| Matrix | Rows | Not as clang or gcc | What these are |
| --- | ---: | ---: | --- |
| `positions` | 126 | 5 (main: 116) | `_Alignof` of an object, #6063, 4 times; `__builtin_types_compatible_p`, unsupported |
| `alignment` | 71 | 10 | `_Alignof` of an object, #6063, 4 times; refused with a message: alignment above 4,096, 3 times, an `enum`, `_Atomic` and `[[gnu::...]]` |
| `operands` | 3,568 | 23 (main: 1,354) | structures in casts (#5564), subscripts of vectors by vectors (#6062), shift counts beyond the lane's width |
| `conversions` | 44 | 13 | two structures of different types, a vector where an integer of its size is wanted, subscripts (#5564, #6062) |
| `conditional`, `alias` | 40 | 0 | |
| `unevaluated` | 30 | 2 | `sizeof(v && v)` and `sizeof(~f)` are accepted |
| `members` | 468 | 9 (main: 295) | an attribute at each place of a member's declaration, in a `struct`, a `union` and a packed one: gcc refuses 3 too, and 6 have `_Alignas` where C has none (#6619) |

`members.txt` counts what clang does alone. On main 243 valid layouts of the 468 were refused and 52 had another layout without a message.

`cross.py` calls functions with vectors of 4 to 256 bytes between our drivers and clang in both directions, `fuzz.py` compares random
expressions of vectors and scalars with clang's results. Seeds 0 to 2,500 gave no difference on the commit before the change to members, and seeds 3,000 to 3,150 none on the head.

## Objects and memory

`wf_gates --only build,objcheck` with main's drivers as `--parent-cc` and `--parent-opt`: all 1,839 objects are the same, byte for byte,
at `-O0` and at `-O2`, RAD's three units included. The run used the head's tree without the two new fixtures and with main's
`record_layout`, since main can't compile the new forms. The smallest peak memory of three runs over SQLite, its shell and Lua's 34 files
adds up to 340,384 KiB for main's `buster-cc` and 340,376 KiB for the head's.

## Compile time on the 9700X

`wf_bench --sweep` of `6970ebb63` over `7ea5acc44` with `buster-cc`, all eight corpora, head over main (`sweep-6970ebb-cc/`, manifest
`788cc3b9bb48d449`).

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0005 | 0.9994 | 0.9910 | 0.9945 | 1.0024 | 1.0007 | 1.0005 | 0.9986 | **0.9985** | 1.0024 | 1.0006 | 1.23% |
| shell | 1.0041 | 1.0030 | 0.9983 | 0.9943 | 1.0011 | 1.0032 | 1.0009 | 0.9983 | **1.0004** | 1.0041 | 1.0019 | 0.71% |
| lua33 | 1.0037 | 1.0152 (first 1.0151) | 0.9940 | 0.9974 | 1.0012 | 1.0113 (first 1.0111) | 1.0064 | 1.0008 | **1.0038** | 1.0152 | 1.0017 | 1.58% |
| musl1336 | 1.0022 | 1.0088 | 1.0059 | 1.0003 | 0.9985 | 1.0019 | 1.0068 | 0.9977 | **1.0028** | 1.0088 | 1.0005 | 0.81% |
| ctest220 | 1.0025 | 1.0047 | 1.0073 | 0.9904 | 0.9884 | 1.0093 | 0.9969 | 1.0004 | **1.0000** | 1.0093 | 1.0035 | 2.39% |
| raddbg | 1.0019 | 1.0021 | 0.9959 | 0.9975 | 1.0006 | 1.0025 | 1.0006 | 1.0025 | **1.0005** | 1.0025 | 1.0004 | 0.65% |
| radbin | 1.0026 | 1.0007 | 0.9944 | 0.9963 | 1.0045 | 0.9996 | 1.0025 | 0.9986 | **0.9999** | 1.0045 | 0.9994 | 0.78% |
| lnk | 1.0035 | 1.0007 | 0.9971 | 0.9951 | 1.0079 | 1.0003 | 1.0048 | 1.0042 | **1.0017** | 1.0079 | 0.9978 | 0.82% |

**`lua33` is over the 1% gate at two placements,** and both were timed again with twice the copies: 1.0152 at `p528` and 1.0113 at `p2640`.
The other seven corpora are within it.

The mean times of `lua33`, in milliseconds, show what each placement does to both builds:

| | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| main | 7.534 | 7.575 | 7.652 | 7.576 | 7.588 | 7.528 | 7.545 | 7.582 | 7.572 |
| head | 7.562 | 7.689 | 7.606 | 7.556 | 7.597 | 7.611 | 7.593 | 7.588 | 7.600 |

At `p2640` main is at its fastest. At `p528` the head is at its slowest, 0.5% behind main's slowest. Main alone varies by 1.6%.

**It has no single cause.** `profile/samples.sh` took cycle samples of all sixteen builds in one hold (`cycles:u`, a period of 100,003, three
times 25 compiles each), and `profile/lua33.tsv` has them by function. Head over main:

| p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | all |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 1.0016 | 1.0139 | 0.9939 | 0.9979 | 1.0080 | 1.0142 | 1.0062 | 1.0010 | 1.0046 |

- The functions that grew most are the preprocessor's and the lexer's, whose code didn't change: at most 0.12% of all samples each.
- 73 functions have other code than main's or are new, by their disassembly without addresses. They take 0.022% more of all samples together,
  and the code that is the same takes 0.434% more.
- `profile/blocks.py` counts executed blocks of both builds: 0.035% fewer than main on `lua33`, 0.019% on SQLite, 0.040% on musl.
- The head has 7.6 KB more of cold code, which stands in front of the hot code and moves it. `wf_eval_expr` grew from 4,068 to 4,095 bytes.

### `buster-opt -O2`

The same comparison (`sweep-6970ebb-opt/`, manifest `953a6f2f032fad38`):

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0028 | 1.0055 | 1.0039 | 1.0002 | 1.0022 | 0.9962 | 0.9998 | 0.9999 | **1.0013** | 1.0055 | 0.9996 | 0.75% |
| shell | 1.0035 | 1.0012 | 1.0050 | 1.0028 | 1.0014 | 0.9981 | 1.0053 | 1.0007 | **1.0022** | 1.0053 | 0.9999 | 0.81% |
| lua33 | 1.0041 | 1.0009 | 1.0027 | 1.0007 | 1.0027 | 1.0010 | 0.9998 | 1.0016 | **1.0017** | 1.0041 | 0.9994 | 0.91% |
| musl1336 | 1.0067 | 1.0044 | 1.0118 (first 1.0128) | 1.0046 | 1.0087 | 1.0052 | 0.9977 | 0.9982 | **1.0046** | 1.0118 | 0.9990 | 1.09% |
| ctest220 | 0.9968 | 1.0036 | 1.0018 | 1.0034 | 1.0014 | 1.0091 | 1.0087 | 1.0044 | **1.0036** | 1.0091 | 1.0019 | 3.12% |
| raddbg | 1.0008 | 1.0034 | 1.0031 | 1.0003 | 1.0002 | 1.0028 | 1.0049 | 1.0045 | **1.0025** | 1.0049 | 1.0003 | 0.71% |
| radbin | 1.0014 | 1.0016 | 1.0038 | 1.0059 | 1.0046 | 1.0030 | 1.0097 (first 1.0105) | 1.0052 | **1.0044** | 1.0097 | 1.0001 | 0.39% |
| lnk | 1.0016 | 1.0037 | 1.0024 | 1.0040 | 1.0028 | 1.0016 | 1.0085 | 1.0017 | **1.0033** | 1.0085 | 1.0014 | 0.67% |

**`musl1336` is over the gate at `p1056`,** 1.0118 when timed again. Unlike with `buster-cc`, all eight corpora are slower on average, by
0.13% to 0.46%. Placement doesn't do that. The executed blocks are up by 0.02% to 0.05% only.

### It wasn't only placement

I first put the cost down to where the code lies, from cycle samples and block counts. That was wrong. `perf stat -e instructions:u` over
whole corpora shows real work, the same at every placement (`instructions/`), over main:

| | first version | reader of attributes fixed | and the walk |
| --- | ---: | ---: | ---: |
| `buster-opt`, Lua | +0.44% | +0.19% | +0.19% |
| `buster-opt`, musl | +0.42% | +0.14% | +0.14% |
| `buster-opt`, SQLite | +0.15% | +0.11% | +0.11% |
| `buster-cc`, Lua | +0.18% | +0.16% | +0.12% |
| `buster-cc`, musl | +0.15% | +0.13% | +0.10% |
| `buster-cc`, SQLite | +0.11% | +0.10% | +0.12% |

The "first version" here already has the first repair of the two readers of specifiers, which called functions that don't preserve
registers. The single-stepper of `wavefront-record-layout-6117-2026-12-23/run4` named the rest in minutes, one unit at a time:

- **An attribute's reader** kept the vector's size live and had a second function around it, for each attribute of the headers.
- **The loops over a type's specifiers** have no register left. The size stands above the qualifiers now, in a word that they keep anyway.
- **`wf_eval_expr`** had one rare store of an operator's place. One more use of that place cost the loop a register: 2,312 instructions more
  of 273,926 on `ldebug.c`. The check moved to the walk's end, and its loop is main's again, instruction for instruction.

Blocks don't show this, since the same blocks run with more instructions in them, and samples of 0.4% are below their noise.

`checks/lanefuzz.py` compares who refuses what with clang for random programs with vectors beside scalars: 9,000 of them on `b3772e912`, none refused
that clang takes. It found five faults in the new check on the way, and that main types `sizeof(int) * d` as `unsigned long`.

## After the reviews and the merges

The tables above are the first version's. `bab11a803` is the head after the reviews, with `main` at `43a150287`. The same programs, and those
that came later. The rows `positions` to `statini` were counted again after each merge that changed the readers:

| Matrix | Rows | Not as clang or gcc | What these are |
| --- | ---: | ---: | --- |
| `positions` | 126 | 0 | |
| `operands` | 3,568 | 9 (main: 1,354) | 5 undefined results, 3 sizes that ours refuses, 1 `enum` element |
| `conversions` | 44 | 2 | two structures of different types (#6492) |
| `unevaluated`, `conditional` | 42 | 0 | |
| `d_places` | 390 | 0 (main: 201) | an attribute, a declarator and a place of the declaration |
| `convert` | 1,100 | 26 (main: 416) | a value of each type for an object, a parameter and a result of each |
| `convert2` | 3,225 | 54 (main: 768) | the same with more spellings, places and parameters |
| `atomv` | 1,204 | 35 | `_Atomic` vectors, structures and numbers: 24 compile that clang refuses, 9 are refused that it takes, 2 are undefined |
| `statini` | 4,200 | 337 (main: 407) | static initializers: 187 compile that clang refuses, 150 are refused that gcc refuses too. None has another value |
| `redecl` | 1,422 | 2 (main: 320) | a name declared twice, with `vector_size` in different places. The two differ in a parameter's `const`, which C17 leaves out |

The rows count `buster-cc`; `buster-opt` has the same numbers but for one undefined result of `atomv`. In `convert`, `convert2` and `statini`
"as clang" is clang alone. What is left in the first two is refused: vectors of one element that gcc refuses too, and `__builtin_abs`.
`statini.txt` shows the first 420 characters of each list.

`arity.sh` calls functions with too many and too few arguments, with vectors among them. `lanefuzz.py` over seeds 60,000 to 61,500 gives three
differences, all of one kind: an `unsigned` value beside lanes of `int`, which gcc takes and clang refuses. The script asks gcc about the whole
file, and in these three gcc stops at another line.

`wf_gates --only build,objcheck` against `43a150287`: 1,869 objects are the same at `-O0` and `-O2`.

## The later comparisons on the 9700X

`sweeps/` has the reports of `buster-cc`, each of 40 cells: five corpora at eight placements.

| Head | Base | Cells over 1% | Mean of the cells | `main` against itself |
| --- | --- | --- | ---: | ---: |
| `dad48e043` | `0b0fe7045` | none, slowest 1.0080 (SQLite, p0) | 1.0001 | 1.0017 |
| `0c29ec926` | `a971d14ad` | Lua at p3696, 1.0116 | 1.0026 | 1.0028 |
| `b203f8f76` | `5752ce0ab` | SQLite's shell at p0, 1.0114 | 1.0015 | 1.0020 |
| `ce88905ab` | `ad71cd414` | none, slowest 1.009985 (Lua, p528) | 1.0019 | 1.0013 |
| `f1685b514` | `dcd5860e2` | none, slowest 1.0059 (Lua, p528; 1.0108 at first, then timed with twice the copies) | 0.9995 | 1.0024 |
| `e783d14d6` | `9f68e5fcd` | Lua at p3168, 1.0129 (first 1.0165) | 1.0014 | 1.0032 |
| `6d2597dcc` | `9f68e5fcd` | none, slowest 1.0052 (SQLite's shell, p3168) | 1.0002 | 1.0009 |
| `2d3e50e9c` | `5f20a9ca3` | none, slowest 1.0087 (musl, p0) | 1.0013 | 1.0022 |
| `a27da50f5` | `c3bb5d119` | none, slowest 1.0063 (musl, p2112) | 1.0024 | 1.0015 |
| `476c045fc` | `3204fc704` | none, slowest 1.0085 (SQLite, p3168) | 0.9997 | 1.0011 |
| `7043c9c1b` | `7bb719935` | none, slowest 1.0059 (Lua, p3168) | 1.0013 | 1.0014 |

For `0c29ec926` both sides have `pad.patch`, 64 bytes that never run at p1584: two placements of that base were one otherwise.

**What the cells over 1% are.** `placement/samples.sh` and `shell.sh` take cycle samples of both builds at all placements, and `split.py` puts
each function into those whose code differs and those whose code is `main`'s.

- **Lua on `0c29ec926`** (`lua33-0c29ec926.tsv`): 0.39% more cycles on average. The functions that the change touches have 0.05% of all
  cycles more, the others 0.42%. `.text.wf_cold_tail` and `.text.wf_warm_be` had grown by 33 bytes, which moved the 271 KB of
  `.text.wf_warm_fe` behind them by 32 bytes at seven placements.
- **A wrong guess** (`lua33-lane-checks-moved.tsv`, columns `fix`): a new field in the engine moved 90 KB of fields by 8 bytes. With the field
  elsewhere the samples were the same, 1.0046 against 1.0044.
- **The shell on `b203f8f76`** (`shell-b203f8f76.tsv`): 1.0104 at p0, and 0.9943 to 1.0052 at the others. At p0 `wf_warp_inactive_if`, which the
  change doesn't touch, has 88 samples instead of 68. In `main`'s eight builds it has 64 to 80.

buster#6775 found the same with cold code that never runs. David allowed the exception for the shell's cell on 2026-12-29.

`ce88905ab` has buster#6694 and buster#6887, so the readers of declarators that the change was in are gone, and it was timed again. It is within the
limit of 1.01 by 0.0015 percentage points; Lua reads 1.0091 at p3168 and 1.0033 on average. The exception isn't used for it.

`sweeps/ce88905ab-opt` is the same with `buster-opt -O2` and all eight corpora: none of 64 cells is over 1%, the slowest reads 1.0098 (the shell at p1584 and
musl at p3696), the mean is 1.0019, and `main` against itself reads 1.0004. Two cells were over at first, musl at p3696 with 1.0135 and c-testsuite at
p2640 with 1.010015. With twice the copies they read 1.0098 and 1.0082.

`f1685b514` adds one store to the reset of a unit. `same-code` shows that this moves four hot functions by 16 bytes, so `buster-cc` was timed again.

## Read late, from inside a function

`checks/late_reads.py`: 1,386 programs with `vector_size(N * sizeof(T))` in a member, parameter, body, typedef or object that is read while a
function is compiled. 9 places of the attribute, 11 constructs, 6 ways to hide `N`, `T` or a tag in the function and one without, and two scopes.
Both drivers of `ce88905ab` print clang's sizes and alignments in all of them. `main` at `ad71cd414` is wrong in 686, since it drops the attribute there.

## With buster#6696, buster#6916 and buster#6928

On `03f104595`, both drivers against clang 23.1.8, and gcc 13 where the two differ:

| Script | Cases | Result |
| --- | ---: | --- |
| `checks/specvec.py` | 3,327 | `vector_size` at random places among the specifiers, in eight kinds of declaration: 2,793 as clang, 462 `_Atomic` vectors refused, 72 `enum` lanes taken as gcc does. Each as on `f1685b514` |
| `checks/listvec.py` | 4,981 | 17 types by 38 values by eight ways to write an initializer: 4,761 as clang, 183 as gcc, none refused that clang takes. 20 print an address, 16 give a structure another one's or a complex number's value (buster#5564, as on `main`), one is a range that clang can't compile |
| `checks/targetvec.py` | 840 | functions with `target("avx")`, `avx2`, `avx512f` or `avx512f,avx512bw` that return 32 or 64 bytes, spelled with a direct `vector_size` in ten ways, seven lane types, the target on the prototype, the definition or both. Every lane is right in all 25 pairings of clang `-O0` and `-O2`, `buster-cc`, `buster-opt -O2` and `buster-opt --wf-opt -O2` as callee and caller, at the default `-march=x86-64`. An `int`, a function and a 16-byte vector's function behind each are right, too |

A callee without the target gives callers with it zeros in the upper lanes, so the last one notices a wrong convention.

## Lua at p3168 on `e783d14d6`: 8 KB of cold code in front of the hot code

`placement/e783d14d6/` has the samples and counters of both builds over the 33 files of Lua, base and head interleaved, fresh copies
(`samples4.sh`, `samples6.sh`), and `analysis.txt` what `an.py` makes of them.

| | p3168 | p2112 |
| --- | ---: | ---: |
| cycles | +1.32% | -0.39% |
| instructions | +0.17% | +0.17% |
| mispredicted branches | +1.94% | -0.61% |
| misses of the instruction cache | +2.13% | -0.55% |

The excess repeats, and comes from where the code lies. `wf_dm_walk_cold` and `wf_dm_apply_macs_cold`, which read headers on demand, have 43% of
it. The change doesn't touch them: at p3168 they stand at the same offset of their page in both builds, 8,192 bytes further back in the head.
At the other seven placements they take as long as `main`'s.

`grow.py` lists what stands in front of the first hot function: the change had 8,020 bytes of new cold functions there. `6d2597dcc` puts them, and
two cold functions that grew, into `.text.wf_cold_end`. Then the hot functions of `buster-cc` have `main`'s addresses at all eight placements and the
header functions at seven, with 96 bytes more at p0. In `buster-opt` none moves by more than 640 bytes, where it was up to 8,368.

The comparison of `6d2597dcc` confirms it: Lua reads 1.0022 at p3168 and 0.9992 on average.

For `2d3e50e9c` (`main` with #6965 merged) both builds have `pad.patch`, 64 bytes that never run at p2640, since p0 and p2640
put two functions on the same page offset there.

`sweeps/2d3e50e9c-opt` is the same commit with `buster-opt -O2` and all eight corpora: none of 64 cells is over 1%, the slowest reads
1.0099 (musl at p528) and the mean 1.0023, with `main` against itself at 1.0000.

`checks/streamvec.py` (302 programs) and `checks/straddle.py` (210) have vectors in declarations whose initializers are longer than a
tile of the lexer, `checks/ovvec.py` (1,103) overloaded functions with vectors as parameters. All agree with clang.

`sweeps/a27da50f5-opt`, with #6963, #6969 and #6972 merged: none of 64 cells is over 1%, the slowest reads 1.0063 (the shell at p2640) and the
mean 0.9991, with `main` against itself at 1.0002. `sweeps/a27da50f5-cc/same-code.txt` shows that both drivers have the same code at
`64bce11bb`, which changes documentation only.

`checks/paramvec.py` has vectors as parameters that ask for an alignment, in every pairing of callers and callees from clang and both
drivers. `checks/fndiff.py` lists the functions whose code differs between a sweep's base and head.

`sweeps/476c045fc-opt`, with #6973 merged: none of 64 cells is over 1%, the slowest reads 1.0091 (musl at p1056) and the mean 1.0000, with
`main` against itself at 1.0002.

`runtime/7043c9c1b-same-objects.txt` is the `same-objects` profile for what `buster-opt` generates: `speedtest1`, Lua and `radbin` compile
to the same 74 objects as with `main`'s driver, at `-O2` with and without `--wf-opt`.

`sweeps/7043c9c1b-cxx` is `buster-cxx` on libstdc++'s headers: none of eight cells is over 1%, the slowest reads 1.0047 (p528) and the mean
0.9984, with `main` against itself at 1.0001.

`sweeps/7043c9c1b-opt`: none of 64 cells is over 1%, the slowest reads 1.0078 (the shell at p2640) and the mean 1.0006, with `main` against
itself at 1.0000.
