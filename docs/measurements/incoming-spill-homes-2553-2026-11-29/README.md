# Keep an unread incoming spill in its slot

[Buster PR 3726](https://github.com/buster14a/buster/pull/3726) compares parent `c1d531dc1ce3d8313fa46657420019c63b39926b` with `07bb32498f2b7f9388cef05329ab88a77aaeea94`. At a block entry, the allocator keeps a value spilled when all predecessors deliver it in that slot and the register assigned to it would be evicted before any use or outgoing edge. It coalesces the adjacent spill fragments before planning edge and split moves.

The table below gives executed edge reloads removed by the change at each of four text paddings in the **cloud** Callgrind comparison. SQLite mix1 and Lua 5.4.8 were compiled as 34 translation units at baseline x86-64. Every ordinary object matches the same build with the certificate verifier, measurement tags, and both switches together. Each of the eight linked SQLite builds reproduced its expected verification hash. All 40 Lua runs matched the Clang outputs. All 48 traces have zero unmatched executed instructions.

| Text padding | SQLite mix1 | Five Lua scripts | Lua tables alone |
| --- | ---: | ---: | ---: |
| 0 | 1,954,138 | 2,360,042 | 2,228,740 |
| 16 | 1,954,145 | 2,360,042 | 2,228,740 |
| 32 | 1,954,145 | 2,360,042 | 2,228,740 |
| 48 | 1,954,145 | 2,360,042 | 2,228,740 |

For the five Lua scripts all four layouts have the same edge store, edge move, ordinary spill and ordinary reload counts as the parent. SQLite’s 16-, 32- and 48-byte layouts also match the parent in those categories. At zero padding SQLite’s formatter contributes two additional ordinary stores and one additional ordinary reload. The full per-function changes and tagged call traffic are in sites.tsv. The real SQLite dispatch function shrank from 84,342 to 84,104 bytes. This change alone leaves the Lua edge-store and edge-move criteria for #2553 open.

The CFG tests passed 107,503 checks with 1,880 certificates and 167 independent slow-oracle comparisons. Fragment emission passed 261,143 checks. A second 5,000-case run with seed 2719 reproduced the same two aggregate failures on parent and candidate. Both verifiers refused all 91 split-destination mutants and both certificates refused 90. The full logs are included.

Unpack cloud-captures.tar.xz and run `python3 counts.py captures regenerated` to reproduce traffic.tsv and sites.tsv. The archive includes the measured instruction-tagging changes and all raw Callgrind data. Build-inputs.tar.gz contains the build and link commands. The independent 9700X traces use trace-current.sh and the executables named in native-inputs.sha256.
