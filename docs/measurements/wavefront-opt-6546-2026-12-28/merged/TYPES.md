# Demand and qualifier depth

All cases in this control have the same 1,024 declaration groups. Each group has a scalar, two pointer levels, an optional array, a typedef, two objects, a copy, a callback and a record. The body can query none, one, 16, 256 or all 1,024 groups. Each query calls its callback and reads the value through the result, the record member and both objects. An extra sibling object and a second field are never queried. The experiment distinguishes the cost of recording a declaration from the cost of projecting its type when a body uses it.

## How much is used?

[The fixed-path comparison](checks/density-matched.tsv) uses one fresh process per input at O2. The numbers are estimates of executed compiler instructions. The ordinary source uses `extern __typeof__(origN) copyN`. The control spells the same declaration as `extern TN copyN`. Both give the same IR and objects per revision and level. The table uses the default tile and the first spelling except for the last column.

| Groups used | Merged types | Resolved types | Resolved signatures | Merged instructions | Resolved instructions | Forced early | Change | With typedef |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 0 | 4,253 | 21 | 0 | 28,426,182 | 21,834,512 | 33,896,461 | −23.19% | −23.38% |
| 1 | 4,254 | 28 | 1 | 28,462,128 | 21,876,489 | 33,932,425 | −23.14% | −23.33% |
| 16 | 4,269 | 132 | 16 | 29,049,607 | 22,562,375 | 34,518,244 | −22.33% | −22.48% |
| 256 | 4,509 | 1,276 | 256 | 38,265,474 | 33,286,093 | 43,708,797 | −13.01% | −12.83% |
| 1,024 | 5,277 | 4,252 | 1,024 | 67,728,456 | 67,644,125 | 73,090,760 | −0.12% | **+0.20%** |

The saving shrinks as more declarations are used. At full use the direct typedef form costs 133,639 more instructions, or 0.20%. With 64-token tiles this rises to 0.203%. This is a generated stress case. The five pinned unity builds all use fewer instructions on the new reader.

The [capture data](checks/density.tsv) show 1,792 attribute entries throughout the new runs. They preserve information the frontend adjusts, even for unused declarations. For the first spelling the logical capture size at zero uses fell from 156,818 to 58,237 bytes. At full use it rose from 664,682 to 668,725 bytes. Both the number of declarations and the share used by bodies affect the result.

## Is the type correct?

[The independent type check](type-paths.c) constructs expectations directly from the declaration number. It tests all eight combinations of const, volatile and atomic on the scalar, eight combinations of const, volatile and restrict at each pointer, and both choices of an intervening array. It checks original, copy, typedef, physical field, callback argument and callback result. [All 36,864 checks](checks/type-paths.tsv) passed in forward, reverse and forced-early order with both tile settings. Both demand orders also check that unused siblings retain empty caches. This test has the frontend resolve the layout. The production inputs instead declare an external instance so use can trigger completion.

[The access check](type-access.c) derives required accesses independently for each query, including the volatile local pointer when one is declared. It decodes each serialized module, checks pointer and scalar widths, and requires the atomic loads to use sequential consistency. In the largest file there are 13,824 loads, 512 local stores, 6,656 volatile loads and 2,048 atomic loads. The last two sets overlap by 1,024. The [Clang comparison](checks/type-clang.tsv) agrees on every query's volatile pointer, volatile integer, volatile store, atomic and volatile atomic counts at O0, O1 and O2 in both spellings.

| Comparison | O1 | O2 |
| --- | --- | --- |
| Resolved to forced early | All IR and objects identical | All IR and objects identical |
| Direct typedef to `__typeof__` | All IR and objects identical | All IR and objects identical |
| Merge to resolved | Different IR at every nonzero use count. Different objects at 16, 256 and 1,024 uses | All IR and objects identical |

On the merge and the prerequisite, O1 missed 512 volatile flags when reading through a record member with a nonvolatile outer pointer. [The positions](checks/type-missing.tsv) split equally between middle pointers and scalar objects. [The differences](checks/type-flags.txt) account for every changed byte after reserialization with the earlier flags. In query 771, the code generator folded the read left unmarked in [the old IR](checks/type-before.ir) into an XOR. [The new IR](checks/type-resolved.ir) marks the read volatile. The [per-input checks](checks/type-access.tsv) found no missing or spurious flags, and no atomic-order mismatches in either new mode.

The [runtime driver](type-exec.awk) defines the objects independently. It puts four distinct nonzero digits into separate four-bit positions of each answer. It also checks every callback's argument and invocation count. [Every one of the 160 objects](checks/type-exec.tsv) ran against drivers built with GCC and Clang. All 320 executions passed, with 83,008 callback invocations in total. Value checks alone cannot establish volatile behavior.

## Repeat

Use the [build settings](METHOD.md) with the resolved source tree as working directory. The test loader includes the regular capture test source.

```bash
clang "${host[@]}" "${flags[@]}" -std=c17 -Wno-unused-function \
    -Isrc/tests/compiler/opt -O0 "$K/type-paths.c" -o "$W/type-paths" -lm
mkdir "$W/shapes"
cd "$W/shapes"
"$W/type-paths" > paths.tsv
cmp paths.tsv "$K/checks/type-paths.tsv"
"$W/type-paths" --source > cases.c
sha256sum --quiet -c "$K/checks/type-paths.sha256"
for n in 0 1 16 256 1024
do
    for d in 0 1
    do
        awk -v used="$n" -v direct="$d" -f "$K/type-uses.awk" cases.c > "u$n-$d.c"
    done
    awk -v used="$n" -f "$K/type-exec.awk" "u$n-1.c" > "driver-$n.c"
done
sha256sum --quiet -c "$K/checks/type-uses.sha256"
```

For each pair copy the generated file to `unit.c`. Syntax-check with Clang and GCC in C17 mode. Use the normal O1 and O2 B1 readers with `--file unit.c --dump-bin FILE`. For the regular compiler use `-O1` or `-O2` with `-w --opt-report --opt-capture-stats --opt-strict --opt-verify --tile-target N -c unit.c -o FILE`, with N equal to 0 and 64. Use the normal, prerequisite and resolved binaries and the resolved binary again with `--opt-eager-decls`. Every tile pair must agree and the reader dump is independent of this driver flag.

Compile [type-access.c](type-access.c) with the same include path as [irdiff.c](../irdiff.c). Run it with each dump and its use count. It writes its summary to standard output and the positions of missing or spurious flags to standard error. Run `irdiff` on each unequal pair for the full byte reconstruction. For the Clang check pipe `clang -std=c17 -O2 -S -emit-llvm -o - u1024-0.c` into `awk -f "$K/type-clang.awk"`. Repeat for both spellings and all three levels. For the dynamic check, build each driver with `-std=c17 -fno-pie -O1 -c` using both reference compilers and link it with each matching object using `-no-pie`. Execute each program. An additional reference run links the same driver with the other spelling compiled by the reference compiler at O2.

The preliminary object and IR table includes single-pass instruction counts with variable driver paths. The reported estimates come from a separate forward and reverse run with one path for the executable, one for the input, one for the output and the same environment. Move the object after **every** run so the next compiler sees a fresh output path. [The first comparison](trials/reused-output.tsv) left the prior object in place. [Three direct controls](trials/new-vs-reused.tsv) found a 391-instruction difference between creating and replacing that output. The corrected run exactly reproduces the one fresh count and is lower by 391 on all 159 other observations. All 80 paired counts agree and every counted object matches the uninstrumented build.
