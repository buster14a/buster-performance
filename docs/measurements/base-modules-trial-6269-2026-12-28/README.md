# A trial of Mod 3's base modules (buster#6269)

December 28, 2026, on buster `afae25a2c`, the merge of Mod 2, in a container with 4 CPUs. The pinned clang and libclang are 23.1.4.
Nothing here is a timing. The design that rests on it is
[docs/modules.md, "Mod 3: the base"](https://github.com/buster14a/buster/blob/main/docs/modules.md#mod-3-the-base).

**The question:** can `lane.c` be taken apart into `arena`, `lane` and `exit_helper` without changing a program, and does the planned
proof notice a definition that got lost?

**The answer** (`results.txt`):

| | |
| --- | --- |
| `buster-ld` | The same assembly text as today: 357,074 lines, the same hash |
| `build/compiler`, linked from its four units and the six benchmarks | The same sizes of `.tdata`, `.tbss`, `.bss`, `.bss.buster_start`, `.init_array` and `.fini_array` as today's. `test-lanes` passes |
| Definitions in `lane.c`, over 13 builds | 4,083 before and 4,083 after, each in the file that it was meant for, exactly once |
| Their text | The same, but for `thread_context` in two builds. Its first line is chosen by an `#if` about `BUSTER_UNIT`, and clang's place for it covers both choices |
| Variables that the four units share | 17 in the plain builds. The builds with ASan also share `lane_test_resources`. Each has exactly one owner |
| Three planted faults, with names, files and lines left in place | All found: a body that became a prototype (13 builds), a variable that became `extern` (7), a statement missing in a function that only sanitizer builds have (7) |
| The same faults in the list that `modules raw` prints today | Not one difference, in any of the 13 builds. It prints the same row for a prototype and for a body. A review of the plan had found that |
| The six files that 3b takes apart, in 21 builds | 531 definitions and 123 declarations |

**What `os.h`'s rules rest on** (`probes.txt`):

- After a failed read `errno` is untouched with the kernel's call, and changed through the C library.
- A refused mapping gives -22, while `MAP_FAILED` is -1.
- ASan reports an overflow by `read` only through the C library.
- An interrupted write, a short write and a refused mapping come from the plain kernel, each time in 20 runs.
- A weak thread-local variable that two objects define takes its space twice.

## Files

- `run.sh BUSTER LLVM LIBCLANG` does all of the first table, in about a minute. It calls `split.py` (the move), `roles.py` (gives
  `modules.c` a second output: what each item contributes), `plant.py` (the faults) and `account.py` (the comparison).
- `probes.sh BUSTER LLVM` builds and runs `probe.c`, in a few seconds.
- `split.py` takes its cutter, `chunks.py`, from [the first trial](../module-design-6269-2026-12-24/trial).

**These are scripts of a trial,** which take some shortcuts: they decide by a word search who uses a name. The tool is
`restructure`, which Mod 3a teaches to move definitions, in C and from a committed list.
