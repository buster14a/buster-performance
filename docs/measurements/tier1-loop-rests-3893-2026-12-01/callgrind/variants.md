# Variants (callgrind, #1189's tags; BUSTER_X3893 bits of patches/experiments.patch)

Bits: 1 a header after a latch takes its places from it only where every latch is laid out before it; 2 loop rests (second assignment); 4 resting ranges claim nothing; 8 the reloaded values take a register at the header; 16 innermost loops only; 32 guard on loops' weighted transitions and back-edge moves (64: and no innermost loop costs more); 128 taking at the loop's first block in layout, and the guard on marked loops only; 256 victims whose slot the definition stores keep current count as cheap as recipes.

| run | bits | speedtest1 | sqlite3VdbeExec | its S+L | its e+h+x | tables.lua | strings.lua | notes |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| main | - | 2214.65 | 444.96 | 18.21 | 10.57 | 849.52 | 719.13 | |
| x1 | 1 | 2219.07 | 449.19 | 18.05 | 13.42 | - | - | anchor rule: OP_Column's counter is still evicted in its restart loop's header (pressure), and other handlers move more |
| x2 | 2 | 2210.41 | 442.33 | 15.98 | 10.87 | - | - | rests alone: balance_nonroot's 732 K loop stores a third value each iteration (+0.73 M S) |
| x3 | 3 | 2213.16 | 444.88 | 14.46 | 13.16 | - | - | 1+2 |
| y4 | 4 | 2214.65 | 444.96 | 18.21 | 10.57 | - | - | the claims fix alone changes no code in sqlite3VdbeExec |
| y6 | 6 | 2207.65 | 441.70 | 14.91 | 11.96 | - | - | rests and the claims fix; the reloaded values still wait at the header |
| z14 | 14 | 2207.49 | 440.62 | 13.29 | 10.28 | 848.41 | 718.76 | with taking at the header, every loop: balance_nonroot's 286 K loop doubles its spill instructions |
| w30 | 30 | 2207.29 | 440.62 | 13.29 | 10.28 | 848.41 | 718.76 | innermost loops: wherePathSolver +0.40 M (taking at a rotated loop's header) |
| w22 | 22 | 2207.47 | 441.70 | 14.91 | 11.96 | 848.41 | 718.76 | innermost, without taking |
| g62 | 62 | 2207.29 | 440.62 | 13.29 | 10.28 | 848.41 | 719.06 | whole-function weighted guard, before the unread entries keep their slots: still takes wherePathSolver's |
| k62 | 62 | 2206.89 | 440.62 | 13.29 | 10.28 | 849.52 | 719.13 | the same guard after the unread entries keep their slots: rejects Lua's rehash (tables -1.11 M lost) |
| k126 | 126 | 2211.94 | 444.96 | 18.21 | 10.57 | 849.52 | 719.13 | no innermost loop may cost more: rejects OP_Column's |
| m190 | 190 | 2205.80 | 440.62 | 13.29 | 10.28 | 848.41 | 719.06 | chosen: taking at the loop's first block, guard on the marked loops |
| s256 | 256 | 2214.42 | 444.02 | 15.58 | 13.01 | 849.52 | 719.13 | slot-current victims as cheap as recipes alone |
| s446 | 446 | 2212.14 | 446.25 | 10.86 | 18.21 | 848.41 | 719.06 | with the loop rests |
| b1 | branch | 2205.80 | 440.62 | 13.29 | 10.28 | 848.41 | 719.06 | the branch, as written for the pull request: m190's counts |
