# Opcode descriptor lookup in the IR row verifier

This candidate uses a register lookup for the 64 lowest opcodes and a bounds-masked gather for the other lanes. It preserves the first verification and final verification of each function. The Release baseline is `a65eb9019`. See the [parent experiment](..) for pinned inputs and the original diagnostic.

| Locked Ryzen 7 9700X result | SQLite | Lua lvm.c |
| --- | ---: | ---: |
| Whole compile, median paired user cycle change | +0.991% | +1.484% |
| Whole compile, median paired instruction change | −0.004% | −0.001% |
| Baseline six-symbol share, two profiles | 6.17%, 6.76% | 4.18%, 4.12% |
| Candidate six-symbol share, two profiles | 5.97%, 5.87% | 3.54%, 3.55% |

The two sampled verifier shares decreased, but the five alternating pairs of whole compiles used more cycles on both inputs. The emitted object was identical in every run of each workload. These results do not justify landing this candidate. The compiler keeps its current opcode lookup.

`summary.txt` includes the extended verifier symbol group and output SHA-256 values. From this directory, run `python3 summarize.py logs` to reproduce it. The raw per-process counters, `perf report` outputs and object identities are in `logs/`. The tables omit the warmup pair.
