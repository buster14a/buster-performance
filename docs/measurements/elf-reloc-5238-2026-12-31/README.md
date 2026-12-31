# PR #6605 (`codex/5238-elf-emission`, #5238) 9700X qualification

- **PR head:** `69a1e91d002598d8348d59d9946bdebf19a694c4` (`codex/5238-elf-emission`, Dot `REVIEW CLEAR`)
- **Qualification join commit:** local two-parent merge `dc8c9b31456e75aa3b1cfe20f1ebc3faca4968bb` (tree `e3c142e23c06bfcb12a1d70299677b623b8b808b`)
- **Base (`origin/main`):** `8525940699526326696df5d6b7d620a9ca5e2d2c` (tree `ad07b1dd2593846c94f51604fbe8ab9c9b94e23b`)
- **Host:** AMD Ryzen 7 9700X (`benchpress`), staged Clang 23.1.4 (`4444af0bee44de2d`), `wf_bench --sweep` (`default` profile for `buster-cc` and `buster-opt -O2`, `headers` for `buster-cxx`).

## Summary

| Driver | Manifest | Corpus | Mean | Slowest | Gate |
| --- | --- | --- | --- | --- | --- |
| `buster-cc` | `ef509a46c64eb613` | `sqlite3` | **0.9990** | 1.0025 | PASS (<= 1.01) |
| `buster-cc` | `ef509a46c64eb613` | `shell` | **0.9994** | 1.0032 | PASS (<= 1.01) |
| `buster-opt -O2` | `dceb250b6b2b24c2` | `sqlite3` | **0.9990** | 1.0025 | PASS (<= 1.01) |
| `buster-opt -O2` | `dceb250b6b2b24c2` | `shell` | **0.9994** | 1.0018 | PASS (<= 1.01) |
| `buster-cxx` | `b11105cae4103fc0` | `headers` | **0.9993** | 1.0028 | PASS (<= 1.01; byte-identical binaries) |

## Runtime (`samerun.sh`)

Ran `runtime/samerun.sh` on `benchpress` under `exclusive.sh` comparing the `buster-opt` `p0` builds (`f820eadf5f57a03b` vs `6fb90bb0811d9e55`) across `speedtest1.c`, `sqlite3.c`, all 34 Lua translation units, and `radbin_main.c` (`-O2` and `-O2 --wf-opt`): **74 same, 0 different** (`runtime/same-objects.txt`).
