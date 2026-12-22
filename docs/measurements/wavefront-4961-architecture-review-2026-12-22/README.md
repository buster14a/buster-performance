# What #5822's dispatch skeleton gets for free, and the arithmetic of the 22 December review

Part of [buster#4961](https://github.com/buster14a/buster/issues/4961). It backs the review on
[buster#5822](https://github.com/buster14a/buster/issues/5822#issuecomment-7936264650), the budget in buster#4961's body, the drift
table on [buster#5640](https://github.com/buster14a/buster/issues/5640#issuecomment-7936259469) and the texts that closed
buster#5298 and buster#5728.

**There is no 9700X run here.** `counts/` holds counts from a cloud container. `arithmetic/` recomputes figures from 9700X rows
that other records in this directory measured. Estimates are marked.

**Answer.** The [dispatch skeleton](../wavefront-4961-body-mispredicts-2026-12-22) showed that one jump for several tokens lowers
the body's mispredicts, but it hands that arm three things a lowerer has to work for: each token's grammar state, the symbol
itself and a predicted return from every bracket. All three turn out to be cheap. The gain is still smaller than the skeleton's
cycles say, because 13.8 of the instructions it saves a token are not expected of a real lowerer. Counting only the mispredicts,
and before the rewrite's own costs, it is worth **3.4 to 4.8% of a cold `sqlite3.c`, 0.6 to 1.2% of `raddbg_main.c` and 1.0 to
1.4% of Lua** (estimate).

## What the fused arm gets for free (counts, container)

The skeleton builds the symbol stream and every token's state before its counters start (`skel.c`, `fuse` and `stream_make`
against `pmc_begin`).

| | `sqlite3.c` | `raddbg_main.c` |
| --- | ---: | ---: |
| **State.** Symbols chosen by token kinds alone, given the state at their first token | 152,130 | 366,404 |
| of them with a wrong state inside | 60 (0.04%) | 1,284 (0.35%) |
| dispatches a token, the skeleton's way and by longest match | 0.552, 0.562 | 0.590, 0.590 |
| **Symbol.** Positions where the vector finder and a scalar search differ | 0 of 542,541 | 0 of 1,446,272 |
| **Return.** `)` whose frame a one-pass model misses, knowing the last eight token classes | 2,483 of 57,079 | 4,557 of 178,540 |
| **Text.** Stubs used at least once in 2,000 dispatches | 2,672 bytes | 2,656 bytes |

These are for 64 symbols; with 256, `counts/output.txt` reads 0.11% and 0.34% wrong states, no differing position, and 6.1 and
6.3 KB of stubs.

- **The finder** (`find_symbols` in `counts/checks.c`) walks a trie over token classes for 64 start positions at once. Its loop is
  103 instructions with 64 symbols and 143 with 256, 33 and 45 of them byte permutes. buster#5822 had estimated 15. One finder
  serves every state: the longest string for one state is a prefix of the longest over all states.
- **The return** matters because an explicit stack gives up the return-address predictor. The model is a longest-context predictor
  without a table limit, not Zen 5's.

## What the gain is worth

Mispredicts and cycles are the skeleton's arms, measured. The finder is priced at 0.12 to 0.25 cycles an instruction (estimate).

| | mispredicts saved a body token against today's tests | cycles each | M cycles | less the finder | of a cold compile |
| --- | ---: | ---: | ---: | ---: | ---: |
| `sqlite3.c`, 64 symbols | 0.115 | 29.4 | 1.84 | 1.62 to 1.73 | 3.4 to 3.7% |
| `sqlite3.c`, 256 | 0.166 | 26.5 | 2.39 | 2.08 to 2.24 | 4.4 to 4.8% |
| `raddbg_main.c`, 64 | 0.037 | 29.2 | 1.58 | 0.99 to 1.30 | 0.6 to 0.7% |
| `raddbg_main.c`, 256 | 0.066 | 27.1 | 2.58 | 1.77 to 2.19 | 1.0 to 1.2% |
| Lua, 64 | 0.089 | 28.1 | 0.49 | 0.41 to 0.45 | 1.0 to 1.1% |
| Lua, 256 | 0.130 | 25.0 | 0.64 | 0.53 to 0.58 | 1.3 to 1.4% |

The price of a mispredict is the slope between the threaded and the fused arm, which run the same instructions to within one a
token.

## Where the skeleton and the lowerer miss for different reasons

The skeleton's arm with today's tests was accepted because its total matches the lowerer. By cause it doesn't:

| mispredicts a body token | `sqlite3.c` | `raddbg_main.c` |
| --- | ---: | ---: |
| skeleton: token tests | 0.327 | 0.117 |
| skeleton: its reduction loop, what is left when dispatch never misses | 0.093 | 0.075 |
| lowerer, its 60 worst sites only: token tests | 0.332 | 0.128 |
| lowerer, the same sites: reductions | 0.049 | 0.023 |

So the lowerer's token tests miss at least as often as the skeleton's before its other sites are counted, which favours the
rewrite. The classes are my reading of the source lines; `arithmetic/sites-*.tsv` lists every site. "Token tests" there are the
classes `token` and `token+state`.

## The other figures

`arithmetic/output.txt` has them all; `arithmetic.py` names the record each comes from.

- **The replay floor** of 9 to 12 cycles a body token was measured on units that hold 46% of the body stage's cycles on
  `sqlite3.c` and 17% on `raddbg_main.c`. The rest runs at 53.6 and 38.5 cycles a token.
- **From 17 to 21 December,** with the same compile flags and tool, `sqlite3.c` grew by 6.5% in cycles and 5.4% in instructions and
  `shell.c` by 5.0% and 4.4%; the three RAD units shrank by 2.0 to 4.9% in cycles.
- **Ceilings for `sqlite3.c`:** 1.10 GB/s today (measured), 1.14 to 1.17 with buster#5822 and buster#5349 (estimate), 1.46 to 1.55
  with only syntax mispredicts left in the bodies (bound), 2.03 with the bodies free. The lower bound uses the body-mispredict
  record's own split: 26 cycles a mispredict, 8.2 M cycles for the instructions less a fifth, 2.9 M for L1I and 0.9 M for stalls.

## Limits

- The counts say nothing about time, and the finder was never timed on a 9700X.
- No fused arm has run with semantic branches, on musl or on `shell.c`. The review asks for that before the rewrite.
- The 17 and 21 December rows are one code placement each; their instruction counts are exact. RAD's inputs differ by up to 0.3%
  of tokens between them.
- The container's trace of `raddbg_main.c` has 1,446,272 body tokens against the skeleton's 1,444,835, because the host's headers
  differ. `sqlite3.c`'s has the same 542,541.

## To run it again

From a buster checkout at `bff26432e`, with `INPUTS` filled by `tools/ci/fetch-wavefront.sh` and clang 23:

```sh
clang -O2 -march=native -fno-strict-aliasing -Isrc tools/wavefront/wf_driver.c -o buster-wf -lm
./buster-wf --record traces/sqlite.wfr -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -c INPUTS/corpus/sqlite/sqlite3.c -o o.o
./buster-wf --record traces/raddbg.wfr RAD_FLAGS -c INPUTS/raddebugger/src/raddbg/raddbg_main.c -o o.o
counts/run.sh traces
python3 -I arithmetic/arithmetic.py
```

`provenance.txt` has RAD's flags, the hashes and the versions. `run.sh` needs an AVX-512 VBMI host and takes about 15 s.
`checks.c` includes the skeleton's own `skel.c`, so the streams and symbols are the ones it was measured with.

Agent session: [private session](https://claude.ai/code/session_01TiDLnsSkqJ1BTqiTdZnYao)
