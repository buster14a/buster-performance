# The optimizing path's scalar encoder on `sqlite3.c` (buster#5829, PR buster#5902), 2026-12-22

**1.61 M `cycles:u` and 5.63 M instructions** encode B2's stream for `sqlite3.c` and relax its branches: 189,082 ops, 8.5 cycles
and 29.8 instructions an op, warm, one thread. #5520's `-O1` budget for encoding the whole stream is 2.80 M.

The stream here is not the whole one. It leaves out 39,735 ops that are not one instruction yet (calls' arguments, divisions,
parameters, memory copies and the like), so this is no final number for that budget. It also leaves out what turns B2's blocks into
a stream, which is not written yet.

| | Median of 5 | Range |
| --- | ---: | ---: |
| `cycles:u`, 1,000 encodes and the set-up | 1,747.1 M | 1,740.0 to 1,749.7 M |
| `cycles:u`, the set-up alone | 136.1 M | 135.3 to 141.7 M |
| **Difference, for one encode** | **1.611 M** | |
| Instructions, for one encode | 5.632 M | |
| Branch misses, for one encode | 0.44 K | |

## What ran

- buster `758a37853989e737e524619f82ec56a4893a28b0`, the head of PR #5902 when measured.
- `enc_5902` (SHA-256 `ad83f80eb24119f5777f3f5dfd665e385232054811beea35c0be32a5fa6b9258`), built there with clang 23.1.8:
  `clang -std=c17 -O3 -march=znver5 -static -fno-stack-protector -fno-strict-aliasing -Wall -Wextra -Werror -Wno-unused-function -Isrc tools/wavefront/wf_opt_enc_test.c`
- `sqlite3_5902.wfir` (SHA-256 `41f9535ee1f61294751fffb2550e20cf2e2b72ce8f13416845050820e9e437b8`), made by the same tree's
  `wf_opt_b1_test --file sqlite3.c --dump-bin … -w -I<its folder> -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION`, `wf_gates`'
  flags, from a `sqlite3.c` with SHA-256 `0a409f1633283fa31a9126b11fbfd64a1991c5d30defad07e5745d4667f5e23d`.
- Ryzen 7 9700X (`benchpress`), one hold of the shared lock, pinned to CPU 2: [`receipt.sh`](receipt.sh), whose output is
  [`receipt.log`](receipt.log). Its `hostname` line failed, since that host has no such command.

Before measuring, `--check` compared the same stream's 716,286 bytes with clang's encoding of it (716,269 bytes): the same
instructions, with every reference leading to the same place.
