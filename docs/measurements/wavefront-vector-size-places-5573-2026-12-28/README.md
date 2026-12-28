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

## After the reviews and seven merges

The tables above are the first version's. `fcd28c4a9` is the head after the reviews, with `main` at `5204aa485`, which has #6647, #6649,
#6657, #6658 and #6687. The same programs, and those that came later:

| Matrix | Rows | Not as clang or gcc | What these are |
| --- | ---: | ---: | --- |
| `positions` | 126 | 1 | `__builtin_types_compatible_p` with a vector |
| `operands` | 3,568 | 9 (main: 1,354) | 5 undefined results, 3 sizes that ours refuses, 1 `enum` element |
| `conversions` | 44 | 2 | two structures of different types (#6492) |
| `unevaluated`, `conditional` | 42 | 0 | |
| `d_places` | 390 | 0 (main: 201) | an attribute, a declarator and a place of the declaration |
| `convert` | 1,100 | 26 (main: 416) | a value of each type for an object, a parameter and a result of each |
| `convert2` | 3,225 | 54 (main: 768) | the same with more spellings, places and parameters |
| `atomv` | 1,204 | 35 | `_Atomic` vectors, structures and numbers: 24 compile that clang refuses, 9 are refused that it takes, 2 are undefined |
| `statini` | 4,200 | 377 (main: 447) | static initializers: 215 compile that clang refuses, 158 are refused that gcc refuses too, 4 have wrong bytes (#6664) |

The rows count `buster-cc`; `buster-opt` has the same numbers but for one undefined result of `atomv`. In `convert`, `convert2` and `statini`
"as clang" is clang alone. What is left in the first two is refused: vectors of one element that gcc refuses too, and `__builtin_abs`.
`statini.txt` shows the first 420 characters of each list.

`arity.sh` calls functions with too many and too few arguments, with vectors among them. `lanefuzz.py` over seeds 60,000 to 61,500 gives three
differences, all of one kind: an `unsigned` value beside lanes of `int`, which gcc takes and clang refuses. The script asks gcc about the whole
file, and in these three gcc stops at another line.

`wf_gates --only build,objcheck` against `5204aa485`: 1,852 objects are the same at `-O0` and `-O2`.
