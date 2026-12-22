# Wavefront: splices in the operand of `#` (buster#5893, PR buster#5931)

Timed: main `0d5492cd3` against the PR merged with it, `96771f167`. The head that was queued, `d9e691e05`, adds only a
later main (#5912 among it), whose merge left the PR's own code as it was.

- **Host:** Ryzen 7 9700X (`benchpress`), under `exclusive.sh`, three holds, pinned to CPU 2.
- **Binaries:** `build.sh`, in a cloud container with buster's pinned clang 23.1.4, `host-flags.txt`, and both pads of the
  guide's eight-pad sweep. SHA-256 in `hashes.txt`. `wf_bench --check-placements` passed; it reports that the change
  moved `wf_handle_directive` and `wf_warp_inactive_if`, so a single pad's ratio is not the code's alone.
- **Run:** `gate.sh`: `wf_bench --pair --reps 25 --copies 4`, arms main, head and main-again (the A/A control).

Mean of the copies' after-itself medians; ratios are to main:

| Unit | Placement | main | head | main again | main's copy spread |
| --- | --- | --- | --- | --- | --- |
| `sqlite3.c` | p0 | 9.175 ms | 1.0007 | 1.0017 | 0.26% |
| `sqlite3.c` | p528 | 9.188 ms | 1.0032 | 0.9984 | 0.53% |
| `sqlite3.c` | p1056 | 9.185 ms | 1.0012 | 1.0000 | 0.16% |
| `sqlite3.c` | p1584 | 9.184 ms | 1.0045 | 1.0009 | 0.06% |
| `sqlite3.c` | p2112 | 9.218 ms | 1.0003 | 0.9987 | 0.10% |
| `sqlite3.c` | p2640 | 9.199 ms | 1.0018 | 1.0004 | 0.14% |
| `sqlite3.c` | p3168 | 9.218 ms | 0.9985 | 0.9987 | 0.21% |
| `sqlite3.c` | p3696 | 9.170 ms | 1.0037 | 0.9994 | 0.19% |
| `shell.c` | p0 | 3.347 ms | 1.0020 | 1.0027 | 0.24% |
| `shell.c` | p528 | 3.346 ms | 1.0002 | 1.0013 | 0.32% |
| `shell.c` | p1056 | 3.335 ms | 1.0052 | 1.0010 | 0.22% |
| `shell.c` | p1584 | 3.342 ms | 1.0079 | 1.0005 | 0.28% |
| `shell.c` | p2112 | 3.345 ms | 1.0066 | 1.0008 | 0.43% |
| `shell.c` | p2640 | 3.343 ms | 1.0028 | 1.0023 | 0.18% |
| `shell.c` | p3168 | 3.340 ms | 1.0009 | 1.0006 | 0.21% |
| `shell.c` | p3696 | 3.339 ms | 1.0051 | 1.0016 | 0.57% |

Mean over the pads: `sqlite3.c` 1.0017 (control 0.9998), `shell.c` 1.0038 (control 1.0013). Worst pad 1.0079.

Two earlier heads were timed at five placements: `4366870f` read 1.0007 and 1.0024, `ab5f67827` 1.0017 and 1.0059
(worst 1.0084, control 1.0023).

Both arms' objects are identical in every run. `objs.sh` (1,722 objects) and `rad.sh` (five units) compile the corpora
compared in the container: all identical, RAD's `lnk.c` when both compiles fall in one second (`__TIME__`). `gates.log` is
`wf_gates --arch vector` on `d9e691e05`, with the `msan` and `tsan` gates, without its `build` gate, which passed first.
`fuzz.py` compares random spliced operands with their joined twin and clang (`fuzz.log`; `base` is main): 65,182
strings, none wrong because of a splice. `twin` counts the ones that are as wrong without splices. `reduce.py` shrinks a
finding.
