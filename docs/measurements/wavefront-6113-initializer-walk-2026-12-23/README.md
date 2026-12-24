# Wavefront: the initializer walk's designators, ranges and unions (buster#6113 and others)

Main `07992c42db` against buster#6233's `c7a93cfeb5`. `run1/` is an earlier pair, main `a8c8ac0181` against `c116965e09`,
from before #6103 and #6189 were merged and before the fixes that followed.

- **Host:** Ryzen 7 9700X (`benchpress`), under `exclusive.sh`, pinned to CPU 2.
- **Binaries:** built in a cloud container with the pinned clang 23.1.4 and the znver5 host flags (`build.sh`), then
  stripped. `hashes.txt` has their SHA-256.
- **Gate:** `gate.sh` (25 repetitions), `gate-rad.sh` for `raddbg_main.c` (11) and `gate-lua.sh` for Lua's 33 files in one
  command (25, and 13 at `-O2`): `wf_bench --pair --copies 4`, arms main, head and main-again (the A/A control). Means of
  the copies' after-itself medians; ratios are to main. The objects of every load are identical.
- **Result:** every ratio is under 1.01, the largest 1.0088 (Lua, `buster-wf-cc`). `buster-wf-cc` is 0.4 to 0.6% slower at
  the means, above its controls; `buster-wf-opt` shows no change.

**`buster-wf-cc`**

| Unit | Placement | main | head | main again | main's copy spread |
| --- | --- | --- | --- | --- | --- |
| `sqlite3.c` | p0 | 9.306 ms | 1.0013 | 1.0005 | 0.15% |
| `sqlite3.c` | p16 | 9.250 ms | 1.0065 | 1.0016 | 0.20% |
| `sqlite3.c` | p32 | 9.228 ms | 1.0063 | 1.0003 | 0.36% |
| `sqlite3.c` | p48 | 9.193 ms | 1.0028 | 1.0003 | 0.11% |
| `sqlite3.c` | p1040 | 9.200 ms | 1.0028 | 0.9988 | 0.46% |
| `sqlite3.c` | mean | | 1.0039 | 1.0003 | |
| `shell.c` | p0 | 3.378 ms | 1.0025 | 1.0016 | 0.83% |
| `shell.c` | p16 | 3.364 ms | 1.0067 | 1.0023 | 0.20% |
| `shell.c` | p32 | 3.381 ms | 1.0034 | 0.9988 | 1.16% |
| `shell.c` | p48 | 3.374 ms | 1.0078 | 1.0043 | 0.07% |
| `shell.c` | p1040 | 3.360 ms | 1.0053 | 1.0022 | 0.05% |
| `shell.c` | mean | | 1.0051 | 1.0018 | |
| `raddbg_main.c` | p0 | 34.890 ms | 1.0051 | 0.9990 | 0.46% |
| `raddbg_main.c` | p16 | 34.964 ms | 1.0045 | 0.9975 | 0.37% |
| `raddbg_main.c` | p32 | 34.878 ms | 1.0042 | 1.0010 | 0.49% |
| `raddbg_main.c` | p48 | 34.843 ms | 1.0060 | 0.9998 | 0.09% |
| `raddbg_main.c` | p1040 | 34.899 ms | 1.0051 | 1.0007 | 0.17% |
| `raddbg_main.c` | mean | | 1.0050 | 0.9996 | |
| Lua, 33 files | p0 | 7.444 ms | 1.0000 | 1.0010 | 0.18% |
| Lua, 33 files | p16 | 7.458 ms | 1.0088 | 1.0053 | 0.54% |
| Lua, 33 files | p32 | 7.549 ms | 1.0046 | 0.9969 | 1.13% |
| Lua, 33 files | p48 | 7.504 ms | 1.0071 | 0.9998 | 0.48% |
| Lua, 33 files | p1040 | 7.443 ms | 1.0076 | 0.9987 | 0.40% |
| Lua, 33 files | mean | | 1.0056 | 1.0003 | |

- `sqlite3.c`: `instructions:u` 105,567,111 to 105,701,195 (+0.127%), largest ratio 1.0065
- `shell.c`: `instructions:u` 36,458,493 to 36,476,019 (+0.048%), largest ratio 1.0078
- `raddbg_main.c`: `instructions:u` 481,797,404 to 484,166,858 (+0.492%), largest ratio 1.0060
- Lua, 33 files: `instructions:u` 85,845,234 to 85,937,202 (+0.107%), largest ratio 1.0088

**`buster-wf-opt -O2`**

| Unit | Placement | main | head | main again | main's copy spread |
| --- | --- | --- | --- | --- | --- |
| `sqlite3.c` | p0 | 41.313 ms | 1.0033 | 1.0001 | 0.58% |
| `sqlite3.c` | p16 | 41.475 ms | 0.9952 | 0.9984 | 0.44% |
| `sqlite3.c` | p32 | 41.233 ms | 1.0030 | 1.0006 | 0.08% |
| `sqlite3.c` | p48 | 41.370 ms | 1.0012 | 0.9974 | 0.57% |
| `sqlite3.c` | p1040 | 41.543 ms | 0.9929 | 0.9974 | 0.94% |
| `sqlite3.c` | mean | | 0.9991 | 0.9988 | |
| `shell.c` | p0 | 13.039 ms | 1.0021 | 0.9997 | 0.44% |
| `shell.c` | p16 | 13.055 ms | 0.9969 | 1.0014 | 0.25% |
| `shell.c` | p32 | 13.032 ms | 1.0041 | 1.0009 | 0.18% |
| `shell.c` | p48 | 13.021 ms | 1.0013 | 1.0025 | 0.21% |
| `shell.c` | p1040 | 13.061 ms | 0.9976 | 1.0001 | 0.36% |
| `shell.c` | mean | | 1.0004 | 1.0009 | |
| Lua, 33 files | p0 | 27.621 ms | 0.9990 | 1.0007 | 0.19% |
| Lua, 33 files | p16 | 27.662 ms | 0.9958 | 1.0002 | 0.16% |
| Lua, 33 files | p32 | 27.912 ms | 0.9972 | 1.0001 | 1.12% |
| Lua, 33 files | p48 | 27.629 ms | 1.0006 | 1.0022 | 0.21% |
| Lua, 33 files | p1040 | 27.656 ms | 0.9969 | 1.0013 | 0.44% |
| Lua, 33 files | mean | | 0.9979 | 1.0009 | |

- `sqlite3.c`: `instructions:u` 422,147,691 to 422,658,659 (+0.121%), largest ratio 1.0033
- `shell.c`: `instructions:u` 129,439,576 to 129,467,168 (+0.021%), largest ratio 1.0041
- Lua, 33 files: `instructions:u` 209,492,424 to 209,578,040 (+0.041%), largest ratio 1.0006
