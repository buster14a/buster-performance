# Executed allocator traffic on the Ryzen 7 9700X

The two compilers are main at c1d531dc1 and the incoming-spill change at 07bb32498. The binaries named in ../native-inputs.sha256 ran with 0, 16, 32 and 48 bytes of text padding. The process used identical executable paths within each pair. Each of the 48 Callgrind traces matches every executed instruction to its image. All SQLite verification hashes and all Lua script outputs agree.

| Text padding | Fewer SQLite mix1 edge reloads | Fewer edge reloads across five Lua scripts | Fewer Lua tables edge reloads |
| --- | ---: | ---: | ---: |
| 0 | 1,954,137 | 2,360,042 | 2,228,740 |
| 16 | 1,954,144 | 2,360,042 | 2,228,740 |
| 32 | 1,954,145 | 2,360,042 | 2,228,740 |
| 48 | 1,954,145 | 2,360,042 | 2,228,740 |

All other Lua traffic categories matched at all placements. For SQLite, the other categories matched at 32 and 48 bytes. At zero padding the paired counts differed by 20 more edge moves, 14 more edge stores, three more ordinary spills, one more ordinary reload and four and five more call saves and restores. At 16 bytes there was one fewer edge move, one more ordinary spill and one fewer call save and restore. The totals for every workload and the per-function differences are in traffic.tsv and sites.tsv. Database-state controls are evaluated separately.

The original captures contain the Callgrind profiles, tagged counts and program verification results. Unpack captures.tar.gz and run `python3 ../counts.py captures regenerated` to regenerate both tables. The driver for all 48 runs is ../trace-current.sh.
