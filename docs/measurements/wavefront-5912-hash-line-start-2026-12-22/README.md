# Wavefront: where a `#` starts a directive (buster#5912, PR buster#5943)

Main `bd4109cba` against the fix, buster `e0a20d02c`, before it was merged with a newer main.

- **Host:** Ryzen 7 9700X (`benchpress`), under `exclusive.sh`, one hold of 51 s, pinned to CPU 2.
- **Binaries:** built in a cloud container with clang 23.1.8 (not the pinned 23.1.4), both arms with the `buster-wf-cc`
  flags of `docs/commands/wavefront.md` and `-DBUSTER_WF_HOT_PAD_BYTES=N`; SHA-256 in `hashes.txt`.
  `wf_bench --check-placements` passed for both sets, and its five hot symbols have the same page offsets in both arms.
- **Run:** `gate.sh`: `wf_bench --pair --reps 25 --copies 5`, arms main, head and main-again (the A/A control), then
  `perf stat -r 10` at p0.

Means of the copies' after-itself medians; ratios are to main:

| Unit | Placement | main | head | main again | main's copy spread |
| --- | --- | --- | --- | --- | --- |
| `sqlite3.c` | p0 | 9.202 ms | 0.9980 | 1.0000 | 0.35% |
| `sqlite3.c` | p16 | 9.150 ms | 1.0008 | 1.0010 | 0.19% |
| `sqlite3.c` | p32 | 9.190 ms | 0.9975 | 0.9990 | 1.34% |
| `sqlite3.c` | p48 | 9.198 ms | 0.9964 | 0.9996 | 1.19% |
| `sqlite3.c` | p1040 | 9.194 ms | 0.9996 | 1.0005 | 0.25% |
| `shell.c` | p0 | 3.347 ms | 1.0001 | 1.0006 | 0.52% |
| `shell.c` | p16 | 3.328 ms | 1.0075 | 1.0006 | 0.50% |
| `shell.c` | p32 | 3.340 ms | 0.9986 | 1.0008 | 0.39% |
| `shell.c` | p48 | 3.339 ms | 1.0018 | 1.0013 | 0.20% |
| `shell.c` | p1040 | 3.346 ms | 0.9977 | 1.0018 | 1.36% |

Mean over the placements: `sqlite3.c` 0.9985 (control 1.0000), `shell.c` 1.0011 (control 1.0010). The largest, `shell.c`
at p16 with 1.0075, has one copy at 1.0203; the other four are between 1.0020 and 1.0073.

| Unit | `instructions:u`, main | head | |
| --- | --- | --- | --- |
| `sqlite3.c` | 104,078,209 | 104,156,160 | +0.075% |
| `shell.c` | 36,182,901 | 36,218,404 | +0.098% |
| Lua's `lvm.c` | 20,211,419 | 20,215,869 | +0.022% |
| Lua's `loslib.c` | 4,705,524 | 4,714,961 | +0.201% |

The cost is the test at each directive that the lexer meets, 12 to 14 instructions with the call. Mispredicts fall by
0.1% to 1.6%.

`first-run/` is the same comparison with an earlier version (`aa5839027`), whose `wf_lex_hash_warm` had the default
calling convention: `sqlite3.c` 0.9997, `shell.c` 1.0049 with single copies at 1.0409 and 1.0170.

## Correctness, in the container

- **`hfuzz.py`:** random programs with `#` and `%:` behind comments, splices, CR LF and tokens, against clang and gcc.
  Seeds 2 to 8, 11,000 programs: none that main had right is wrong with the fix. What differs is spacing (buster#5893)
  and `%:` in a macro body (buster#5921).
- **`tiles.sh`:** 1,500 of them at 12 tile targets each give the default target's object or refusal.
- **`mutants.sh`:** sixteen planted faults and an unmodified control (`mutants.txt`, with the failing checks' names). The
  control passes and fifteen faults are caught by the matrix or by `values/check.sh`. The sixteenth, `tokfile`, changes
  no behaviour: a lexing round never holds another file's tokens. This replaces a first `mutants.txt` whose
  `values/check.sh` runs all failed on an unrelated fixture, because their `buster-wf-opt` was older than the tree.
- **Objects:** 1,722 of SQLite, Lua, musl and c-testsuite and the five RAD units are main's, but for `radlink`'s
  `__TIME__` string.
