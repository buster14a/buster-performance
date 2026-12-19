# One-token kind lookahead in `wf_eval_expr`: NO-GO (2026-12-19)

Part of [buster#4961](https://github.com/buster14a/buster/issues/4961). Strict `0C` single-core compile throughput.

**Question.** `wf_eval_expr`'s kind-test branches (atom dispatch, IDENT's next-kind test, the infix role lookup) each
read `kinds[p]` from L1 right before they branch. If the next token's kind were already in a register one token
ahead, a mispredicted kind branch would resolve about one L1 load (4–5 cycles) sooner. Does that buy cycles?

**Answer.** No. Two formulations, both byte-identical on 1,372 corpus objects, are slower than base in 14 of 15
(unit, placement) cells on the 9700X: `sqlite3.c` +0.15 to +0.42 M user cycles (base 43.12–43.28 M), with
+0.24 to +0.59 M instructions and +192 bytes of `.text.wf_hot_be`. Nothing was merged.

## Bottom-up bound, before the run

`sqlite3.c` FUNC_BODY at `a8718545`: 20.59 M cycles, 549,647 body tokens (37.5 cycles/token), 367 K mispredicts
([post-7f17 map](../wavefront-5483-v35c-post7f17-map-2026-12-18/README.md)). The replayed second run of a unit costs
0.52 of the first ([body shapes](../wavefront-4961-body-shapes-2026-12-14/README.md)), about 19.5 cycles/token that no
prediction change removes. The other 9.9 M cycles over 367 K mispredicts is 27 cycles each, against Zen 5's
25.6-cycle floor for a register-ready condition. Resolving every FUNC_BODY mispredict at the floor would therefore
save at most about 0.5–0.6 M cycles (1.3% of the unit). The lookahead reaches only the kind branches in
`wf_eval_expr` (about 45 K of the mispredicts in the #5491 census's top 100 sites; 114 K across the three hot
functions), so its own ceiling is well under that bound.

## Variants

Base: buster `f94fda5dab318d996f24c8d4eca43d8d1dc67308`.

- **v1** ([patches/v1-kla-ikv.diff](patches/v1-kla-ikv.diff)): `kla = kinds[p] | kinds[p + 1] << 8` kept across the
  loop (one 2-byte window; shifted at unary/paren continues, reloaded before the reduction loop), atom `k` and IDENT
  `k1` taken from it, and the infix kind `ikv` carried out of the atom paths and the postfix loop.
- **v2** ([patches/v2-kla-only.diff](patches/v2-kla-only.diff)): only `kla`; the infix `ik = kinds[p]` and the
  postfix loop as in base.

## Build, sizes

CI clang 23.1.4 on the 9700X, `-O3 -march=znver5 -fno-strict-aliasing`, three placements through
`tools/wavefront/wf_pad.c` (`WF_PAD_BYTES` 0, 1040, 2096), as `docs/commands/wavefront.md` builds `buster-wf-cc`
([scripts/la.sh](scripts/la.sh) `build`).

| | base | v1 | v2 |
|---|---:|---:|---:|
| `.text.wf_hot_be` | 10,455 B | 10,647 B (+192) | 10,647 B (+192) |
| `wf_eval_expr` | 4,291 B | 4,490 B (+199) | 4,489 B (+198) |
| `wf_eval_expr` stack frame | 0x68 | 0x78 | 0x78 |

The extra live value costs a second frame slot: the function already holds every general register.

## Parity

`la.sh parity`: `sqlite3.c`, `raddbg_main.c`, `lnk.c`, Lua's 33 units and musl's 1,336, objects hashed and the
arms' lists compared within one run. v1 against base: 1,372 of 1,372 identical. v2 against base: 1,372 of 1,372
identical. [out/sha256_objs_base.txt](out/sha256_objs_base.txt) is the list from the v2 run.

Lists from different runs differ in one line, `lnk.o`: the unit expands `__TIME__`, and one byte of `.rodata` (a
seconds digit) changes when the two compiles fall in different seconds (checked with base alone: two compiles in the
same second identical, a third 2 s later differs in that one byte). Within a run the arms' `lnk.o` compiled in the
same second both times.

## Counters

