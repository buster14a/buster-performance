# The directive handler at `931c5d5a8` (buster#4961, L-dir handler)

The owner chose the directive handler after the PP profile (`../../9700x/pp/`). This record measures it at the head
and sizes what an incremental change could still take. All runs are on the 9700X under the host lock, on
`sqlite3.c`.

## Where it stands

**Sub-stages.** `../directives/substages.patch` applied to the head (`counts/stages-sub-1.txt`, `-2.txt`;
`--perf-stages 5`, warm). With the ledger's correction of about 94 cycles and 145 instructions per extra stage switch
(22,466 a compile, half to each side), the handler's own part is:

| measure | value |
|---|---|
| cycles | 2.25 M (3.31 M raw) |
| instructions | 4.36 M |
| mispredicts | 48.8 K |
| calls | 6,522 |
| per call | about 345 cycles, 670 instructions, 7.5 mispredicts |

That is the ledger's figure at `37bbb96bf`, unchanged.

**By directive** (`../directives/directive-timing.patch` with counters added, `patches/dtim2.patch`, five cold
compiles, `counts/timing-*.txt`). Runs 2–5 agree; run 1 is the first after the build. One TSC tick is 1.461 cycles.

| directive | count | ticks each |
|---|---|---|
| integer `#define` | 2,739 | about 158 (218 measured, less the patch's second registration) |
| `#define` with a body | 2,029 | 186 |
| `#ifdef` / `#ifndef` | 3,007 | 70 |
| empty `#define` | 579 | 182 |
| `#endif` | 2,358 | 36 |

**Where calls come from:**

| entry | calls |
|---|---|
| `wf_consume_special_rare` | 3,605 |
| `#` at a line start | 1,496 |
| after a block comment | 1,189 and 232 |

The lexer stops at a directive 795 times.

**New names.** Most defines register a name the identifier table has not seen:

| define kind | new | already seen |
|---|---|---|
| integer | 2,631 | 108 |
| empty | 555 | 24 |
| with a body | 1,624 | 438 |

Across all defines about 89% are a name's first sighting.

## What an incremental change could still take

- **The dispatch is at its entropy floor; the tail is not, but two mask-step forms of it lost**
  (`patches/dtim4.patch`, `counts/tail-census.txt`, `profile/lbr-mispredicted-taken.txt.xz`).
  - The dispatch's entropy is 2.82 bits, or 2.07 bits given the previous kind. That leaves about 6.9 K misses for
    the best guess given the previous kind.
  - Scaled by their share of the handler's mispredicted taken branches, the dispatch line (1690) comes to about 6
    to 8.5 K of the 48.8 K, at its floor.
  - 57.4% of directives are followed by another. Knowing the directive's kind and the blank lines after it, the
    tests after a directive would still miss about 6.8 K times: 3.7 K for the "directive follows" test and 3.1 K for
    the blank-line test.
  - Their lines (1935, 1940) scale to about 12 to 19 K, two to three times that floor.
  - The two mask-step forms below and the ledger's earlier one gave back the misses they saved: the mask chain
    sits ahead of the dispatch.
- **Registration is a cache miss.**
  - A first integer registration costs about 80 ticks against 42 when repeated (runs 2–5; 220 against 60 in the
    cold first run).
  - Net of about 17 ticks of timer overhead, the whole integer registration is about 63 ticks × 2,739, 0.25 M
    cycles. Its first-touch part, the gap, is about 0.15 M.
  - `wf_t1_intern_24_entry_cold` is almost all on the defines' path (`profile/intern-callers.txt`).
  - Its probe chains are short: 8,850 probes over 7,049 calls, no growth (`counts/t1-probes.txt`).
  - Half of its samples land just after the load of a T1 set's generation field: the miss on a random slot of a
    1 MB table.
- **The rest.** `define_full`'s scalar integer detection and the `#ifdef` lookups would give about 0.1 M each.
- **Tried again: the tail as one 64-byte mask step** (`patches/ldv.patch`, `arms/arms-ldv.txt`, one binary).
  - Both steps: 5 K fewer mispredicts, but `LEX` 9.82–9.87 M against 9.56–9.63 M off.
  - After `#` alone: `LEX` +0.15 M, though only 55 K more instructions. The mask chain sits ahead of the dispatch,
    which then resolves about 11 cycles later.
  - This repeated an experiment the ledger had already refuted (`LEX` +0.02 to +0.12 M then). I missed that entry
    before building.

## Verdict

The handler's incremental levers add up to about 0.3–0.5 M against its 2.25 M: the tail's excess over its floor,
part of registration's 0.25 M, and about 0.1 M each in `define_full` and the `#ifdef` lookups. Each needs the work of a structural
change: avoiding the first touch of a new name's hash slots, or a vector integer path. None comes near the ledger's
stop rule of 80 cycles a visit, against 345 now.

**The L-dir handler row is refuted for incremental work.** What remains is the ledger's shared index: one pass that
finds comment, string and directive positions, with the main loop, the warp and directive handling working from it.
By the ledger's arithmetic it pays only if directive handling also drops by about half.
