# Tier 1: a phi operand's tie (buster#2553, PR buster#3761)

[buster#3761](https://github.com/buster14a/buster/pull/3761) makes two changes:

- **`tier1_cfg_ties`.** A phi's hint that names no register at a definition counts as no hint, so the definition's
  tie names its dying operand's register.
- **The CFG consumer.** A value that a phi passes to a return takes no tie.

This record holds the bisection that found why `luaV_execute` swapped `pc` and `i` on every dispatch, the callgrind
counts by origin tag, the 9700X's runtime and compile time, and a layout control for speedtest1.

## 1. The regression, bisected

`arithmetic.lua` under `--tier1` (`scripts/cloud/arith.sh`: Lua 5.4.8's 33 units by `--tier1 --lanes 1 -march=x86-64
-c`, linked non-PIE by clang, callgrind, Lua's hash seed fixed):

| main | instructions | `luaV_execute` |
| --- | ---: | ---: |
| `8e4d3287` (2026-11-26) | 866.03 M | 865.20 M |
| `2b477f6c` | 954.90 M | 954.07 M |
| `703ab912` | 954.90 M | 954.07 M |
| `c1d531dc` (2026-11-28) and `3c81242b` (2026-11-29) | 954.46 M | |

`scripts/cloud/autobisect.sh` searched the first-parent merges between `8e4d3287` and `2b477f6c` (incremental
Release builds, `lvm.c` compiled, `mov %r11,` lines counted in `luaV_execute`; `bisect/autobisect.log`). The first bad
merge is `8cfefb2d`, #3656 (frame addresses sunk to their one selected use). Across it, `luaV_execute`'s swaps through
r11 went from 7 to 44, and its rip-relative `lea`s from 281 to 143.

**What the swaps are.** 126.6 M of `luaV_execute`'s 154.2 M tagged edge moves on the five scripts sat right before a
handler's `jmp *%rax`, where they swapped `pc` and `i` back into the dispatch's registers. op_arith increments `pc`
(`lea 0x4(%r15),%r12`) on its integer and floating paths before their join, and that increment took `i`'s register.
It is a `TIER1_RULE_ADDRESS` tied to its dying base (#2592). But `tier1_cfg_ties` applies a tie only where nothing
else hints the definition, and every phi operand's defining range is hinted to its phi. That phi, laid out after the
arms, had no register yet. Before #3656, the free register these increments took happened to be `pc`'s.

## 2. Callgrind, by origin tag

Method: `scripts/cloud/measure.sh` (#1189's `gap.c` and the measurement-tags patch of
`incoming-spill-homes-2553-2026-11-29/cloud-captures.tar.xz`, both applied to each compiler; speedtest1 mix1 and
Lua's five scripts; every Lua output and speedtest1's verification hash `1248168 a7fa3957...` match). Tags: e/h/x are
edge moves (a phi's, a live value's, through the scratch register), T/t edge stores, U/u edge reloads, S/L spills, C/R
call saves.

**The final head** (`1e064410`) against main `8941d4a2` (`callgrind/m-main2`, `callgrind/m-head2`,
`callgrind/fndelta-final.tsv`):

| | main | head | change |
| --- | ---: | ---: | ---: |
| Lua's five scripts | 4,128.91 M | 4,014.20 M | −114.71 M (−2.78%) |
| Lua's tagged edge traffic | 208.45 M | 94.45 M | −114.00 M |
| `calls.lua` | 514.19 M | 495.12 M | −19.07 M |
| `tables.lua` | 876.85 M | 853.99 M | −22.86 M |
| `strings.lua` | 720.47 M | 719.41 M | −1.06 M |
| `arithmetic.lua` | 954.46 M | 891.45 M | −63.01 M |
| `closures.lua` | 1,062.94 M | 1,054.23 M | −8.71 M |
| speedtest1 | 2,235.37 M | 2,234.96 M | −0.41 M |
| speedtest1's tagged edge traffic | 118.76 M | 118.73 M | −0.04 M |

- **Lua by tag:** x −61.91 M, e −52.37 M; u +0.29 M with L −0.29 M (`str_gsub` 230 K and `luaV_execute` 60 K spill
  reloads become edge reloads).
- **`arithmetic.lua`:** `luaV_execute`'s e and x are 3.53 M and 7.01 M, Nov 26's exactly.
- **speedtest1 by tag:** e −87 K, u +42 K, h +10 K, S +14.3 K, L −17.2 K. The spill stores are `codeAllEqualityTerms`'s
  13.1 K and `sqlite3WalCheckpoint`'s 1.2 K.
- **No function gains spill or edge traffic except:**
  - `codeAllEqualityTerms` (+13.1 K S, +36 K u, +10 K h);
  - `btreeComputeFreeSpace` (+5 K u);
  - `SplitNode` (+0.7 K u);
  - the reload conversions above.

**The first rule alone, and #3631 on top** (`callgrind/m-main`, `m-fix1`, `m-fix1-3631`, against main `3c81242b`):
- **The first rule alone:** Lua 4,131.27 M → 4,016.63 M. #3631 adds nothing on top except
  `strings.lua` −0.23 M.
- **speedtest1:** −0.31 M, and `memsys5Malloc` +189 K edge moves, a copy into `rax`. The second rule removes that copy:
  `memsys5Malloc` takes no tie now.

## 3. The 9700X

Method: `scripts/9700x` (round 1) and `scripts/9700x-round2`, #2553's (the current-slots record's scripts):
- base and head compilers built by `build.sh --config Release` with `BUSTER_HOST_ARCH=znver5`;
- Lua's 33 objects linked in 33 orders;
- speedtest1 after 8 paddings;
- `perf stat` on CPU 2, a hold of the lock per program's round, 1,762 runs;
- 100 ln(head / base) of each layout's medians, the layouts as samples.

**Round 1: the first rule against main `3c81242b`** (`9700x-round1/`):

| | user cycles, mean (95% t interval) | head slower at | instructions |
| --- | ---: | ---: | ---: |
| Lua's five scripts (33 orders) | −0.34 (−0.64 to −0.04) | 12 of 33 | −2.49% |
| `arithmetic.lua` | −0.61 (−0.91 to −0.31) | 7 of 33 | |
| `tables.lua` | −0.56 (−1.13 to +0.01) | 12 of 33 | |
| speedtest1 (8 paddings) | +0.21 (+0.10 to +0.31) | 8 of 8 | −0.01% |
| speedtest1, layout control (8 pad functions) | −0.19 (−0.54 to +0.15) | 3 of 8 | −0.01% |

**speedtest1's layout.** The `perf record -e cycles:u` profiles (`9700x-round1/perf`, 20 runs each at padding 0) put
speedtest1's +0.21% in functions whose executed instructions don't change:
- `sqlite3VdbeExec`: +399 samples of 100 K cycles over 20 runs, about +2.0 M cycles a run;
- `substrFunc`: +488 samples;
- `sqlite3RunParser`: −517 samples.

Cold-path changes moved their hot loops inside the function. `substrFunc`'s 5-instruction loop, byte-identical in
both, starts at offset 0 mod 16 in base and 11 in head. Buster aligns each function, and an object's `.text`, to 16
bytes, so the paddings (multiples of 16) never change a loop's offset mod 16.

The control (`9700x-round1/padded.sh`'s results in `9700x-round1/padded`) moves speedtest1's functions another way:
- it puts a non-static function of 0 to 7 stores before the amalgamation, and links each object once;
- those functions moved by 0, 16 or 32 bytes;
- base's own cycles span 710.4 M to 717.9 M over the eight;
- head is faster at five of them, and −0.19% on the mean.

**Compile time** (`measure-compile`, CPU 2, head against base as reference):

| input | base | head | change |
| --- | ---: | ---: | ---: |
| `sqlite3.c` `--tier1 --lanes 1 -c`, cycles | 3,023.0 M | 3,019.7 M | −0.11% |
| `sqlite3.c`, instructions | 6,973.7 M | 6,974.3 M | +0.008% |
| `lvm.c`, cycles | 110.2 M | 109.8 M | −0.4% |
| `lvm.c`, instructions | 297.4 M | 297.3 M | −0.04% |

**Round 2: the final head `1e064410` against main `8941d4a2`** (`9700x-round2/`, both rules; 1,762 runs, none
failed, all 82 executables' outputs checked):

| | user cycles, mean (95% t interval) | head slower at | instructions |
| --- | ---: | ---: | ---: |
| Lua's five scripts (33 orders) | −0.28 (−0.79 to +0.24) | 11 of 33 | −2.50% |
| `arithmetic.lua` | −0.74 (−1.07 to −0.42) | 6 of 33 | |
| `tables.lua` | −1.01 (−2.07 to +0.06) | 8 of 33 | |
| `strings.lua` | +0.44 (−0.20 to +1.09) | 17 of 33 | |
| speedtest1 (8 paddings) | −0.00 (−0.67 to +0.67) | 3 of 8 | −0.02% |

Round 2 ran with more contention for the lock: Lua's layouts' standard deviation was 1.45, against round 1's 0.85.
`sqlite3.c`'s compile took 3,017.2 M cycles in base and 3,016.8 M in head (instructions +0.007%), and `lvm.c`'s
110.8 M and 110.5 M.

**Reading the two rounds.**
- **Instructions.** Lua retires 2.5% fewer at every one of 66 layouts.
- **Lua's cycles.** They fall by about 0.3%, with the clearest gain on `arithmetic.lua` (−0.6% and −0.7%). Zen 5
  eliminates register-to-register moves at rename, so 114 M fewer moves cost few cycles.
- **speedtest1.** Over its 24 placements its cycles don't move.

## 4. Tests

- `test-tier1-cfg`: 107,709 checks, 0 failures, 1,884 certificates proved.
- `test-tier1-emit`, `test-tier1-allocation`, `test-tier1-pipeline --cross-check`, `test-tier1-frame` and
  `test-tier1-frame-execution` pass.
- `test-tier1-cfg-source` on the c-testsuite subset: 220 files, 0 failed.
- `test-c-testsuite --tier1` on the subset: 220 of 220 passed.

**Mutants.** Each rule reverted fails exactly its fixture, one failure each:

| rule reverted | fixture that fails | what it reports |
| --- | --- | --- |
| the tie rule | `test-tier1-cfg`'s phi ties | the arms take r0 |
| the tie rule | `test-tier1-emit`'s joined ties | `x` r7, arms r0 |
| the returned-phi rule | `test-tier1-emit`'s returned joined ties | the arms take r7, not `rax` |

`scripts/cloud/mutants.sh` runs the two `test-tier1-emit` mutants.

Agent session: [private session](https://claude.ai/code/session_01TiDLntPJzb2Y45rLCGt2Nm)
Model: Anthropic / claude-opus-5-5
