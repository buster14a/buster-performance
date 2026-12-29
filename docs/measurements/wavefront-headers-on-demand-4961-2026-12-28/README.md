# Headers on demand and the parts of three designs, for buster#4961

What the integration of three independent designs into `buster`'s Wavefront compiler was measured with. The code is on
[`claude/relaxed-einstein-ylnb4l`](https://github.com/buster14a/buster/tree/claude/relaxed-einstein-ylnb4l) of buster14a/buster. The designs: headers on
demand (this record's `prototype/`), [Astra's](https://github.com/buster14a/buster-performance/tree/codex/wf4961-delta-cad166/docs/measurements/wf4961-delta-cad166)
(`codex/wf4961-delta-cad166`), and Neon's (`agy/wf0c-arch-0b243954`).

All times are from the Ryzen 7 9700X under its lock, one thread on CPU 2, whole cold processes, objects written to tmpfs. These are runs for tuning.
The sweep that decides the 1% gate comes after the review and is in the pull request.

## Against `main`

`main` at 57eacc582b against the integrated tree (db049ba6 of the branch), eight code placements, two file copies each, 49 rounds in one hold
(`parts/fin-a.tsv`, table by `parts/final.py`). `:1` compiles each file in a process of its own, the others all files in one.

| corpus | main, ms | this, ms | time | cycles | lowest to highest placement | instructions |
|---|---:|---:|---:|---:|---:|---:|
| ctest220 | 3.007 | 2.920 | 0.9717 | 0.9678 | 0.9164 to 1.0184 | 0.9608 |
| lua33 | 7.877 | 6.569 | 0.8342 | 0.8334 | 0.8289 to 0.8363 | 0.7897 |
| musl1336 | 25.101 | 18.693 | 0.7448 | 0.7421 | 0.7333 to 0.7519 | 0.6011 |
| sqlite3 | 9.419 | 9.295 | 0.9868 | 0.9865 | 0.9735 to 0.9931 | 0.9784 |
| shell | 3.691 | 3.589 | 0.9722 | 0.9710 | 0.9616 to 0.9802 | 0.9703 |
| raddbg | 35.474 | 34.939 | 0.9849 | 0.9845 | 0.9755 to 0.9919 | 0.9520 |
| radbin | 10.269 | 10.219 | 0.9951 | 0.9954 | 0.9846 to 1.0120 | 0.9858 |
| lnk | 13.267 | 13.168 | 0.9926 | 0.9924 | 0.9887 to 1.0063 | 0.9859 |
| ctest220:1 | 44.571 | 42.178 | 0.9463 | 0.9081 | 0.8968 to 0.9153 | 0.8534 |
| lua33:1 | 27.931 | 26.961 | 0.9653 | 0.9603 | 0.9534 to 0.9662 | 0.9391 |
| musl1336:1 | 396.982 | 364.117 | 0.9173 | 0.8965 | 0.8796 to 0.9138 | 0.9310 |

The single placements have 6 runs or so each, so their spread is mostly noise.

## What each part is worth

Taking out one part at a time doesn't work at this size of effect: the code's layout alone moves a build by 0.3 to 0.5%. So 32 builds each have a different
half of the parts (a 16-run Hadamard design, folded over, so that pairs of parts don't disturb the main effects), at two placements and in
two file copies. Every build then measures every part. `+` means that a compile takes more cycles without the part. The interval is 90%.

| part | from | batches, 8 corpora | one process a file, 3 cells | lines | decision |
|---|---|---:|---:|---:|---|
| `stride2`: the lexer writes tokens up to the first event | Astra | +0.30% ± 0.08 | +0.42% ± 0.18 | -222 | kept |
| `weft2`: one test for a binary operator's fast path | Astra | +0.28% ± 0.08 | +0.12% ± 0.18 | +25 | kept |
| `num2`: hexadecimal integers eight at a time | Astra | +0.17% ± 0.08 | +0.11% ± 0.18 | -48 | kept |
| `press4`: register numbers placed by permutes | Astra | +0.13% ± 0.08 | -0.04% ± 0.18 | -39 | kept without its scatter |
| `logic3`: `#if F(4, 3)` in the macro's body | Astra | +0.12% ± 0.08 | +1.25% ± 0.18 | +311 | kept |
| `flat1`: one map for flat structures' rows | Astra | +0.01% ± 0.08 | 0.00% ± 0.18 | -129 | kept |
| `seed2`: fingerprints of predefined names | Astra | -0.01% ± 0.08 | +1.72% ± 0.18 | +20 | kept |
| `shelf10`: raw tokens behind the headers' text | Astra | -0.08% ± 0.08 | +1.07% ± 0.18 | +174 | kept |
| `mesh1`: flat macro calls | Astra | 0.00% ± 0.08 | -0.01% ± 0.18 | +64 | left out |
| `map3`: initializer rows | Astra | -0.08% ± 0.08 | +0.12% ± 0.18 | +229 | left out |
| `wave1`: runs of `#if defined` | Astra | -0.11% ± 0.08 | +0.36% ± 0.18 (musl +1.8%, the others -0.3 and -0.5%) | +135 | left out |
| `neon`: five small pieces | Neon | -0.12% ± 0.08 | -0.28% ± 0.18 | +19 | see below |

`parts/effects-batches.txt` and `parts/effects-single.txt` have every corpus, user cycles, instructions, mispredictions and L1I misses, and beside the
designed builds `main`, its earlier revision 1c4e6c05de (`pin`), Astra's own prototype on that (`astra`), and the tree with and without the
scatter (`head`, `label`). Astra's `shuttle3` and `wake6` came earlier and carry later code, so they were not switched. Astra's own trials after
`shelf10` (`quiver`, `hull`, `courier`, `post`, `edge`) didn't pay by its own measurements and were not taken.

A second design switched the small pieces (`parts/effects-small-pieces.txt`, eight or nine cells):

| piece | effect | decision |
|---|---:|---|
| skip over an untaken `#if` four blocks at a time | **-0.32% ± 0.06** (`sqlite3.c` -0.65%), with 0.2% fewer instructions | `main`'s loop |
| shorter test for keywords' other spellings | -0.07% ± 0.06 | `main`'s |
| clearing a buffer only when it is needed | -0.01% ± 0.06 | `main`'s |
| 32-byte copies of names into the string table | -0.02% ± 0.06 | `main`'s |
| `({ })` saves as many control frames as it has tokens | +0.06% ± 0.06 (`shell.c` +0.34%) | kept |
| relocations written four at a time | +0.03% ± 0.07 | kept: one function for three loops |
| ... and with plain instead of masked stores | -0.01% ± 0.09 | masked, which is shorter |

## Findings for other work

- **A masked scatter of 16 lanes takes 17 cycles on Zen 5 whatever its mask** (`parts/sc.c`), four stores from two registers under 5. A gather of
  8 lanes takes 7, eight scalar loads 5.4 (`parts/ga.c`).
- **Fewer instructions were no guide.** The loop over four blocks saves 1% of `sqlite3.c`'s instructions and costs 0.65% of its cycles.
- **A scan with a guess per token is worth a vector.** Whether an `&` is an operator was a branch for each one. Decided for 64 tokens at once it took 0.4%
  of `sqlite3.c`'s cycles away (`parts/profile.txt` has the functions before that).
- **A harness that rotates its arms must drop the first process after a change of input.** That one finds the inputs cold, 2 M kernel cycles
  more. With 15 arms and a step of 5 the same three were always first, and looked 2% slower.

## Checks

- Every object of all eight corpora is `main`'s byte for byte, in batches and one process a file, with `buster-cc`, and with `buster-opt` at `-O0`, `-O1`,
  `-O2` and `-O2 -march=znver5`; and the AVX2 version's are the Zen 5 version's (`checks/ocmp.py`).
- 5,100 random batches of the value fixtures, with other orders and repeated files, each object against the file's alone (`checks/shuffle.py`); 600 random projects
  with their own headers against `main` (`prototype/tools/fuzz_headers.py`); 60,000 random functions full of `&` (`checks/ampf.py`).
- All of `wf_gates`: the fifteen default ones, `msan,equiv`, `tsan,csmith,number,gen`, and the AVX2 version's two halves.
- `checks/main-batch-bugs.sh` reproduces three mistakes of `main`'s batches that this work removes: silent wrong code when an included header changes a macro
  for one file only, a refusal of more than 131,072 names in one batch, and bytes of source text in `.rodata`'s padding.

## After the review: declarations that depend on their context (2026-12-29)

The first version left a header's declaration out of a file that didn't name it, once an earlier file had compiled it. The review of
[buster#6826](https://github.com/buster14a/buster/pull/6826) said that such a declaration can be invalid in the later file. It was right: 7 of the
20 projects in `checks/contexts.py` compiled in a batch, although `main` refuses them. Now a part of a header leaves declarations out only in a
context in which all of them compiled before: the same parts behind each name that it mentions, and behind each that those mention.

What that costs, on the 9700X (`contexts/cycles.txt` by `contexts/run.py`: one placement, runs in random order, user and kernel cycles, medians), for
all files in one process against `main` of the time:

| corpus | the unsound rule (6632f812) | first sound version (113b0268) | 08582162 | instructions at 072cadd1 |
|---|---:|---:|---:|---:|
| musl1336 | -26.7% | -22.2% | -23.0% | 0.639 |
| lua33 | -16.1% | -12.4% | -12.8% | 0.817 |
| ctest220 | -4.0% | -0.7% | -1.4% | 0.986 |

How the cost came down, in counted instructions of musl's batch (`main`: 287 M, the unsound rule: 173 M):

| step | musl | what it does |
|---|---:|---|
| "something stands before it in the tile" counts as an unknown context | not counted | 2,525 parts compiled again |
| the text before it is split into declarations, too | 188.0 M | 501 parts: only those that use a name which that text declares |
| who uses whom is a matrix of bits, the active parts a set | | a context is an AND of a few 64-byte rows, not a walk of lists |
| a header's first reading as text counts as its check, and a kept walk keeps its contexts | 184.8 M | 332 parts |
| a part in a new context joins the tile as text at once | 182.2 M | no search for what it mentions |
| strict modes ask for redefinitions through the sets (#6795) | 186.2 M, with `main` at 291.6 M | 191.5 M before |

- **A fuzzer has to be tried on broken compilers.** The first one for contexts (`checks/fuzz_contexts.py`) made random projects and found nothing in
  1,200 of them. It found nothing either in four compilers that each lacked one piece of the rule. With one changed line in files that compile, and with
  names that are declared once and used by what follows, it finds 8 to 27 faulty projects of 150 in each of them, and none in the real one.
- **Objects of what should have been refused** can depend on declarations that nothing names: `main` accepts a second `struct s` and takes its size from
  whichever was needed first. The fuzzer asks clang before it counts an object that differs.
- The call-graph check (`./build.sh check-call-graph`) isn't part of `wf_gates`, but CI has it.

## The gate's sweeps

`wf_bench --sweep` on the 9700X, head 26917b5f8d over `main` at 380f326ce8, eight placements of four copies each. Below 1 is faster. Both pass the 1% gate.

| corpus | `buster-cc` mean | slowest placement | `buster-opt -O2` mean | slowest placement |
|---|---:|---:|---:|---:|
| sqlite3 | 0.9865 | 0.9970 | 0.9963 | 1.0014 |
| shell | 0.9716 | 0.9742 | 0.9924 | 0.9988 |
| lua33 | 0.8594 | 0.8639 | 0.9120 | 0.9148 |
| musl1336 | 0.7245 | 0.7265 | 0.8676 | 0.8800 |
| ctest220 | 0.9920 | 0.9986 | 0.9556 | 0.9608 |
| raddbg | 0.9824 | 0.9846 | | |
| radbin | 0.9907 | 0.9938 | | |
| lnk | 0.9891 | 0.9901 | | |

`sweep-cc/` and `sweep-opt/` have the reports, manifests and raw samples.

The same once more for c4bbcf09ab over 43a1502876, with the fixes of the next section and nine more pull requests of `main` on both sides (`sweep-cc-c4bbcf09/`,
`sweep-opt-c4bbcf09/`). Both pass.

| corpus | `buster-cc` mean | slowest placement | `buster-opt -O2` mean | slowest placement |
|---|---:|---:|---:|---:|
| sqlite3 | 0.9882 | 0.9943 | 0.9987 | 1.0031 |
| shell | 0.9716 | 0.9750 | 0.9951 | 0.9985 |
| lua33 | 0.8592 | 0.8618 | 0.9130 | 0.9169 |
| musl1336 | 0.7281 | 0.7328 | 0.8652 | 0.8711 |
| ctest220 | 0.9900 | 0.9918 | 0.9577 | 0.9608 |

## Two faults found after the review was clear

`main` got its check of repeated declarations (#6665) while the sweeps ran. The fixture's rows for it, new with that merge, failed: a batch accepted
`extern long v;` and `extern int v;` in two headers. Both faults were older than the merge and filed a check under the wrong context:

- The number of waiting headers was only written in units where some waited, so a unit without any had the number of the one before.
- A header was split into declarations before the unit in front was entered, and so didn't learn that it used names of that one's own text.

Why 1,200 random projects and 1,263 pairs had not shown them: every file in them had a header in common with the others, so in hardly any of
them nothing waited. `checks/pairs.py` (72 ways to declare one name, in pairs over two headers and the file's own text) was blind for the same reason
until a header included the common one only where it needs it. The fuzzer now also reads each header of the last file alone first, one to three
times. On the compiler with the first fault the pairs then differ in 384 of 94,210 batches. After the fixes: 0 of 746,730 and 0 of 2,800 projects.

The same merge brought a reader of a tile's values that took the wrong one of two buffers. It compiled, and was only slower: equal parameter lists
counted as different. The buffer has another name since, so that the next such line doesn't compile.

#6786 then merged without a conflict and used the tile's second buffer of kinds, which has the depths of parentheses in this design: 427 of musl's
1,336 files didn't compile at `-O2`. `checks/commas.py` compares random functions with commas in every kind of bracket with `main` (#6844): 0 of 50,000 differ.

## Files

- `prototype/`: the report, tools and results of headers on demand as a prototype on 1c4e6c05de, with the measured ceiling of such designs.
- `parts/`: the harness (`loo.c`, `loo4.sh`), the switches (`toggle.py`, `alt.py`), the designs and builds (`fact.py`, `fact2.py`, `facb.py`), the regression
  (`facr.py`), the runs (`fac-a.tsv` batches, `fac-b.tsv` one process a file, `fac-c.tsv` small pieces, `fin-a.tsv` against `main`), and what split the
  result into commits (`series2.sh`, `lost.py`, `mkseries.py`, `sertest.py`, `commits.sh`). A row is `corpus round arm copy wall_ns cycles:u cycles:k
  instructions:u branch-misses:u l1i-misses:u faults`.
- `contexts/`: the cost of the sound rule on the 9700X.
- `checks/`: what compared the compilers, `contexts.py`, `fuzz_contexts.py`, `pairs.py` and `later.py` (63 forms of use whose type is completed behind them, in 1,263 pairs of files), and `nested.py`, 60 made-up files over 40 headers that include each other in turn: 8 ms instead of 41 for `main`
  on the cloud machine.

The scripts name this session's directories. They are here to be read, not to be run as they are.
