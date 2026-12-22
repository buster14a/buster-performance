# Wavefront: character arrays from parenthesized string literals (buster#5892)

Main `bd4109cba` against the fix merged with it, buster `0d5d3d220`, which also checks the element type of a parenthesized
literal. An earlier run, main `7407a4002` against `f8fe298bd`, is in this file's history: its largest ratio was 1.0053.

- **Host:** Ryzen 7 9700X (`benchpress`), under `exclusive.sh`, one hold of 41 s, pinned to CPU 2.
- **Binaries:** built in a cloud container with the pinned clang 23.1.4 (`build.sh`: the `buster-wf-cc` flags of
  `docs/commands/wavefront.md`, `-DBUSTER_WF_HOT_PAD_BYTES=N` and `wf_pad.o` with the same N linked first). `hashes.txt`
  has their SHA-256. `wf_bench --check-placements` passed for both sets.
- **Run:** `gate.sh`: `wf_bench --pair --reps 25 --copies 4`, arms main, head and main-again (the A/A control).

Means of the copies' after-itself medians; ratios are to main:

| Unit | Placement | main | head | main again | main's copy spread |
| --- | --- | --- | --- | --- | --- |
| `sqlite3.c` | p0 | 9.192 ms | 0.9983 | 1.0007 | 0.37% |
| `sqlite3.c` | p16 | 9.151 ms | 1.0019 | 1.0009 | 0.14% |
| `sqlite3.c` | p32 | 9.179 ms | 1.0010 | 1.0011 | 0.67% |
| `sqlite3.c` | p48 | 9.165 ms | 0.9999 | 1.0007 | 0.22% |
| `sqlite3.c` | p1040 | 9.188 ms | 1.0021 | 1.0019 | 0.18% |
| `shell.c` | p0 | 3.331 ms | 1.0059 | 1.0040 | 0.21% |
| `shell.c` | p16 | 3.326 ms | 1.0032 | 1.0040 | 0.14% |
| `shell.c` | p32 | 3.331 ms | 1.0046 | 1.0027 | 0.17% |
| `shell.c` | p48 | 3.337 ms | 0.9994 | 1.0018 | 0.07% |
| `shell.c` | p1040 | 3.331 ms | 1.0020 | 1.0040 | 0.09% |

Mean over the placements: `sqlite3.c` 1.0006 (control 1.0011), `shell.c` 1.0030 (control 1.0033). The largest is
`shell.c` at p0, 1.0059, where one of head's four copies read 1.0145 and the other three 1.0025 to 1.0034.

| Unit | Counter (`perf stat -r 10`, p0) | main | head |
| --- | --- | --- | --- |
| `sqlite3.c` | `instructions:u` | 104,077,770 | 104,087,539 (+0.009%) |
| `sqlite3.c` | `branch-misses:u` | 660,965 | 658,084 |
| `shell.c` | `instructions:u` | 36,182,925 | 36,186,148 (+0.009%) |
| `shell.c` | `branch-misses:u` | 216,578 | 215,903 |

`size` reports 264 bytes more text, read-only data included. Both arms' objects are identical in every run.

## Correctness, in the container

- **`run.sh` over `cases.txt`:** 112 declarations, each compiled with its literals in parentheses and bare. On main
  108 pairs disagree (63 give another object with no message, 45 are refused); with the fix 7 do, all function bodies
  whose frame size follows the body's token count (`matrix-main.txt`, `matrix-head.txt`). Clang refuses
  the parenthesized form of one case, a designated flexible array member, which gcc and the fix take.
- **`objcmp.sh`:** the objects `wf_gates --keep-tmp` built with each side's drivers. Of 1,918, one differs: the RAD
  Debugger's `radlink`, in 3 bytes of its `__TIME__` (`objcmp.txt`).
- **`types.txt`:** 45 declarations, nearly all with a literal that doesn't fit the array's element type, bare and in
  parentheses, under clang, main and the fix (`types-result.txt`, `ok` for a compile and `ERR` for a refusal). The fix
  compiles no parenthesized form that main refuses. Main and the fix both compile most of the bare ones.
