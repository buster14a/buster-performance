# Wavefront: splices in the operand of `#` (buster#5893, PR buster#5931)

Main `bd4109cba` against the PR's head `4366870fdee9ae360503b18e8781937ec91c828a`.

- **Host:** Ryzen 7 9700X (`benchpress`), under `exclusive.sh`, one hold per source file, pinned to CPU 2.
- **Binaries:** `build.sh`, in a cloud container with buster's pinned clang 23.1.4, `-DBUSTER_WF_HOT_PAD_BYTES=N` and
  `wf_pad.o` (`-DWF_PAD_BYTES=N`) linked first. SHA-256 in `hashes.txt`; `wf_bench --check-placements` passed for both.
- **Run:** `gate.sh`: `wf_bench --pair --reps 25 --copies 4`, arms main, head and main-again (the A/A control).

Mean of the copies' after-itself medians; ratios are to main:

| Unit | Placement | main | head | main again | main's copy spread |
| --- | --- | --- | --- | --- | --- |
| `sqlite3.c` | p0 | 9.190 ms | 0.9965 | 0.9986 | 0.40% |
| `sqlite3.c` | p16 | 9.244 ms | 1.0041 | 1.0011 | 0.57% |
| `sqlite3.c` | p32 | 9.291 ms | 0.9993 | 0.9975 | 0.98% |
| `sqlite3.c` | p48 | 9.204 ms | 1.0036 | 1.0000 | 0.25% |
| `sqlite3.c` | p1040 | 9.193 ms | 1.0001 | 1.0017 | 0.23% |
| `shell.c` | p0 | 3.339 ms | 1.0018 | 1.0011 | 0.36% |
| `shell.c` | p16 | 3.329 ms | 1.0033 | 1.0007 | 0.18% |
| `shell.c` | p32 | 3.342 ms | 1.0018 | 0.9984 | 1.25% |
| `shell.c` | p48 | 3.339 ms | 1.0030 | 1.0020 | 0.11% |
| `shell.c` | p1040 | 3.330 ms | 1.0023 | 1.0007 | 0.23% |

Mean over the placements: `sqlite3.c` 1.0007 (control 0.9998), `shell.c` 1.0024 (control 1.0006).

Both arms' objects are identical in every run. `objs.sh` (1,722 objects) and `rad.sh` (five units) compile the corpora
compared in the container: all identical. `gates.log` is `wf_gates --arch vector` on the head without its `build` gate,
which ran first on its own and passed.
`fuzz.py` compares random spliced operands with their joined twin and clang (`fuzz.log`; `base` is main): 9,788
strings, none wrong because of a splice. `twin` counts the ones that are as wrong without splices. `reduce.py` shrinks a
finding.
