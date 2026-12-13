# PP (macro expansion) on `sqlite3.c` (buster#4961)

PP is `wf_pp_expand_tile`'s work: a tile's macro identifiers replaced by their expansions, after LEX and INTERN and
before FILE_SCOPE.

**The gate and the starting point.** At `f8bbbd890` PP reads 6.73 M cycles against its 2.5 M gate (`--perf-stages 5`,
`../file-scope/profile/stages-k24.txt`). The pointer-parameter commit after it, `931c5d5a8`, doesn't touch PP.

| measure | value |
|---|---|
| instructions | 14.3 M |
| IPC | 2.12 |
| mispredicts | 94.8 K |
| L1D misses | 251 K, the most of any stage |
| empty front-end slots | 22.5 M, 42% of its dispatch slots |

All runs are on the 9700X under the host lock.

## What it handles

The trace census (`counts/census-ppc-ppt-sqlite.txt`) counts 27,209 expansions writing 142,540 tokens:

| plan | expansions | what it is |
|---|---|---|
| `single` | 12,614 | an object-like macro ending in one token |
| `func_d1b` | 5,407 | a function-like macro whose body uses no parameter |
| `func_empty` | 2,251 | a function-like macro with an empty body |
| `func_d2_plain` | 1,764 | 0–12-parameter substitution |
| `obj_flat` | 1,751 | a pre-expanded object-like macro |
| `func_d2_paste9` | 893 | a substitution with `##` |
| others | 2,529 | `func_d2_flat7/8`, `empty`, `obj_plain`, `slow_prosser`, `func_wrap_empty`, `dynamic` |

The event counters (`patches/ppc.patch`) add:

- PP runs in 395 rounds, the stretches between directives that change macros, 1,653 tokens each on average.
- The in-place phase covers 7,437 tokens before an expansion grows. The double-buffered phase 2 then takes 624,037
  tokens, and phase 3 copies 503,364 back.
- Phase 2 meets 25,108 macros, 20,512 of them with a fast tag: single 11,095, `d1b` 5,386, empty function 1,944,
  flat object 1,646, empty 441. The slow stop takes 4,802: the 4,596 without a tag and 206 whose tag didn't apply.
- First use: 758 bodies parsed (32.7 KB), 301 `classify_func_d2` calls on 240 macros, 173 flattens on 112 macros
  (158 succeed) and 223 plain classifications.
- `__LINE__`: 216 lookups count 6.98 MB of newlines, about one pass over the source.

## Where its time goes

**By function.** `scripts/stageprof2.sh` builds the stages driver with frame pointers and without PIE, at a period of
100,003 over 60 runs. Phase 2 is a tail call from the slow path, so it is a stage entry of its own; the first profile
missed it. Inclusive shares, from `profile/chains-cycles_u.txt`:

| part | share of PP |
|---|---|
| the phase-2 loop itself: scan, gap copies, fast tags | 28% |
| first use: body parse 14%, `classify_func_d2` with flatten 12.5%, plain classification and flat-object cache 3% | about 30% |
| the slow stop itself | 9% |
| paste templates (`func_d2_paste9`) | 9.4% |
| general expansion (case E) | 7.8% |
| `__LINE__`'s newline count | 3.5% |

No source line takes more than about 4%.

**By macro.** `patches/ppt2.patch` times each slow stop with `rdtsc` (TSC units, a trace build at `-O2`, so for ranking
only). Slow stops take 3.06 M TSC over 762 macros:

| macros | TSC | share | stops |
|---|---|---|---|
| each macro's first slow stop (body parse, classification) | 1.40 M | 46% | 762 |
| glibc's `math.h` declarations: `__MATHCALL_VEC`, `__MATHCALL`, `__MATHCALL_NARROW`, `__MATHCALLX`, `__MATHDECL*` | 0.92 M | 28% | 876, 760–1,090 TSC each |
| `__LINE__` users: `SQLITE_MISUSE_BKPT`, `SQLITE_CORRUPT_BKPT`, `SQLITE_CANTOPEN_BKPT`, `unixLogError`, `__LINE__` | 0.24 M | 8% | 134 |
| `__REDIRECT`, `__REDIRECT_NTH` | 0.16 M | 5% | 49 |

The `math.h` family's plans are rebuilt 7 times, once for each inclusion of `mathcalls.h` under a new `_Mdouble_`. But
their repeated stops cost far more than those rebuilds. Plans are otherwise rarely rebuilt: 301 classifications for 240
macros, one parse per body. Of the 105 macros whose flatten succeeded, 44 serve three slow stops or fewer.

**Annotations mislead here.** The cycle annotation of phase 2 (`profile/annotate-phase2.txt.xz`) puts 30% of its
samples on the `mac_of_id` and `mac_fast` loads. The branch-miss annotation has the same shape, so those samples are skid.
An IBS run of 20 compiles (`profile/ibs-pp.txt`) sampled only 117 mispredicts in all, too few to place them.

## What was tried

Both cuts were tried behind runtime knobs on one binary, with arms interleaved (`scripts/stgarms2.sh`):

- **Looking ahead** (`patches/pla.patch`, `arms/arms-pla.txt`). This repeated a refuted entry in
  `../../frontend/ledger.md` (the next two stops' table entries prefetched: `PP` 6.85 → 6.98–7.00 M); I missed it. While handling one stop, load the next stop's macro id
  and prefetch its fast entry: the next stop in the same 64-token block, and in the second arm also in the next block.
  PP read 6.79–6.85 M against 6.77 M off, with 0.2 M more instructions and 3 K more mispredicts. Refuted: phase 2's
  per-stop time isn't latency a prefetch can hide.
- **A faster newline count** (`patches/nlv2.patch`, `arms/arms-nlv2.txt`). Byte counters take two vector operations a
  block, against a compare, mask move and popcount. PP read 6.806–6.822 M against 6.800–6.832 M off (rounds 2–6;
  round 1 was disturbed), with 0.17 M fewer instructions. Refuted: the count reads recently lexed text out of L3, and
  the arithmetic wasn't its limit.

## Where this leaves the gate

The 2.5 M gate needs 63% of PP gone: every part above would have to fall by more than half. The profile points at
these changes, none of them small:

- **The phase-2 loop** (28%). Find a round's stops in one vector pass and size the fast-tag expansions up front, then
  place gaps and expansions in one pass. That replaces about 70 cycles of rescans, masked gap copies and dispatch per
  stop, and the copy back.
- **First use** (about 30%). Lex macro bodies with a vector path instead of the scalar body lexer: 0.56 M cycles for
  30.9 KB, about 75 cycles a token before interning.
- **Paste templates and general expansion** (about 17%). The `##` executor substitutes and pastes token by token, and
  interns each pasted name. `math.h`'s 876 declarations go through it.