`la.sh bench UNIT PAD 5 7`: cold fresh process per run, `taskset -c 2`, output on `/dev/shm`, one uncounted warm run
per arm, then 5 rounds with the arm order rotated, each `perf stat -j -r 7` of
`cycles:u,cycles:k,instructions:u,branch-misses:u` (every event 100% running). One lock hold per (unit, placement).
Medians of the 5 rounds, in M; deltas against the base of the same hold. Kernel cycles moved by under 0.3 M in
every cell and are in the summaries.

### v1 against base ([out/summary_v1.tsv](out/summary_v1.tsv))

| unit | pad | base cycles:u | v1 Δ cycles:u | Δ instructions:u | Δ branch-misses:u |
|---|---:|---:|---:|---:|---:|
| `sqlite3.c` | 0 | 43.124 | +0.272 | +0.244 | +0.003 |
| `sqlite3.c` | 1040 | 43.120 | +0.416 | +0.244 | +0.004 |
| `sqlite3.c` | 2096 | 43.282 | +0.149 | +0.244 | +0.003 |
| `raddbg_main.c` | 0 | 155.604 | +0.869 | +1.456 | +0.014 |
| `raddbg_main.c` | 1040 | 156.049 | +1.817 | +1.456 | +0.010 |
| `raddbg_main.c` | 2096 | 156.335 | +0.750 | +1.456 | +0.013 |
| musl, 1,336 units | 0 | 107.692 | −0.286 | +0.265 | −0.002 |
| musl, 1,336 units | 1040 | 106.964 | +1.410 | +0.265 | +0.003 |
| musl, 1,336 units | 2096 | 107.116 | +0.179 | +0.265 | +0.000 |

### v2 against base ([out/summary_v2.tsv](out/summary_v2.tsv))

| unit | pad | base cycles:u | v2 Δ cycles:u | Δ instructions:u | Δ branch-misses:u |
|---|---:|---:|---:|---:|---:|
| `sqlite3.c` | 0 | 43.167 | +0.156 | +0.590 | −0.000 |
| `sqlite3.c` | 1040 | 43.125 | +0.241 | +0.590 | +0.001 |
| `sqlite3.c` | 2096 | 43.301 | +0.203 | +0.590 | +0.000 |
| `raddbg_main.c` | 0 | 156.018 | +0.295 | +2.159 | +0.002 |
| `raddbg_main.c` | 1040 | 155.591 | +0.795 | +2.162 | +0.004 |
| `raddbg_main.c` | 2096 | 155.599 | +0.939 | +2.162 | +0.005 |

Base's round-to-round range on `sqlite3.c` is 0.1–0.2 M, so single cells near +0.15 M are at the noise edge; the
sign is the same in 14 of 15 cells and the instruction and size costs are exact.

## Reading

- The mispredict count does not fall (it rises 3–4 K with v1), and no cell shows the cycles a sooner resolution
  would give: the kind byte's L1 load is already off the critical path of most of these branches, since the
  out-of-order core issues the load of `kinds[p]` as soon as `p` is known, well before the branch reaches execution.
- What the lookahead adds is real: one more live value in a function with no free register (a second frame slot),
  0.24–0.59 M instructions on `sqlite3.c`, and 192 bytes in a hot section where +118 bytes already cost 0.73 M in
  the [#5491 census](../wavefront-5491-fb-semantic-bmiss-census-2026-12-18/README.md).
- This matches the bound above: at most about 0.5 M was available to every "resolve sooner" change in FUNC_BODY
  together. The gap between today's IPC 2.28 and the engine's 5.2–5.4 on predictable input is the mispredicts'
  count times the 25.6-cycle floor, not late resolution.

## Files

- `scripts/la.sh`, `scripts/sum.py`: build, parity, bench and the summary (the paths in `la.sh` are the 9700X's).
- `patches/`: the two variants against `f94fda5d`.
- `out/raw_core.jsonl` (v1 runs), `out/raw_core2.jsonl` (v2 runs): every `perf stat -j` line, prefixed with its
  file name `stat_TAG_UNIT_pPAD_ARM_rROUND`.
- `out/sections_*.txt`, `out/nm_*.txt`, `out/sha256_bin_*.txt`: section sizes, symbol sizes and the binaries' hashes
  (`head` is v1).
- `scripts/lnkdet.sh`: the `lnk.o` run-to-run check.
