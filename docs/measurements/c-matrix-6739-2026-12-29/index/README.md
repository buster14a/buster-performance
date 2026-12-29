# Builtin and compiler header index

[Original declarations](https://github.com/buster14a/buster-performance/tree/df5c8fbe9f/docs/measurements/c-compat-6739-2026-12-29/inventory)
· [Header records](https://github.com/buster14a/buster-performance/tree/df5c8fbe9f/docs/measurements/c-compat-6739-2026-12-29/headers)
· [Manual locators](https://github.com/buster14a/buster-performance/tree/df5c8fbe9f/docs/measurements/c-compat-6739-2026-12-29/language/manual)
· [Measured subsets](../observations/README.md)
· [SHA-256](sha256.txt)

Start with [names.tsv](names.tsv). Each of the 8,491 rows identifies an
exact spelling in the current probe set. The four short answer columns
are hosted GNU17 on Linux x86-64 at the original baseline. The six
declaration locators and `first_mention` are one-based **file lines**
including the heading in the original TSV. Zero means no record.
Use the spelling to collect additional definitions. `manual` counts
rows in mentions.tsv, including repeated mentions.
`compiler_header_uses` counts direct lexical mentions across the four
profiles below. A mention, a positive query and successful execution
give three different kinds of evidence.

| Locator | Input under inventory |
| --- | --- |
| gcc_generic | gcc-generic.tsv |
| gcc_x86 | gcc-x86.tsv |
| gcc_explicit | gcc-explicit.tsv |
| clang_common | clang-Builtins.tsv |
| clang_x86 | clang-BuiltinsX86.tsv |
| clang_x86_64 | clang-BuiltinsX86_64.tsv |
| first_mention | mentions.tsv |

`inspect` determines where to investigate next. It is a provisional
classification. It includes 80 mention-only names, 30 C keywords, 137
Microsoft-mode candidates and 178 language guards requiring inspection.
The 16 entries seen only with Clang's C2Y_LANG are experimental.
Additional vendor aliases, gated definitions, overloaded signatures
and unsupported targets still need individual applicability decisions.
There is no coverage percentage derived from this candidate count.

## Signatures and prerequisites

Use `signature_group` to select [common](common.tsv) or [x86](x86.tsv).
For a name with multiple matching declarations the fields can contain
several values separated by a vertical bar. Consult the input records for
individual availability conditions, alternate declarations and attributes.

* [GCC symbolic types](types.tsv) resolve 6,751 of 6,799 registration
  records, including target aliases and the 38 x86 entries dispatched by
  selector at [i386-builtins.cc, lines 607–649](https://github.com/gcc-mirror/gcc/blob/78d4ac73dd/gcc/config/i386/i386-builtins.cc#L607-L649).
  The remaining 48 have `BT_LAST` and need special handling. The 199
  additional explicit records are tracked separately. The type keys
  reflect compiler modes and internal types, including availability
  conditions. Resolve them against the active ABI before calling.
* Clang signatures, language and header guards, behavior flags,
  required features and vector width come from the pinned TableGen
  records. A placeholder such as `void(...)` under CustomTypeChecking
  requires reading the semantic rule. It cannot safely drive a call.
* GCC mask pairs and pattern names are metadata from the target
  registration table. Clang's Constexpr flag is declaration evidence.
  Check the actual object, constant expression and operation independently.
  Missing data is marked with a dash.

## Dialects, hosted and freestanding

Read each string left to right, hosted first and freestanding second
within each pair. The digits 1 and 0 mean yes and no. A dash means
there is no observation, for example a rejected mode or missing operator.
A diagnostic gives no feature credit. The ISO runs use pedantic errors.
The experimental runs use selectors without the additional ISO flag.

| Pairs, in order | __has_builtin baseline | __has_builtin selector | __has_constexpr_builtin selector and references |
| --- | --- | --- | --- |
| c90, iso9899:199409, c99, c11, c17, c23 | [ISO](iso.tsv) | [ISO](selector-iso.tsv) | [ISO](constexpr-iso.tsv) |
| gnu90, gnu99, gnu11, gnu17, gnu23 | [GNU](gnu.tsv) | [GNU](selector-gnu.tsv) | [GNU](constexpr-gnu.tsv) |
| c2y, gnu2y, experimental | [C2y](experimental.tsv) | [C2y](selector-experimental.tsv) | [C2y](constexpr-experimental.tsv) |

* The original ddd68523f results for both Buster drivers match the full
  [repeat on a971d14ad](main-runs.tsv) after #6672. Each answers 12 of
  26 profiles. The [selector at 5dbde77e6](selector-runs.tsv) answers
  22, each with 236 positives. Its four experimental profiles remain open.
* [Constant evaluation queries](constexpr-runs.tsv) use the selector,
  GCC 16.2.0 and Clang 23.1.4. Only Clang exposes this operator in
  the test modes. It answers yes 908 times in hosted C17, 909 in GNU17,
  978 in C23 and 979 in GNU23. Freestanding C23 and GNU23 each have 892.
  The C2y counts are 992 and 993 hosted. A positive response need not
  imply a C integer constant expression for every argument.

## Public header candidates

[Clang O0](api-clang-O0.tsv) · [Clang O2](api-clang-O2.tsv)
· [GCC O0](api-gcc-O0.tsv) · [GCC O2](api-gcc-O2.tsv)

Each view covers the same 7,897 exact names, including helpers that need
a public-API decision. F is a function, M an active function-like macro,
FM both, and a dash indicates absence. In each profile, `function`,
`target` and `macro` are one-based lines in the header records
`{O0,O2}/{gcc,clang}-{fns,targets,macros}.tsv` respectively.
Use the last matching macro when a header redefines it.
Direct mentions link a header spelling to builtin candidates. There are
28,368 occurrences across these views reaching 4,185 distinct candidates.
A wrapper can also delegate or use ordinary operators. Inspect its type,
argument evaluation and target constraints even if it has no direct mention.

## Reproduce

Use the [pinned sources and build instructions](https://github.com/buster14a/buster-performance/tree/df5c8fbe9f/docs/measurements/c-compat-6739-2026-12-29)
and a fresh directory. Set `PERF` to the original measurement directory,
`GCCDIR` to the GCC 16.2.0 source subdirectory named gcc and `WORK`
to writable scratch space. Put Clang 23.1.4 first in PATH, set `ORACLE`
to GCC 16.2.0, and build the original opt2 adapter under `BASE`.
Set `SELECTOR` and `MAIN` to the binary directories of
[5dbde77e6](https://github.com/buster14a/buster/commit/5dbde77e685e18795abbf30436972ae6007c7830)
and [a971d14ad](https://github.com/buster14a/buster/commit/a971d14adec5365b542b705a0b7edf84895f039e).
The lookup verifies the sentinel bytes, length and range of each successful
object. A failure is preserved in the per-run file. Diagnostic text can
vary by installation path.

```bash
set -euo pipefail
export LC_ALL=C
mkdir -p "$WORK"/{queries-5dbd,queries-a971,cequery}
cd "$WORK"
clang -std=c17 -O2 -Wall -Wextra -Werror "$PERF/inventory/query.c" -o emit
for variant in queries-5dbd queries-a971 cequery;do
(
    cd "$variant"
    NEW="$SELECTOR"
    if test "$variant" = queries-a971; then NEW="$MAIN"; fi
    tail -n +2 "$PERF/inventory/query-gcc-iso.tsv" | cut -f1 > names
    ../emit <names > queries.c
    tools=("$NEW/buster-cc" "$BASE/opt2")
    if test "$variant" = cequery; then
        {
            printf '#ifndef __has_constexpr_builtin\n#error no_has_constexpr_builtin\n#else\n'
            ../emit < names | sed 's/__has_builtin(/__has_constexpr_builtin(/g'
            echo '#endif'
        } > queries.c
        tools=("$ORACLE" clang "${tools[@]}")
    fi
set -euo pipefail
export BUSTER_OPT="$NEW/buster-opt"
dest="$PWD"
count=$(wc -l <names)
printf 'driver\tcolumn\targuments\texit\tyes\tfirst_diagnostic\n' > "$dest/query-runs.tsv"
for tool in "${tools[@]}"; do
    tag=${tool##*/}
    if test "$tool" = "$ORACLE"; then tag=gcc; fi
    if test "$tool" = "$BASE/opt2"; then tag=buster-opt; fi
    for series in iso gnu experimental; do
        case "$series" in
            iso) modes='c90 iso9899:199409 c99 c11 c17 c23' ;;
            gnu) modes='gnu90 gnu99 gnu11 gnu17 gnu23' ;;
            experimental) modes='c2y gnu2y' ;;
        esac
        { echo name; cat names; } > ids
        cols=(ids)
        for mode in $modes; do
            for env in hosted freestanding; do
                col=$mode.$env
                cols+=("$col")
                echo "$col" > "$col"
                opts=("-std=$mode" "-f$env")
                if test "$series" = iso; then opts+=(-pedantic-errors); fi
                rc=0
                "$tool" "${opts[@]}" -c queries.c -o result.o 2>log || rc=$?
                yes=-
                if test "$rc" -eq 0; then
                    objcopy -O binary --only-section=.data result.o result.bin
                    od -An -v -tu1 result.bin | awk '{for(i=1;i<=NF;i++) print $i}' > answers
                    awk -v rows="$count" 'NR==1 {if($1!=97) exit 1;next} NR==rows+2 {if($1!=98) exit 1;next} $1!=0 && $1!=1 {exit 1} {print} END{if(NR!=rows+2) exit 1}' answers >> "$col"
                    yes=$(grep -c '^1$' "$col" || :)
                else
                    sed 's/.*/-/' names >> "$col"
                fi
                msg=$(head -1 log | tr '\t' ' ')
                printf '%s\t%s\t%s\t%s\t%s\t%s\n' "$tag" "$col" "${opts[*]}" "$rc" "$yes" "${msg:--}" >> "$dest/query-runs.tsv"
            done
        done
        paste "${cols[@]}" > "$dest/query-$tag-$series.tsv"
    done
done
cmp "$dest/query-buster-cc-iso.tsv" "$dest/query-buster-opt-iso.tsv"
cmp "$dest/query-buster-cc-gnu.tsv" "$dest/query-buster-opt-gnu.tsv"
cmp "$dest/query-buster-cc-experimental.tsv" "$dest/query-buster-opt-experimental.tsv"

)
done
```

With [types.c](types.c), [ledger.c](ledger.c) and sha256.txt in a fresh
output directory, run the join. The tool rejects unknown type selectors,
unmatched direct mentions, missing header forms, inconsistent widths and
out-of-order names. The published data reproduced byte for byte from the
same observations in a second output directory.

```bash
set -euo pipefail
export LC_ALL=C
OUT="$PWD"
clang -std=c17 -O2 -Wall -Wextra -Werror -pedantic-errors types.c -o types
clang -std=c17 -O2 -Wall -Wextra -Werror -pedantic-errors ledger.c -o ledger
(cd "$GCCDIR"; "$OUT"/types > "$OUT/types.tsv")
./ledger "$PERF/inventory" "$PERF/headers" "$WORK/queries-5dbd" "$WORK/queries-a971" "$WORK/cequery"
cp "$WORK/queries-5dbd/query-runs.tsv" selector-runs.tsv
cp "$WORK/queries-a971/query-runs.tsv" main-runs.tsv
cp "$WORK/cequery/query-runs.tsv" constexpr-runs.tsv
sha256sum -c sha256.txt
```
