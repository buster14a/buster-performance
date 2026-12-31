# Supplemental IR differences

The eight corpora match in full. The extra reader checks cover the values, object shape and Lua compiler fixtures in the [method](../METHOD.md#read-the-dumps-before-interpreting-differences). Of those 268 units, both readers can dump 265. The remaining three participate in the production stream and object comparisons.

To distinguish the strict-aliasing setting from other changes at O2, I compiled two additional versions of the standalone B1 reader on each source tree. I changed only the test configuration. Each row compares parent and candidate using the **same** reader configuration, before inspecting any fields.

| Reader | Strict aliasing | Differing units | Differing instructions | Changed alias ID | Volatile added | Both |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| [O1](extra-O1.txt) | Off by default | 3 | 6 | 0 | 6 | 0 |
| [O1](extra-O1-strict-on.txt) | Forced on | 13 | 105 | 103 | 6 | 4 |
| [O2](extra-O2-strict-off.txt) | Forced off | 3 | 6 | 0 | 6 | 0 |
| [O2](extra-O2.txt) | On by default | 13 | 114 | 112 | 6 | 4 |

With strict aliasing off the two difference reports are byte-identical. With it on the same thirteen units differ at each level. Instruction positions and counts can still depend on optimization level. As a separate check, comparing **different levels** at fixed aliasing changes 54 dumps on each tree. The table uses within-level comparisons throughout.

* In `src/samples/compiler/values/always_inline.c`, `k_volatile` dereferences a `volatile int *`. The load acquires a volatile flag there and in the expansion inside `ai_declarators`. The same source is included by `always_inline_needed.c`.
* In `type_quals.c`, the old-style definition of `tq_old` declares `volatile int *q, r;`. The object `r` itself has volatile type. The parameter store and a load now carry the flag.
* The other changes affect type-based alias IDs. At default O2 these include 44 atomic instructions with unchanged flags. All five new volatile loads and the one new volatile store above remain in the raw check. The [production comparison](production-units.txt) flags the same 13 files at O2. The object inventory still matches at all four levels.

### Alias classes

A changed alias ID can affect which memory accesses the optimizer treats as independent. In the two readings with strict aliasing enabled, the transitions are as follows. The IDs are the `BUSTER_WF_TBAA_*` constants in `src/buster/compiler/opt/state.h`. [audit.c](../audit.c) checks these counts directly from the instruction reports.

| Parent class | New class | O1 with strict aliasing | O2 |
| --- | --- | ---: | ---: |
| Universal | Arithmetic | 74 | 78 |
| Universal | Pointer | 15 | 15 |
| Integer | Pointer | 3 | 3 |
| Integer | Float or double | 3 | 3 |
| Integer | Record | 7 | 12 |
| Record 19 | Shared class 16 for an untagged record | 1 | 1 |
| **Total** | | **103** | **112** |

All 44 atomic instructions in each comparison are in the first row. The last two rows are all aggregate loads and stores. The last row is the store in `ga_variadic` in `gnu_asm.c`, whose `GaFive` is an untagged struct. These results account for the metadata changes. Identical object bytes at the tested levels do not rule out a change in a future pass that uses the metadata.

## How to repeat the control

Use the [build setup](../METHOD.md#inputs-and-compilers) on each revision. The host compiling the two diagnostic readers can use `-O0`. The target configuration is set in the test file.

```bash
for spec in '1 true' '2 false'
do
    read -r level enabled <<< "$spec"
    dest="$D/override-$level"
    mkdir "$dest"
    sed "s/cfg.opt_level = WF_OPT_O1;/cfg.opt_level = WF_OPT_O$level; cfg.strict_aliasing_explicit = true; cfg.strict_aliasing = $enabled;/" \
        src/tests/compiler/opt/b1.c > "$dest/b1.c"
    test "$(grep -c 'cfg.strict_aliasing_explicit = true' "$dest/b1.c")" = 1
    clang "${host[@]}" "${flags[@]}" -O0 -std=c17 -Wno-unused-function -Isrc/tests/compiler/opt \
        "$dest/b1.c" -o "$dest/wf_opt_b1_test" -lm
done
```

Use `--file` and `--dump-bin` with the same flags and filenames as the default extra corpus. The [hash directory](../hashes/) contains a separate `extra-{base,head}-O{1,2}` manifest for each default setting and additional manifests ending in `-strict-on` or `-strict-off` for the overrides. Compare first, then use [irdiff.c](../irdiff.c) on each mismatch. It modifies an in-memory copy and regenerates checksums to check whether the listed changes explain every byte. It never rewrites the original dumps. [audit.c](../audit.c) checks the [table](strict.tsv), unit names, hashes, and instruction counts without a compiler checkout.
