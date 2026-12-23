# buster-wf-cc: constant pointers in `->` and `[]` (#5590)

[buster14a/buster#5590](https://github.com/buster14a/buster/issues/5590)'s fix, commit `dc9d559b3ca78737dc9955e63c621505cf6b7185`, against its merge base
`9dd989d2ec2c07507e00548f62140e8678ec0617`, on the Ryzen 7 9700X (`benchpress`) under its lock, CPU 2, on 2026-12-23.
The tested tree's engine source is that commit's; only the fixture `tests/wavefront/values/const_ptr.c` changed after it.

- **Placements:** the eight standard pads, `BUSTER_WF_HOT_PAD_BYTES` and `WF_PAD_BYTES` alike. The check found one
  mismatch between the arms: `wf_handle_directive` and `wf_warp_inactive_if` moved by 0x180 bytes at pad 0.
- **Runs:** `wf_bench --pair --copies 4`, arms base, head and base again; 25 rounds (musl 9), one hold a corpus.
- **Result** (`summary.txt`, from `ratios.py`; after-itself medians, mean of the copies):

| Corpus | base, pad 0 | head / base, mean of the pads | largest | base again, largest |
| --- | ---: | ---: | ---: | ---: |
| `sqlite3.c` | 8.838 ms | 0.9997 | 1.0014 | 1.0012 |
| `shell.c` | 3.254 ms | 1.0012 | 1.0028 | 1.0058 |
| Lua, 33 units | 7.443 ms | 1.0009 | 1.0028 | 1.0016 |
| musl, 1,336 units | 24.918 ms | 0.9998 | 1.0065 | 1.0025 |

User instructions differ by less than 0.001% on each corpus, and every object is identical (1, 1, 33 and 1,336).
`gate-CORPUS.log` has the busiest processes before and after each hold, the counters and the object comparison;
`hashes.txt` the SHA-256 of the binaries that `build.sh` made.

Agent session: [private session](https://claude.ai/code/session_01TiDLnsqr9ck3NTV7jZ3aUJ)
