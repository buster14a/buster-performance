# Dispatch in Lua after static label storage

> Recovered on December 28 from the exported session. The instruction classes, the object listings, `audit.tsv` and the driver hashes that it
> named were on that session's machine and are lost, so those links are plain text here. [README.md](README.md) says what was checked again.

The [plan](PLAN.md) was fixed before measuring. [Main's program](../wavefront-opt-whole-6092-2026-12-27/RUNTIME.md#lua-dispatch-on-this-main) has one indirect jump in `luaV_execute`. A loop trip can execute both a direct jump to that address and the indirect jump held there. The in-memory table already has static storage. No interpreter or benchmark code changed.

## Two ways of separating those jumps

1. The fixed-address control uses [the published patcher](../ftlc-comparison-2026-12-26/scripts/patchjmp.py) on the unmodified compiler's object. The direct jumps all lead to a jump through RCX. Replace them by jumps through RCX, filling any remaining bytes with `int3`. The two-byte jump has no spare bytes. The 76 five-byte jumps leave 228 padding bytes. [A separate C check](tools/audit.c) identified those places from the unmodified disassembly and verified the old displacements and **every byte** in the object and eight executables. The ordered `nm -nS` listings also match.
2. The [compiler](code/change.patch) does the edge's parallel moves, then uses the single physical indirect jump if the target has no other operation and is not next in layout. This allows K-Emit to use the target's actual register or frame operand. A fallthrough can still use the original block and its indirect jump. There is no rewrite of labels, values, edge stubs, B1's control flow or the allocator. A target that computes the address before it jumps keeps that code.

On all eight [linked layouts](layout/jumps.tsv), the original has 270 direct jumps, one register jump and 77 direct jumps to that register jump. The compiler result has 193 direct jumps, 78 register jumps and no direct jump to an indirect jump. There are 6,030 instructions before and after. The replacement shortens the function by 228 bytes, from 23,438 to 23,210. The control keeps the original size, with 228 unexecuted padding instructions.

Across the six full builds, `lua_lvm.o` is the only one of 61 objects that changed after [accounting for radlink's timestamp](../wavefront-opt-whole-6092-2026-12-27/STAGING.md#checking-main-after-6552). All eight Lua executables changed. Every other linked byte passed the same comparison. The compiler's own unoptimized object and executable match the candidate exactly.

## What executes

Local Callgrind 3.24.0, layout zero, all five scripts, with explicit PLT attribution. Use the dispatch rows for `luaV_execute` and the instruction classes for the application. Each result column below totals all scripts. The first six entries count instructions or visits. The final row includes the libraries.

| Quantity | Main | Fixed addresses | Compiler |
|---|---:|---:|---:|
| Direct jumps in the function | 87,219,013 | 38,505,530 | 38,505,530 |
| Direct jumps to the indirect jump | 48,713,483 | 0 | 0 |
| Indirect jumps in the function | 55,084,509 | 55,084,509 | 55,084,509 |
| Function instructions | 2,752,967,420 | 2,704,253,937 | 2,704,253,937 |
| Application jumps of either kind | 215,397,537 | 166,684,044 | 166,684,041 |
| Application instructions | 5,145,791,185 | 5,097,077,637 | 5,097,077,585 |
| All instructions | 5,579,172,280 | 5,530,458,535 | 5,530,458,680 |

The function executes exactly **48,713,483 fewer instructions** in both versions. For each script separately, the difference equals the original number of jumps to the indirect jump. That is 0.873% of all traced instructions on main. Small differences elsewhere in the program remain in the totals. Branch prediction and address placement can move cycles much more than instruction count. The 9700X measurements decide whether the gain holds in the compiler's code.
