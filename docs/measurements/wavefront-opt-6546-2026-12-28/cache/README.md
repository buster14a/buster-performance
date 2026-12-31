# Data cache estimate for the resolved-type prototype

The [shell review](https://github.com/buster14a/buster/pull/6786#issuecomment-8173420132) requested a cache comparison on a different design. This experiment uses the two [local revisions](../revisions.txt). The cloud CPU exposes no hardware performance counter device. These numbers are **simulated data fills**, with three fresh `-O2` batch runs per compiler, using the same ordered inputs as the [instruction counts](../totals.tsv). Every one of the [9,564 output objects](verified.txt) has its regular release digest.

| Corpus | Memory events | L1D fills, base → head | Change | L2 data fills, base → head | Change |
| --- | ---: | ---: | ---: | ---: | ---: |
| [c-testsuite](ctest220.tsv) | −18.25% | 908,444 → 882,755 | −2.83% | 108,526 → 105,792 | −2.52% |
| [musl](musl1336.tsv) | −25.28% | 17,968,755 → 17,242,608 | −4.04% | 3,371,776 → 2,973,525 | −11.81% |
| [Lua](lua33.tsv) | −10.53% | 1,822,124 → 1,782,723 | −2.16% | 629,643 → 603,432 | −4.16% |
| [SQLite](sqlite3.tsv) | −1.13% | 4,226,936 → 4,212,621 | −0.34% | 1,099,043 → 1,082,661 | −1.49% |
| [SQLite shell](shell.tsv) | −1.54% | 1,201,305 → 1,198,669 | −0.22% | 324,805 → 319,205 | −1.72% |
| [RAD Debugger](raddbg.tsv) | −1.18% | 17,940,428 → 17,861,189 | −0.44% | 8,398,676 → 8,326,841 | −0.86% |
| [radbin](radbin.tsv) | −2.10% | 3,794,387 → 3,769,198 | −0.66% | 1,563,897 → 1,534,989 | −1.85% |
| [lnk](lnk.tsv) | −1.20% | 6,837,983 → 6,822,862 | −0.22% | 2,339,598 → 2,308,166 | −1.34% |

Values are rounded means. [changes.tsv](changes.tsv) gives the ratios of unrounded totals and [runs.tsv](runs.tsv) the underlying counts. The linked per-function files sum the three runs. Compiler inlining affects which function gets credit for an access.

For the shell, L1D fills fell by about 2,636 and L2 fills by 5,600 per run. The new `wf_opt_project_cold` accounts for about 3,152 L1D fills and 149 L2 fills. The change in `wf_opt_make_func` saves about 1,209 L1D fills and 1,291 L2 fills. Other work also moves between functions, especially the function cache and prototype reader. On SQLite the corresponding **overall** reductions are about 14,315 L1D and 16,382 L2 fills. There is no indication here of widespread extra data misses on those two inputs.

All eight L1D and all eight L2 ranges are lower on the candidate in these three runs. For example, the shell ranges are 1,200,919–1,201,796 and 1,198,359–1,199,106 for L1D and 324,667–324,912 and 319,090–319,264 for L2. An earlier revision had small increases on lnk and radbin. A single code placement can give a misleading picture of such small changes.

[Page faults](../checks/memory.tsv) are measured separately on the **uninstrumented** compilers. Mean minor faults went from 571.0 to 535.7 on the shell and from 1,061.0 to 953.3 on SQLite. The newly reserved scratch space is faulted in only as used.

## What this measures

The model uses the [repository's geometry](https://github.com/buster14a/buster/blob/614ae0361648b2f23b0db3a6a6ce954d65cc0d50/docs/commands/wavefront-timing.md#L401), 64-byte lines, a 48 KiB 12-way L1D and a 1 MiB 16-way L2. Each level uses least recently used replacement and sees the misses from the previous one. Caches start empty. The standard Pin kit was unavailable. [annotate.c](annotate.c) instead inserts calls to [model.c](model.c) into Clang's release assembly after instruction selection and register allocation. The callback saves the original flags and general registers, leaves the red zone clear and uses no vector or mask register. It runs without threading or allocation.

One event represents an original explicit memory operand or implicit stack access, including calls and returns. A read-modify-write touches its lines once. A repeated string instruction visits the lines covered by its count. The model respects lane masks, broadcast width, packed expand addresses and the signed scaled indices of gathers and scatters. For contiguous masked memory the model uses the enabled lane positions. It treats gathers and scatters in lane order. Visits can touch more than one line. Code in the translation unit includes the driver's memory helpers. Out-of-line library code, the kernel, inserted calls, instruction traffic, speculative traffic, prefetching and writebacks are outside the model. The line number comes from the virtual address. Code instrumentation, stack placement and address layout can change conflicts. Small differences need hardware confirmation.

[width.c](width.c) reads a separate LLVM disassembly of the original object and checks the number, order and widths of operands by function, including stack accesses. Both comparisons match completely. For gathers and scatters this checks the element width. [check.c](check.c) tests the cache and lane rules, including replacement, line crossings, negative indices and repeated instructions, under ASan and UBSan. See [test result](check.txt) and [static checks and run digests](verified.txt).

## Repeating the trace

Use [METHOD.md](../METHOD.md) for `host`, `flags`, `link`, `sys`, `R`, `W`, `I` and `compare`. The assembly reader understands the exact two release assemblies in this measurement. It has no production role. Build these tools first.

```bash
common=(-std=c17 -O2 -Wall -Wextra -Werror)
for tool in annotate width decode
do
    clang "${common[@]}" "$R/cache/$tool.c" -o "$W/$tool"
done
clang "${common[@]}" -O3 -mgeneral-regs-only -ffreestanding -fno-builtin -mno-red-zone \
    -fno-stack-protector -fno-pie -mpopcnt -c "$R/cache/model.c" -o "$W/model.o"
test -z "$(nm -u "$W/model.o")"
clang "${common[@]}" -fno-omit-frame-pointer -fsanitize=address,undefined "$R/cache/check.c" -o "$W/check"
ASAN_OPTIONS=detect_leaks=0 "$W/check"
```

From each source tree, set `A` to a distinct absolute directory and run the following with a fresh output path per invocation.

```bash
clang "${host[@]}" "${flags[@]}" -fno-pie -S src/buster/app/opt.c -o "$A/buster-opt.s"
clang -c "$A/buster-opt.s" -o "$A/unmarked.o"
"$W/annotate" < "$A/buster-opt.s" > "$A/marked.s" 2> "$A/names"
llvm-objdump -d --no-show-raw-insn --x86-asm-syntax=intel "$A/unmarked.o" |
    "$W/width" "$A/marked.s" "$A/names"
clang -fno-pie "$A/marked.s" "$W/model.o" -o "$A/buster-opt" "${link[@]}"
for pass in 1 2 3
do
    QUIET=1 "$W/compare" "$I" "$A" "$A/run$pass" batch "${sys[@]}"
    (cd "$A/run$pass" && sha256sum --quiet -c "$R/hashes/batched.sha256")
done
```

The log for each corpus holds four little-endian 64-bit counters per function in map order. [decode.c](decode.c) checks the lengths and derives the tables. In a scratch directory with an empty `cache` subdirectory, run `"$W/decode" "$BASE_DIR" "$HEAD_DIR" 1 > cache/runs.tsv`. The last argument is the starting directory number. The recorded run used directories 4 through 6 after testing the mask implementation. Neither build's instrumentation enters a cycle comparison.
