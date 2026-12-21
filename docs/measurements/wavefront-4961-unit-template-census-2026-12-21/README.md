# Statement templates: what repeats with the same micro-ops, and what a replay path could save (2026-12-21)

Part of [buster#4961](https://github.com/buster14a/buster/issues/4961). Strict `0C` single-core compile throughput.
No engine change. A census of the statement loop on current `main`, run in a cloud container (counts only, no
timings from it), an analysis of the 14 December per-unit 9700X ticks that this repository already holds, and a
price for a learned replay path from the records' own figures.

Revisions: buster `da64b94016ebf1955bc159c2084f91431dac440a` (`origin/main` when the work started; `main` moved to
`2bca9952` during it, with no change to the lowering), buster-performance `9b80529d49fc3c5da8efb0875787be2b600465cb`
at the start and `ac7e805db1e5725a8865a5c7050a8451babc4162` when this was written.

**Question.** Real C repeats itself. Can the engine learn a statement's micro-ops once, generalize them into a
template with parameters, and replay the template for later statements of the same shape, faster than
`wf_lower_function_body_impl` and `wf_eval_expr` lower them today, without growing the hot code?

**Answer.** Not as a redesign. With a key that fixes what the output depends on, 27 to 36% of `sqlite3.c`'s
non-trivial body tokens repeat an earlier statement's micro-ops up to parameters, in short statements that are
already the cheap ones; the price below puts a learned replay at about +1 to +3% of the compile there and +2 to +4%
on `raddbg_main.c`, inside what the earlier records estimated and under the 6% bar of
[buster#5132](https://github.com/buster14a/buster/issues/5132). Two measurements on the 9700X would replace the two
terms of that price that are modelled; they are specified at the end.

## Status of what this touches

| Status | What |
|---|---|
| Implemented on `main` | the fused statement loop and `wf_eval_expr`; its hand-written short paths (`x = imm;`, `x = y;`, `return ATOM;`, `((void)(0));`, `int x = 0;`); the `WfMop` ring and the 16-wide encoder; header replay ([#5368](../wavefront-5368-md-replay-2026-12-18/README.md)), the one learned replay that ships (key: a file) |
| Experimental prototypes, never merged | shape memo census, flat path, sorted orders ([body shapes](../wavefront-4961-body-shapes-2026-12-14/README.md), [#5132](../wavefront-5132-order-by-shape-2026-12-15/README.md)); kind lookahead; fused operand routing (#5505); the branchless bundle (#5491); M1 and V4-A/C kernels; the [replay bound](../wavefront-4961-replay-bound-2026-12-21/README.md) census; this record's census |
| Proposed, stopped at a census or not started | `WfStmtPlan` ([#5318](../wavefront-5318-stmt-synth-census-2026-12-17/README.md)), 41 statement shapes ([#5484 V4-B](../wavefront-5484-v4b-stream-entropy-census-2026-12-18/README.md)), dense statement dispatch (#5276), function-body cache (#5261, a relaxed constraint), the branch-entropy ledger (#5696), the pass-boundary rule (#5697), class bytes (`docs/c-semantics-bytes.md`) |
| Historical (code deleted in #5156) | node templates and memoized node checks on the tape path (#1048, #1050), the preprocessor's expansion memo (#110) |

## Method

`patch/unit-dump-on-da64b94.patch` adds `c_wavefront_unit_dump.h` and five hook lines (`-DBUSTER_WF_UNIT_DUMP=1`,
experiment only). For every unit (one turn of the statement loop at depth 1) it writes the token kinds, token data,
each identifier's binding word, the micro-ops the unit emitted, and which kinds of other state the unit changed
(the replay census's 48 counters, in 14 categories). `tools/dump.sh` runs it and the stock `buster-wf-cc` on each
input and compares objects: identical on `sqlite3.c`, `shell.c`, `raddbg_main.c`, `lnk.c`, `radbin_main.c` and
Lua's 34 files (`SHA256SUMS`; the dumps, 3 to 30 MB each, are not stored). Both drivers were built with clang 23.1.8
and `BUSTER_HOST_ARCH=vector`'s flags on a Xeon; the container gives no timings.

`tools/ud_analyze.c` and `tools/ud_top.c` (C, `clang -O2 -Wall -Wextra -Werror`) read a dump. A unit's **key** is,
by level: its token kinds; plus each identifier's binding class (the binding word without which register, frame slot
or symbol: kind, flags and the 24-bit type); plus member names and literal values; plus identifier identities. A
unit's **skeleton** is its micro-ops with immediates left out and labels numbered within the unit. A unit is a
**repeat** when an earlier unit had the same key and skeleton. Trivial units (`}`, `;`, `{`, `break`, `continue`,
`else`, `((void)(0));`) are left out of the shares: 31.8% of `sqlite3.c`'s units, 13.6% of its tokens.

## Results (counts on `main`, `out/`)

### 1. How much repeats, by how strict the key is

Shares of non-trivial body tokens. "Seen": the key occurred before. "Repeat": and with the same skeleton.

| input | units | tokens a unit | seen, kinds | repeat, kinds | seen, +class | repeat, +class | repeat, +members, literals | repeat, exact micro-ops |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3.c` | 75,277 | 7.3 | 62.2% | 46.3% | 41.3% | 36.0% | 26.9% | 16.8% |
| `shell.c` | 17,095 | 8.7 | 67.3% | 55.3% | 54.7% | 50.5% | 23.3% | 16.7% |
| Lua, 34 files | 17,211 | 11.7 | 59.8% | 45.8% | 44.7% | 39.7% | 34.3% | 18.1% |
| `raddbg_main.c` | 111,733 | 12.9 | 75.8% | 66.1% | 57.2% | 54.3% | 36.0% | 9.4% |
| `lnk.c` | 49,248 | 9.7 | 70.4% | 57.1% | 42.3% | 40.0% | 29.0% | 11.4% |
| `radbin_main.c` | 36,169 | 8.6 | 78.8% | 70.1% | 55.8% | 54.1% | 36.8% | 16.1% |

- A key of kinds alone is not a guard: a quarter of its hits on `sqlite3.c` (62.2 against 46.3) emit other
  micro-ops. With binding classes 13% still do (41.3 against 36.0), mostly through members, whose type the key does
  not hold. The key that fixes the output is between the two right-hand columns: **27 to 36%** on `sqlite3.c`,
  36 to 54% on `raddbg_main.c`. The 14 December memo census's coarse-key shares (29 to 40% of ticks) were "seen".
- Parameters explain the immediates: on `sqlite3.c` 97.4% of repeats have every immediate equal to the earlier
  unit's or moved by a frame slot, a literal or enumerator, a label, a symbol or a member; on `raddbg_main.c` 87.1%
  (its repeats allocate frame temporaries, which the census does not trace).
- A template is rarely reused: of `sqlite3.c`'s 23,923 templates at kinds + class, 5,315 serve a second unit and
  2,514 a third.

### 2. Where the repeats are

Share of non-trivial tokens by unit length, and the share of each length that repeats (kinds + class):

| tokens a unit | `sqlite3.c` tokens | repeats | `raddbg_main.c` tokens | repeats |
|---|---:|---:|---:|---:|
| 1–4 | 8.6% | 89.7% | 3.7% | 92.4% |
| 5–8 | 25.2% | 57.0% | 9.9% | 64.4% |
| 9–16 | 35.5% | 28.9% | 16.1% | 48.8% |
| 17–32 | 21.3% | 13.0% | 21.4% | 55.2% |
| 33–64 | 5.9% | 8.3% | 17.4% | 44.7% |
| 65+ | 3.4% | 11.5% | 31.6% | 54.3% |

`sqlite3.c`'s repeats are its short statements (a hit has 6.2 tokens and 2.65 micro-ops); two thirds of its tokens
are in statements of nine tokens or more, which repeat 9 to 29% of the time. `raddbg_main.c`'s repeats are long
(15.5 tokens, 8.0 micro-ops a hit): macro expansions, as its commonest templates show (`str8_lit`, `MemoryZeroStruct`,
`DeferLoop`).

Windows of n token kinds inside units that occurred before in the file: on `sqlite3.c` 97.9% at n = 4, 78.3% at
n = 8, 46.3% at n = 16 (84.6%, 50.7%, 37.9% with binding classes); on `raddbg_main.c` 99.4%, 94.9%, 90.8%.
Hand-written C repeats phrases, not statements; the phrase is the grain `wf_eval_expr` already works at.

### 3. A finite table, in the same file and from another program

`sqlite3.c`, kinds + class: the commonest 64 templates cover 8.8% of non-trivial tokens, 256 cover 14.8%, 1,024 cover
24.6%, 4,096 cover 40.9%. A table built from another program, on type-free keys: `shell.c`'s commonest 64 hit 10.6%
of `sqlite3.c`'s tokens and all 4,697 hit 27.5%, with a further 3 to 10% whose key is in the table with another
skeleton; `lnk.c`'s on `raddbg_main.c`: 9.6% and 32.6%. This reproduces #5318's top-64 coverage from a learned
table.

### 4. The guard

Whether a unit hits (kinds + class, learned as the file goes) changes direction at 42.2% of `sqlite3.c`'s non-trivial
units and 30.8% of `raddbg_main.c`'s; 47% and 42% of runs of hits have length one. Two-bit counters indexed by the
guard's last eight outcomes (the [payoff model](../simd-payoff-model-2026-12-21/README.md)'s predictor of a guard's
mispredicts) miss 44.4% and 32.6% of units; indexed by the unit's first kind and length, 23.7% and 24.1%. That is
12.2 to 22.8 K mispredicts on `sqlite3.c` and 18.5 to 25.1 K on `raddbg_main.c`.

### 5. What else a hit changes

On `sqlite3.c` 74.1% of hit tokens are in units that change nothing but micro-ops, labels and the control frame, and
80.5% change at most frame slots, read-only data, relocations and fixups, which a template could carry. On
`raddbg_main.c` those are 28.4% and 63.7%: its hits declare locals (32.9% of hit tokens), allocate frame slots
(63.6%) and add strings (15.6%).

### 6. Compound micro-ops

The 16 commonest pairs of adjacent micro-op skeletons cover 42% of `sqlite3.c`'s micro-ops and the 64 commonest 67%
(emissions ×0.79 and ×0.66). The lowering's share of a micro-op is a store and a count; the encoder still writes
both instructions. Not pursued: under 0.1 M cycles on the lowering side.

## The 14 December ticks by occurrence (`out/occ_sqlite.txt`, `tools/occ.c`)

Input: `wavefront-4961-body-shapes-2026-12-14/9700x/census1/units_sqlite.txt.xz` (archived; blob
`e0bb3148a80362a2b3a3c4e6ff0084c7b452d4dd`), one line a unit with its 9700X TSC ticks, engine `05b17d7e8`. A shape
there is the unit's class and per-token class string. **Measured on the 9700X, analysed here.**

| a shape's occurrence | units | tokens | ticks | ticks a token |
|---|---:|---:|---:|---:|
| first | 25.1% | 43.9% | 52.2% | 52.4 |
| 2nd to 5th | 15.2% | 18.3% | 16.8% | 40 |
| 6th and later | 59.7% | 37.8% | 31.0% | 33 to 38 |

- Over half of the non-trivial body's time is in statements whose shape the file has not shown before. No learned
  path can hit those.
- Within a shape with 6 to 64 units, a unit costs 1.90, 1.21, 1.08, 1.02 times the shape's median at its first four
  occurrences and the median from then on: the hardware has a shape after three or four sightings in source order.
  For shapes with 65 or more units the first unit costs 4.05 times the median, which includes the file's cold start.
- A repeated shape still costs 33 to 38 ticks a token, three times the replay bound's 9 to 13 for a unit run again
  at once. What is left on repeated shapes is which shape comes next, not an unlearned shape.
- At equal length a first occurrence costs 1.7 to 3.2 times a sixth-or-later one (1–4 tokens: 110 against 34.2
  ticks a token; 9–16: 54.7 against 32.4; 33+: 43.3 against 18.5). First occurrences also carry first uses (lazy
  prototypes, member lookups), which this does not separate.

## Price of a learned replay path

Coefficients from the [payoff model](../simd-payoff-model-2026-12-21/README.md): 0.12 cycles a branch-free
instruction, 0.185 an ordinary one, 35 a mispredict, 0.26 M kernel cycles a MiB first touched. M: measured on the
9700X. C: counted here. P: planned, from the design sketch below. `sqlite3.c`, key kinds + class (the generous
end), templates recorded at a key's second sighting.

The path: at each non-trivial unit, find the unit's end in the kind bytes, load its identifiers' binding words, mask
them to classes, hash with the kinds, probe a table (the guard). On a hit, copy the template's micro-ops with frame
slots, labels and symbols added from the unit's operands, and advance. On a miss, lower as today and remember the key.

| row | figure | M cycles | basis |
|---|---|---:|---|
| whole compile, cold | 98.2 M instructions, IPC 2.28, 0.95 mispredicts a token | 43.0 | M |
| FUNC_BODY | 86 instructions and 0.678 mispredicts a token, 39 cycles a token | 20.4–21.3 | M |
| today's cost of the 27,434 hit units | 208–233 cycles a unit, 33–37 a token | 5.7–6.4 | hit tokens by length and occurrence (C) × 14 Dec ticks a token (M, older engine), read with the census's overhead as proportional or as 146 cycles a unit |
| less the second sighting of each reused template | 5,315 of the hits | −1.1–1.2 | C |
| key and probe at every non-trivial unit | 51,357 × about 68 branch-free instructions | −0.42 | P |
| guard mispredicts | 12.2–22.8 K × 35; the guard resolves two loads, a hash and a table load after the unit starts, so each may cost more | −0.43–0.80 | C × M |
| replay of a hit | about 50 branch-free instructions; templates (0.7 MiB) are in L2 | −0.2–0.3 | P |
| learning | a set insert at 23.9 K misses; an origin tag on every emitted immediate, or a second tagged lowering of 5.3 K units | −0.5–1.8 | P |
| first touch of the tables | about 1 MiB | −0.26 | P × M |
| hot code | 600–900 B run at every unit, in a section at its L1I ceiling: +118 B cost 0.73 M (flat path), +192 B 0.15–0.42 M (lookahead) | −0.5–1.5 | P, from M |
| **net, kinds + class** | | **−0.5 to +2.9, middle +1.2 (2.8%)** | |
| net, with members and literals in the key | hits ×0.75 | middle +0.3 (0.7%) | |

`raddbg_main.c` (FUNC_BODY 59.75 M of 153.4 M, M): hits hold 759 K tokens, 63.7% of them in units a template could
carry; by `sqlite3.c`'s ticks a token at each length those cost 13 to 15 M today. The same rows give a middle of
+5.5 M (3.6%) at kinds + class and about +2.4 M (1.6%) with members and literals in the key. This row has no
per-unit ticks of its own on record at this engine.

What the price leaves out, each against the path: a key that is sound has to hold what the lowering reads beyond
kinds and classes (which identifiers are the same object, member types, literal ranges, the unit's place in its
control frame), so every C17 rule the lowering applies becomes a rule about the key; and the body's own register
pressure (the lookahead's one extra live value cost a frame slot).

## Why the fused loop holds

1. The repeats a sound key finds are a third of the tokens and are the short statements, where the loop already
   has its short paths and where a statement's fixed cost, not its lowering, is most of it.
2. The predictor has taken the repetition already: a shape is at its steady cost after three or four sightings.
   A replay removes the instructions and the few mispredicts inside a repeated unit and adds a guard that flips at
   31 to 42% of units.
3. Half the time is in first occurrences. Those are built from phrases that have all occurred before, which is
   the level the expression parser's branches and the predictor already work at.
4. The information is not free: the key reads the same binding words the lowering reads, then hashes them, at
   every unit, hit or not.

## An experiment that would replace the two modelled terms

Two arms on the 9700X, `sqlite3.c` and `raddbg_main.c`, three placements, cold fresh process, objects identical
to the base by construction.

- **Arm T (today's cost of the hits).** The replay-bound census's per-unit timer with this record's dump, joined
  by token position in the same build; the timer's own cost calibrated on empty units. Output: cycles today in
  repeat units, by key level and by what else they change.
- **Arm K (the cost of the information).** The key and probe run for real at every non-trivial unit, branch-free,
  into a table of the learned size, and the result is discarded; the unit is lowered as today. Output: Δ user
  cycles, Δ instructions, Δ L1I misses, Δ kernel cycles against the base.

Hits are the units at a template's third or later sighting whose other changes a template can carry. Go on to a
replay prototype only if, on either input, `T(hits) − 50 cycles × hits − K − 35 × guard mispredicts` is at least 6%
of the compile's user cycles (2.6 M on `sqlite3.c`, 9.2 M on `raddbg_main.c`); otherwise abandon. Run arm K first
and stop there if it alone costs 1.5 M on `sqlite3.c` and 4 M on `raddbg_main.c`. By the price above the left side
is 1.6 to 2.4 M on `sqlite3.c` and 7.7 to 9.5 M on `raddbg_main.c`: the first is expected to fail and the second is
at the bar. Cost: two to three days and about twelve lock holds of a minute.

## Reproduce

```sh
git -C buster archive da64b94016ebf1955bc159c2084f91431dac440a src tools/wavefront | tar -x -C wf/src
(cd wf/src && patch -p1 < ../../patch/unit-dump-on-da64b94.patch)
F="-O3 -march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni -fno-strict-aliasing -Wall -Wextra -Werror -Isrc"
L="-static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info"
(cd wf/src && clang $F $L -Wl,-e,wf_cc_start tools/wavefront/wf_cc.c -o ../bin/buster-wf-cc)
(cd wf/src && clang $F $L -DBUSTER_WF_UNIT_DUMP=1 tools/wavefront/wf_cc.c -o ../bin/buster-wf-ud2)
bash buster/tools/ci/fetch-wavefront.sh wf/inputs && mkdir -p wf/inputs/raddebugger/build
tools/dump.sh "$PWD/wf"
clang -O2 -Wall -Wextra -Werror tools/ud_analyze.c -o ud_analyze && clang -O2 -Wall -Wextra -Werror tools/ud_top.c -o ud_top
./ud_analyze wf/out2/sqlite3.ud; ./ud_top wf/out2/sqlite3.ud wf/out2/shell.ud
```

The RAD Debugger units need the host's FreeType, libpng and X11 development headers. `out/NAME.analysis.txt` is
`ud_analyze`'s output and `out/NAME.top.txt` is `ud_top`'s; the second argument of each `ud_top` run is named in its
section C.
