# A random-program differential for the tape path's register homes (buster #3820)

A generator of random C programs and a runner that compiles each with buster's
tape path (`-c`, the default since buster #4132) and with clang, runs them and
compares. It is aimed at register homes (buster #3820, design #3817), which keep
up to five of a function's most-named int, unsigned, long and pointer locals
and parameters in rbx and r12 to r15.

| File | What it is |
|---|---|
| [gen.c](gen.c) | The generator: `gen SEED [--trace] [--pin-offsets] > p.c` |
| [run.c](run.c) | The runner: builds `gen` and `lib.o`, then for each seed generates, compiles, links, runs and compares |
| [lib.c](lib.c) | Helpers every build of a seed links, compiled by clang -O2 |
| [faults/](faults/) | The planted faults, as patches to the homes branch at `d1e27281` |
| [results/](results/) | One line a seed for each run below |

## Running it

On a Linux x86-64 host with AVX-512 (buster's host requirement) and clang on
`PATH`, from any directory:

```sh
H=path/to/buster-performance/docs/measurements/tape-homes-fuzz-3820-2026-12-05
clang -O2 -o run "$H/run.c"
./run --buster path/to/buster/build/compiler --source "$H" --out fuzz-out \
      --from 1 --count 10000 --jobs "$(nproc)" --pin-offsets
```

`--g` adds `-g` to buster's compile and checks its object with
`llvm-dwarfdump --verify`. `--ubsan` adds a fourth build, clang -O1 with
UndefinedBehaviorSanitizer stopping at its first report, whose run must match
clang -O0's (status `ub` otherwise, a fault of the generator). It costs more
than half the throughput, and a seed's program is the same whichever compiler
is under test, so one `--ubsan` run covers the seeds for all of them. `--keep`
keeps every seed's files, not only those of seeds that aren't ok. The runner
prints a count for each status and one line for each seed that is neither ok
nor a bail, and writes `fuzz-out/results.tsv`.

Use `--pin-offsets` while buster #4237 is open (see below). Without it, about
half the seeds differ on main through that one bug (97 of seeds 1 to 200 at
`591953a4`, none of them with it), which would hide every other difference.

On the shared Ryzen 9700X, run the build and the differential through the host
lock (`EXCLUSIVE_OWNER=... ~/buster-fast-bench/exclusive.sh COMMAND`), as
buster's `AGENTS.md` says. The runs below were in a cloud container with
AVX-512 (4 cores), where 4 jobs take about 7.5 seeds a second, or 3.7 with
`--ubsan`; nothing here is a timing.

### Against the homes branch

```sh
git -C buster fetch origin claude/gallant-einstein-adh2x7
git -C buster checkout --detach FETCH_HEAD
(cd buster && ./build.sh --config Release)
./run --buster buster/build/compiler --source "$H" --out homes-out --count 10000 --jobs "$(nproc)" --pin-offsets
```

A planted fault: `git -C buster apply "$H/faults/fault-a.patch"`, rebuild, run.
The patches are against `d1e27281`: check that commit out first, or try
`git apply --3way` on a later head.

### Triage of one seed

```sh
fuzz-out/gen 9 --pin-offsets --trace > t.c
buster/build/compiler -c --tape t.c -o t.o && clang t.o fuzz-out/lib.o -o tb && ./tb > b.txt
clang -O0 -w t.c fuzz-out/lib.o -o tc && ./tc > c.txt
diff b.txt c.txt | head
```

Each line of the trace is a `mix`'s source line, its value and a hash of
every global, so the first differing line is the first statement at which the
two builds part (or just after the statement that wrote a global differently).

## What a seed is

One translation unit of 6 to 14 functions, a `main` that calls each and prints
a checksum after each, then `end` with the final checksum and some globals. It
exits 0. One seed in 150 adds a function of about 32,768 or about 262,144
tokens, the census's limit on a body before and after the homes branch's
`929709e8`.

What the programs put in front of homes (gen.c's header has the list):

- many scalar locals and parameters of mixed int, long, unsigned and pointer
  types, under every spelling (typedefs, `int long`, `signed`, `register`,
  `__typeof__`), and functions of up to twelve parameters, some on the stack;
- locals whose address is taken (`&x`, `&(x)`, `REF(x)` through a macro,
  `& /* comment */ x`, `&*&x`, runs of up to four parentheses as in
  `&(((x)))`, `&(&(x))[0]`, `&*(&((x)))`), kept in pointers and written
  through by callees, both buster's and lib.c's, or written through their own
  address (`(&(x))[0] = ...`, `*&((x)) = ...`);
- pointers' elements and members behind a parenthesis (`&(p)[0]`,
  `&((p))[0]`, `&(k)->y`), which since `d1e27281` the census doesn't count as
  addresses of `p` or `k` (it still marks `p` in `&((p))[0]`, which is safe);
- shadowing in nested blocks, statement expressions and `for` loops;
  redeclaration in sibling blocks with other types (char, _Bool, double,
  records, arrays); names that are also labels and members;
- recursion and call chains; callbacks called from clang -O2 code; variadic
  functions with integer, double and pointer arguments;
- switch, goto (forward, backward, out of loops, into a block past a
  declaration), labels, early returns inside loops and switches;
- statement expressions, record locals and parameters by value, doubles;
- setjmp/longjmp, _setjmp/_longjmp and sigsetjmp/siglongjmp, thrown from a
  recursive function;
- in about one function in seven, empty asm statements (one with rbx and r12
  clobbers), which stop that function's census, so those functions test that
  its refusals keep them correct, and binary `&`s after a `)`, which the census
  reads as addresses (see "The census and `) & (`" below); the rest write such
  an `&` as `& (0UL | ...)`, which keeps their homes.

lib.c's helpers check the convention from the other side:

- `lib_guard(f, arg, &result)` fills rbx, rbp and r12 to r15 with known
  values, calls `f`, and returns a mask of those that came back changed;
- `lib_rsp_mod16()` returns its caller's stack pointer at the call modulo 16;
- `lib_drive` calls an eight-parameter callback from clang -O2 code that keeps
  its own state in callee-saved registers, and passes int arguments whose
  upper halves are left as the ABI allows;
- `lib_set_*` write through pointers from code buster didn't compile.

The mask, the alignment and lib_drive's result go into the checksum.

On seeds 1 to 100 (97 of them on the tape path), the homes branch at
`d1e27281` gave 1,105 of the 1,343 functions (82%) at least one home and 541
all five, 4,417 homes in all (by the pushes after each prologue's
`mov rbp, rsp`).

### No undefined behaviour

The programs are free of UB by construction, so that any difference is the
compiler's:

- unsigned arithmetic only wraps; each signed expression carries a bound, and
  `%` reduces it before an operation could overflow; signed locals hold at most
  2^20 (int) or 2^40 (long) after each assignment;
- doubles stay below 2^42, so their conversion to long is defined;
- every local is initialized where it is declared; a goto into a block assigns
  the variable it skips before anything reads it;
- loops count a counter the body can't write, to at most six; each call from
  `main` gets 3,000 calls of fuel, so recursion and chains end;
- indices are reduced into range; a pointer points into the middle of a global
  array (at most 15 elements either way) or at an object that outlives it;
- one expression has at most one call, and its other operands are locals whose
  address is never taken, so C's unspecified order of evaluation can't change
  a result;
- after setjmp a function writes only volatile locals, locals declared after
  it and globals;
- no address goes into a checksum.

Two checks hold this up: clang -O0 and clang -O2 must agree on every seed
(status `oracle` otherwise), and with `--ubsan` the program must run clean
under clang's UndefinedBehaviorSanitizer. Main's 10,000 seeds below passed
both. An earlier version of the generator failed the first on one of 7,400 seeds
(seed 4038): a callback's int parameter, which holds any value lib_drive
passes, could have its address taken, and a read through that address assumed
the usual bound and overflowed in a multiplication. The generator now never
takes such a parameter's address, every run below is from the fixed version,
and `--ubsan` would catch the same fault directly.

The programs are also free of everything clang warns about by default (fully
parenthesized operators, explicit casts, no tautological or constant
comparisons, no `2 ^ N`), because the tape path leaves a unit that would warn
to the full pipeline.

A seed's program is defined by gen.c built with clang (which evaluates a
call's arguments left to right); `run` builds it that way.

## What the runner checks

For each seed, in `OUT/SEED/`:

1. `gen SEED` writes `p.c`.
2. buster compiles it with `-c --tape` (and `-g` with `--g`), with no `-W`
   option: any `-W` but `-w` sends a unit to the full pipeline before the tape
   path reads it. `BUSTER_TEST_TAPE_BAILS` names a file the runner creates
   empty first. The driver appends a line to it only when the tape path leaves
   the unit to the full pipeline, so it must still be empty. An empty file
   also results when the path is never tried, so the object's `.comment` must
   also hold `buster tape`, which only the tape path writes. (A plain `-c -g`,
   without `--tape`, is one such case: at `591953a4` and `d1e27281` it goes to
   the full pipeline and leaves the file empty.)
3. clang compiles it at -O0 and at -O2 (`-w`).
4. Each object is linked with `lib.o`, run under a 20-second timeout, and the
   three runs' output plus exit status or signal are compared.

| Status | Meaning |
|---|---|
| ok | the three runs agree |
| DIFF | buster's run differs from clang's, and clang's two agree |
| oracle | clang -O0 and -O2 disagree: a fault of the generator |
| bail | the tape path left the unit to the full pipeline (its reason follows) |
| not-tape | no bail line, but the object isn't the tape path's |
| compile | buster failed |
| dwarf | with `--g`, `llvm-dwarfdump --verify` rejected buster's object |
| clang-fail, gen-fail | a fault of the generator |
| ub | with `--ubsan`, the sanitized run stopped or differed: a fault of the generator |

## Results

### A tape-path bug on main: buster #4237

The first run (seeds 1 to 40, at `3866c56d`, with an earlier version of the
generator) had 20 DIFFs. All 20 are one bug,
filed as [buster#4237](https://github.com/buster14a/buster/issues/4237): an
address at a constant nonzero offset (`&GL[6]`, `&gs.a`, `&p[2]`, `&k->y`) is
kept pending as a base plus an `add`, and that `add` is emitted between the
`cmp` and the `jcc` of a later `?:`, `&&` or `||` in the same expression, so
the branch reads the add's flags:

```
cmpq   $0x1,-0x8(%rbp)       <- b < 1
mov    %rax,-0x10(%rbp)
addq   $0x30,-0x10(%rbp)     <- &GL[6]'s offset
jge    ...                   <- reads the add's flags
```

`--pin-offsets` routes such addresses through `lib_pin_*`, identity functions
in lib.c, and changes nothing else: a seed gives the same program but for
those wrappers. With it, the same 40 seeds had 39 ok and 1 bail.

### Main, 10,000 seeds

Main at `591953a4`, seeds 1 to 10,000, with `--pin-offsets --ubsan`, 4 jobs,
2,723 s ([results](results/main-591953a4-1-10000.tsv)):

| ok | DIFF | oracle | ub | bail | not-tape | compile | other |
|---|---|---|---|---|---|---|---|
| 9,738 | 0 | 0 | 0 | 262 | 0 | 0 | 0 |

No differences. Every bail is one of the three warnings clang doesn't give
(see "Conservative bails" below): 192 for literal XOR, 58 for a truth compared
with a constant, 12 for a comparison of an object with itself. The same 10,000 seeds ran clean under UBSan and agreed
between clang -O0 and -O2, so they are the certified set for the homes run
below.

An earlier version of the generator (before the parenthesis runs, the writes
through a name's own address and the 262,144-token functions) ran seeds 1 to
10,000 on main at `fe606dc7` with the same result: 9,736 ok, 0 DIFF, 0 oracle,
0 ub, 264 bails, all conservative.

### The homes branch

`claude/gallant-einstein-adh2x7` at `d1e27281`, the same seeds with
`--pin-offsets`, 4 jobs, 1,341 s
([results](results/homes-d1e27281-1-10000.tsv)):

| ok | DIFF | oracle | bail | not-tape | compile | other |
|---|---|---|---|---|---|---|
| 9,738 | 0 | 0 | 262 | 0 | 0 | 0 |

No differences, and seed for seed the same statuses as main: the same 262
conservative bails and none for "the address of a home", so on these programs
the census missed no address. Seeds 1 to 1,000 with `--g` (each object checked
by `llvm-dwarfdump --verify`): 966 ok, 0 DIFF, 0 dwarf, the same 34 bails
([results](results/homes-d1e27281-g-1-1000.tsv)).

The branch then merged main: its head `d0dfd54a` is `d1e27281` plus a docs
commit and main at `591953a4`. On the same 10,000 seeds it gave the same, seed
for seed: 9,738 ok, 0 DIFF, 262 bails
([results](results/homes-d0dfd54a-1-10000.tsv)). The fault patches apply to it
unchanged.

### Planted faults

Each fault is a patch to the homes branch at `d1e27281`
([faults/](faults/)), built with `./build.sh --config Release` and run on
seeds 1 to 200 with `--pin-offsets`. A DIFF counts as a crash when buster's
build of the seed died on a signal, a timeout when it ran past 20 s, and wrong
output when it exited with another checksum.

| Fault | Patch | ok | DIFF | bail | How the DIFFs show |
|---|---|---|---|---|---|
| none (the homes branch) | | 192 | 0 | 8 | |
| (a) a return skips one restore: each function's first return leaves rbx as it is (`mov rbx, [rbp - 8]` made a nop) | [fault-a](faults/fault-a.patch) | 51 | **141** | 8 | 90 crashes, 2 timeouts, 49 wrong output |
| (b) a home for an address-taken name: the census no longer marks a name whose address is taken (`&x`, `&(x)`, `&((x))`) | [fault-b](faults/fault-b.patch) | 4 | 0 | **196** | none: 193 of the bails are the homes branch's backstop, "the address of a home" |
| (b2) as (b), with that backstop replaced by the address of the home's frame byte | [fault-b2](faults/fault-b2.patch) | 12 | **180** | 8 | 30 crashes, 1 timeout, 149 wrong output |
| (c) one register fewer pushed than restored: the last push of the prologue made a nop | [fault-c](faults/fault-c.patch) | 0 | **192** | 8 | 153 crashes, 7 timeouts, 32 wrong output |

The differential catches each. For (b) the compiler catches it first: the
homes branch's `tape_cc_address` leaves a unit that takes a home's address to
the full pipeline, and the runner reports 193 of 200 seeds as bails for that
reason (196 bails in all, against 8 for the homes branch). (b2) removes that
backstop to show the wrong code the census fault alone would give.

On the unpatched branch, then, a bail for "the address of a home" is itself a
finding: the census missed an address that the backstop caught. It costs no
correctness, but it is a census bug. Count bails by reason with
`grep -P '\tbail\t' OUT/results.tsv | cut -f3 | sed 's/ [^ ]*p\.c$//' | sort | uniq -c`.

An earlier version of these patches, at `992a2605` and with an earlier
generator, gave the same picture: (a) 150 DIFFs, (b) 189 bails, (b2) 167
DIFFs, (c) 192 DIFFs of 200.

The bails common to every row are the conservative ones below.

## Other observations

### The census and `) & (`

The census reads an `&` after a `)` as unary: a `)` can end a cast, so it isn't
an operand. A binary `&` whose left operand ends with `)` is then read as an
address: `(a + b) & (x)` marks `x` as address-taken. This is safe, but loses
homes in common code such as `(v >> 4) & (mask)`.

At `992a2605` it cost more: `(a + b) & ((x))` read as `&((x))`, which the
census couldn't follow, so the function got no homes at all. Before the
generator wrote most of those `&`s as `& (0UL | ...)`, 151 of 427 functions on
seeds 1 to 30 had homes there; after, 314. Since `929709e8` the census follows
the run of parentheses, so `(a + b) & ((x))` costs only `x`: in a probe
function of five candidates, `d1e27281` gives the other four homes and
`992a2605` gave none.

### Conservative bails

About 2.6% of seeds (262 of main's 10,000) leave the tape path for warnings
clang doesn't give for the same unit (`clang -fsyntax-only` prints nothing):

- "a comparison of an object with itself (-Wtautological-compare)": the tape
  path folds `0 ? 0 : q` to `q` before it checks `(0 ? 0 : q) < q`;
- "a truth compared with a constant other than 0 or 1
  (-Wtautological-constant-out-of-range-compare)";
- "literal XOR the full pipeline checks (-Wxor-used-as-pow)".

They cost coverage, not correctness.

## Provenance

gen.c, run.c and lib.c are this session's own work. gen.c's `next_random` is
SplitMix64, written from Sebastiano Vigna's public-domain reference
(https://prng.di.unimi.it/splitmix64.c; notice in this repository's
`LICENSES/SplitMix64.txt`). The checksum's `mix` uses the 64-bit FNV prime
and the golden-ratio constant. The fault patches change buster's
`src/buster/compiler/c_tape_cc.c` and `c_tape_values.c` at `d1e27281`, under
buster's terms.

Compilers: buster Release builds, with buster's `./build.sh --config Release`,
of main at `591953a4` (the 10,000 seeds; `fe606dc7` for the earlier 10,000 and
`3866c56d` for the first run) and of `claude/gallant-einstein-adh2x7` at
`d1e27281` and `d0dfd54a` (`992a2605` for the earlier fault table); Ubuntu
clang 23.1.6 as the oracle and for lib.c.
