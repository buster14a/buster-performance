# Tape redesign (#4354) takeover: the deferral dropped, then measured on the 9700X

[buster#4354](https://github.com/buster14a/buster/pull/4354), the Gemini Neon tape redesign for
[buster#3743](https://github.com/buster14a/buster/issues/3743), was taken over on 2026-12-07. The session that opened it had
stopped before pushing its last changes. This record holds the takeover's checks and the 9700X comparison of the head
it pushed, `28134109aff6`, against main `5b67704e3`.

## What changed in the takeover

- **Landed Gemini's unpushed work:** the merge of main, and the fix for Clang's static analyzer (a null `memcpy` in
  `front_sink_reserve`). It also landed the `--tape-pipe` request path for deferred raw functions, with a lost-wakeup
  fixed: the generator now wakes a sleeping front by clearing the limit's bit 0, not by a bare futex wake.
- **Turned the deferral of system-header `static inline` `nodebug` functions off, in both modes.** The PR said the
  deferral kept `__COUNTER__` and `#line`. It didn't: the fixtures in [`fixtures/`](fixtures/) still gave
  `__COUNTER__` 0 where clang gives 1, and `__LINE__` 1 where clang gives 94. Refusing the unit at a `__COUNTER__` read
  took all five RAD units off the tape path. Three `test-tape` lazy units now pin clang's results.

| fixture (`--tape` and `--tape-pipe`) | clang | head before | head after |
| --- | ---: | ---: | ---: |
| `idents` | 23 | 23 | 23 |
| `counter` | 1 | 0 | 1 |
| `line` | 94 | 1 | 94 |
| `ctor` | 7 | 7 (left the path) | 7 (left the path) |
| `proto` | 17 | 17 (left the path) | 17 |
| `plainline` (added) | 5 | not run | 5 |

The deferral was worth this much on the local Zen 4 laptop ([`scripts/local-deferral-ab.sh`](scripts/local-deferral-ab.sh),
`--tape -c`, minimum of 7 runs, deferral on against off). It was not measured on the 9700X:

| unit | on | off |
| --- | ---: | ---: |
| `metagen_main.c` | 15.2 ms | 17.0 ms |
| `raddbg_main.c` | 88.4 ms | 90.7 ms |
| `#include <immintrin.h>` | 5.1 ms | 6.4 ms |

## 9700X: main against the head

The harness is [`scripts/ab9700x.sh`](scripts/ab9700x.sh). Both trees are Release with `BUSTER_DEBUG_INFO=0`, run in one
`exclusive.sh` hold on CPU 2. There is one `perf stat` per case and tree per round, over a shell loop of the case's
compiles, so `task-clock` includes the loop's forks equally for both trees. Rounds alternate the trees' order, and
round 0 is not counted. Unlike the 2026-12-05 record, there are no placement shifts.

`r2` is the run reported here: 15 rounds, medians. Load average was 4.4 before the hold and 3.1 after.
`r1` (7 rounds) is kept but not used: its Lua and musl wall times are 2–4× `r2`'s for both trees, and the load average
after it was 8.1. Something else ran during that hold.

| case | main ms | head ms | wall | user cycles | user instructions |
| --- | ---: | ---: | ---: | ---: | ---: |
| `sqlite3.c` | 15.18 | 15.07 | −0.7% | −1.3% | −5.7% |
| Lua 5.4.8, 33 units | 42.96 | 41.26 | −4.0% | −3.1% | −9.6% |
| musl, 1,355 units (`src/`) | 948.46 | 915.10 | −3.5% | −3.5% | −9.4% |
| RAD `raddbg_main` | 63.39 | 58.47 | −7.8% | −9.8% | −15.8% |
| RAD `metagen_main` | 11.22 | 11.13 | −0.8% | −0.7% | −3.3% |
| RAD `radbin_main` | 19.20 | 19.01 | −1.0% | −1.7% | −2.8% |
| RAD `raddbg_server_main` | 13.01 | 13.09 | +0.6% | −1.0% | −2.6% |
| RAD `lnk` | 23.58 | 23.75 | +0.7% | −1.1% | −3.0% |
| `#include <immintrin.h>` | 4.17 | 4.14 | −0.7% | −1.8% | −4.0% |

Every case's object is the tape path's (`.comment` `buster`) for both trees ([`objects.txt`](results/r2/objects.txt)).
The objects of Lua's first unit and the immintrin fixture are byte-identical. Those of SQLite, musl's first unit and
the RAD units differ from main's. Behaviour was checked by test, not by bytes: `test-raddebugger`'s eight runs agree
with clang -O0's, and the differential and `-S` gates pass.

The PR's earlier table (RAD −12%, musl −8%, Lua −8%, SQLite −3%) measured `072bf2fdb` against `3b71c5d9b`, a main from
before #4200's homes and the later tape changes, with the deferral on. It does not describe this head.

## Checks on the head (local, Zen 4)

- `test-tape` in Release, ASan (with UBSan) and TSan builds: passes, with no sanitizer report
  ([`local/`](local/)).
- The tape blocks of `tools/ci/correctness.tests` ([`local/gates.log`](local/gates.log)) pass: call graph, lanes, tape,
  typed streams, pipe identifiers, the differential on `tests/` and c-testsuite, `-S` against `-c` (`tests/`,
  c-testsuite, musl, SQLite), and c-testsuite on 8 lanes.
- The RAD block passes without the hosted-runner package pin ([`local/rad.log`](local/rad.log)): all five units are the
  tape path's object, `--tape-pipe` matches `--tape` on all five, and the eight runs agree with clang's.
- The Clang Static Analyzer job, with CI's flags (`vector`, Release, `BUSTER_DEBUG_INFO=0`), reports no findings on all
  46 units.
- `build/dco audit`: 8 commits signed, 0 findings.

Agent session: `local_78353626-5163-4d96-8f9f-f9350fa439fe` (Claude Code desktop session ID; no share URL is exposed).
Model: Anthropic / claude-opus-5-5.
