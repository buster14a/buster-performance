# Wavefront #5327 (#5293): skipped-group directives only at a logical line start

Evidence for [buster14a/buster#5327](https://github.com/buster14a/buster/issues/5327) (source issue
[#5293](https://github.com/buster14a/buster/issues/5293)), branch `claude/wf-splice-skip-5327`. Base: `main` at
`972214c8`. All runs on benchpress (Ryzen 7 9700X), each under `exclusive.sh`, on 2026-12-17.

| Commit | What |
| --- | --- |
| `f3a60ddc` | fix and fixtures (cold check called from inside the event loop) |
| `a1a847ad` | lazy start, one byte on the accept path |
| `b3f5ca75` | cold check between blocks (final code); `b4f7a392` adds only the guide text |

## Gates (`gates.sh`)

`wf_gates`, gate by gate, with `--ctest`, `--lua` and `--rad` set to the corpora on benchpress and `--keep-tmp`.
`gates-new.log` is the final commit `b3f5ca75`, `gates-base.log` is `972214c8`. All 9 gates pass for both. The
logs also hold `exclusive.sh`'s lines naming the lock's other holders.

`objects-vs-base.txt`: every `.o` the two runs left in their `--tmp` directories, compared with `cmp`. 2,074 of
2,077 are byte-identical. The others: `wf_cc.o` (the compiler's own driver, which changed), and RAD's
`rad_radlink_c0.o` (clang's) and `rad_radlink_wf.o` (wavefront's), which differ only in their `__TIME__` string.

## Fixture cases (`fixture-cases.sh`, `fixture-cases.txt`)

Each case of `tests/wavefront/values/splice_skip.c` alone (LF and CRLF copies, 250 files), built by clang, by
`buster-wf-cc` at `972214c8` (base) and at the final commit (new), with the value its function returns. Run in the
cloud session's container (Xeon with AVX-512, local clang 23.1.8), not timed. `MISMATCH` marks new != clang (none);
`base-wrong` marks base != clang (156 of 250). `SWALLOW` means the rest of the file was skipped.

## Cost (`perf.sh`, `var.sh`)

`buster-wf --perf-stages 7` on `sqlite3.c` (`-w -I sqlite`), pinned to CPU 2, base and new interleaved, 3 rounds;
`sqlite3.o` is identical. Means of LEX, in millions:

| Log | Version | LEX instructions | LEX branches | LEX cycles |
| --- | --- | --- | --- | --- |
| `perf.log`, `perf3.log` | base | 19.251 | 2.985 | 9.75 |
| `perf.log` (pass 3 only) | `f3a60ddc` | retired ops +0.21 (17.744 to 17.950) | | |
| `perf3.log` | `a1a847ad` | 19.421 | 3.005 | 9.91 |
| `perf4.log` | uncommitted: scan start kept in the state struct | 19.426 | 3.013 | 9.87 |
| `perf5.log` | `b3f5ca75` (final) | 19.285 | 3.002 | 9.81 |
| `perf5.log` | base, same rounds | 19.251 | 2.985 | 9.76 |

Instruction counts repeat exactly between rounds; cycles vary by about 0.05 M. All stages together: base 99.400 M
instructions and 43.19 M cycles, final 99.434 M and 43.19 M. A build with the new `c_wavefront_lex.c` and the old
`c_wavefront_pp.c` (`var.sh`, output not kept) retired the same LEX instructions as the full change, so the cost
is all in the skipped-group scan. An instrumented build counted, on `sqlite3.c`, 2,632 skipped groups, 42,560
64-byte blocks, 16,534 events and 5,546 line-start candidates. The first version's 0.17 M came from its cold call
inside the event loop, which made the compiler keep the loop's state on the stack for each event; the final code
leaves the loop for that call.
