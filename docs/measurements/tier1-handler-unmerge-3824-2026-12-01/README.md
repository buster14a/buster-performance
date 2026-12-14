# Tier 1: a dispatch loop's handlers not merged, and loops' unread values resting (#3824), 2026-12-01: not shipped

Two follow-ups to [#3872](https://github.com/buster14a/buster/pull/3872)
([its record](../tier1-dispatch-rests-3824-2026-12-01/README.md)), tried for
[#3824](https://github.com/buster14a/buster/issues/3824)'s remaining edge moves and in-block spills. Both cut counted
traffic; neither is faster on the 9700X, so neither went in. Base is main `7edaaff1a` (with #3872).

## 1. A dispatch's successors don't merge (`patches/unmerge.patch`, `unmerge-fixture.patch`)

A block that a multiway branch laid out after it enters doesn't continue its layout predecessor's ranges: it takes the
dispatch's places (its siblings' convention). sqlite3VdbeExec's handler at position 6568 (1.03 M runs) had continued
another handler's tail: each dispatch into it moved two values, stored two and reloaded three.

Callgrind with #1189's tags (the second record's method; run `x1b`, the experiment build's `BUSTER_X3824=1`, whose objects
equal this patch's), against #3872's head:

| | head (#3872) | unmerged |
| --- | --- | --- |
| speedtest1 | 2214.65 M | 2204.11 M (-10.54 M) |
| sqlite3VdbeExec | 444.96 M | 434.47 M |
| its edge tags (e h x T t U u) | 47.76 M | 36.74 M |
| its edge moves (e h x) | 10.57 M | 4.60 M |
| its in-block spills and reloads (S L) | 18.21 M | 18.58 M |
| Lua's five scripts | 3975.56 M | 3975.36 M (luaV_execute -0.2 M) |

testset_orm also changed (-42 K instructions; 6 K more in-block stores, 17 K fewer edge stores).

On the 9700X (`9700x/analysis.txt`, the second record's scripts with Lua: 33 link orders x 5 scripts x 5 rounds and 32
paddings x 15 rounds, 2,610 runs, none failed), 100 ln(head / base):

| | instructions | cycles, mean (95% interval) | slower at |
| --- | --- | --- | --- |
| speedtest1, 32 paddings | -0.46 at every padding | +0.25 (+0.08 to +0.41) | 21 of 32 |
| Lua, 33 orders | -0.00 | +0.01 (-0.33 to +0.35) | 18 of 33 |

`perf stat` at padding 0 (6 runs each, `9700x/perf-stat-s0.txt`): cycles +0.86%, instructions -0.46%, L1 instruction-cache
misses 10.61 M to 12.00 M (+13%), branch misses and L1 data misses flat. The fewer instructions cost more instruction
fetch: sqlite3VdbeExec (17,447 instructions) is larger than the 32 KB L1i, and the change moves its hot code.

## 2. A crowded loop's unread values rest at its header (`patches/experiments-loops.patch`, bit 2)

The rest rule of #3872 applied to every loop (a back edge's target, the loop from it to its last latch in layout): a value
live into the header with no use in the loop rests in its slot at the header where the loop is crowded. It targets
OP_Column's header-parsing loop (1.07 M iterations), which spills aMem and pOp and reloads two of its own values each
iteration. Callgrind: with the unmerge, sqlite3VdbeExec's S+L fell to 15.06 M, but its edge traffic rose to 52.91 M
(445.43 M in all), speedtest1 rose by 16.5 M against the unmerge alone, and Lua's scripts by up to 14 M (calls flat): the
values are stored and reloaded around every loop entry and exit, most loops running a few times.

## Files

`9700x/`: the runs (`runs/runs.txt.gz`), checks, the analysis and the counters; `patches/`; `scripts/`: the campaign
(`setup.sh`, `link.sh`, `time.sh`, `round.sh`, `chain.sh`, `analyze.c`, and the compile comparison not run to the end).
