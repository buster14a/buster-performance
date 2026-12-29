# Builtin declarations and feature queries at ddd68523f

**What this measures.** A translation request tests `__has_builtin` for 8,491
distinct identifiers. The set includes library aliases, targets gated behind
options, keywords, internal functions, other languages, documentation examples
and family names. It is intentionally wider than the set of callable C builtins.
An affirmative answer alone earns no credit for implementation. A zero for an
unavailable ISA or a name belonging to another language may be correct.

| Source of answers | ISO options and hostedness | GNU options and hostedness | Experimental only |
| --- | --- | --- | --- |
| GCC 16.2.0 | [ISO](query-gcc-iso.tsv) | [GNU](query-gcc-gnu.tsv) | [C2y](query-gcc-experimental.tsv) |
| Clang 23.1.4 | [ISO](query-clang-iso.tsv) | [GNU](query-clang-gnu.tsv) | [C2y](query-clang-experimental.tsv) |
| buster-cc | [ISO](query-buster-cc-iso.tsv) | [GNU](query-buster-cc-gnu.tsv) | [C2y](query-buster-cc-experimental.tsv) |
| buster-opt -O2 | [ISO](query-buster-opt-iso.tsv) | [GNU](query-buster-opt-gnu.tsv) | [C2y](query-buster-opt-experimental.tsv) |

Each cell is one preprocessor answer. `1` means true, `0` means false, and
`-` means no answer because translation failed. See [all 104 invocations](query-runs.tsv)
for arguments, exit status, totals and the first diagnostic. A requested strict
mode is not proof of enforcement. In particular Buster ignored
`-pedantic-errors` at this pin. Both Buster drivers agreed in every cell.
They rejected 14 of 26 profiles apiece, including both C2y selections.

## Where the compilers differ

Hosted GNU17, default Linux x86-64 target, no header or explicit ISA flags.
GCC answered yes to 2,896 probes, Clang to 1,518 and each Buster to 236.

| GCC | Clang | Both Buster drivers | Identifiers |
| --- | --- | --- | ---: |
| yes | yes | yes | 233 |
| yes | yes | no | 912 |
| yes | no | yes | 3 |
| yes | no | no | 1,748 |
| no | yes | no | 373 |
| no | no | no | 5,222 |

The three GCC and Buster positives are `__builtin_exit`, `__builtin_putchar`
and `__builtin_puts`. Among the 912 shared reference positives,
`__builtin_clrsb` also fails a direct runtime-operand translation with both
Buster drivers. The following three functions were translated separately,
each with `-std=gnu17 -c`. Both Buster drivers diagnosed an unknown builtin
on all three. GCC alone compiled the second, Clang alone the third, and both
compiled the first. No refused program was executed.

```c
int f(int x) { return __builtin_clrsb(x); }
unsigned __int128 f(unsigned __int128 x) { return __builtin_bswap128(x); }
unsigned f(unsigned x) { return __builtin_bitreverse32(x); }
```

Freestanding GNU17 reduces the positive count to 1,901 in GCC and 1,142 in
Clang. Both Buster drivers still give 236. Check library recognition,
declaration visibility, constant evaluation, emitted calls, actual
instructions, execution and ISA-specific options separately.

## Declaration index and open work

* [GCC generic](gcc-generic.tsv) has 3,302 entries, including conditional
  library aliases. Look up `BT_FN` signatures in
  [builtin-types.def](https://github.com/gcc-mirror/gcc/blob/78d4ac73dd/gcc/builtin-types.def).
  Generic argument forms require separate checking at the call site.
  Predicate labels identify target, option and library dependencies. Follow
  the source line for exact conditions. Five null sentinels and two emulated
  TLS hooks with no literal name have no query.
* [GCC x86](gcc-x86.tsv) has 3,497 named rows. The last column preserves a
  trailing space in each of five upstream string literals. Queries take only
  identifiers. Resolve type selectors against
  [i386-builtins.cc](https://github.com/gcc-mirror/gcc/blob/78d4ac73dd/gcc/config/i386/i386-builtins.cc).
  Both ISA masks and the machine pattern belong to GCC's implementation.
  [Explicit entries](gcc-explicit.tsv) supplement the tables with 199 source
  locations in C-family keywords and x86 registrations. Their signatures
  and guards still need reconciliation.
* Clang has [1,694 common](clang-Builtins.tsv), [1,916 x86](clang-BuiltinsX86.tsv)
  and [165 x86-64](clang-BuiltinsX86_64.tsv) entries. These expand template
  affixes, type substitutions, required name prefixes and library aliases
  from [the release records](https://github.com/llvm/llvm-project/tree/7a941dfb28/clang/include/clang/Basic).
  The language, namespace, header, attributes and undef fields describe
  the originating record. The alias column distinguishes a generated
  builtin-prefixed name. An empty feature field does not confer availability.
  Use the type checker for `CustomTypeChecking` and immediate constraints.
* [Reference mentions](mentions.tsv) link to lexical matches in GCC's generic
  and x86 builtin chapters and in Clang's language extensions. They include
  examples, family stems and repeated occurrences. Separate those from
  definitions before counting. Header macros, compiler runtime functions,
  undocumented registrations and complete per-ISA answers need their own
  inventories. C2y records stay distinct even where earlier extension modes
  recognize the same name.

## Reproduce

Use the [baseline build](../README.md) with `BASE=$OUT`. In Bash set `PERF`
to this record's absolute parent directory (the directory with `sources.sha256`),
`GCCDIR` to the unmodified GCC 16.2.0 tree's `gcc` directory,
`CLANGDIR` to the 23.1.4 tree's `clang` directory and `WORK` to a new
temporary directory. The [release hashes](../sources.sha256) pin the inputs.
Use a scratch copy of the record since these commands regenerate its tables.
The index uses LLVM 22.1.8's generic TableGen JSON dumper on the 23.1.4
definitions. The query compiler is Clang 23.1.4 itself.

| Executable | SHA-256 |
| --- | --- |
| `ORACLE` (Debian x86_64-linux-gnu-gcc-16, 16.2.0-9) | `42dfbd8ef544319e3248378fc0041242caf9b9fabdbf7a4bf128d9e6d7525d01` |
| `clang` | `c336d48383874cffaab0dc4c5c359456d871f21380b746520dde5c7f4c125a67` |
| `TBLGEN` (Debian llvm-tblgen 22.1.8) | `8c5c92fa230a853e35450b5e0c1e57deec8fa332b30b08929c19b9dc3198b347` |

The [generator](query.c) emits one conditional initializer per name. The
decoder checks the array length, sentinel values and every answer byte before
associating it with a name. The test reads the object data without linking
or running an instruction under test.

```sh
set -euo pipefail
export LC_ALL=C
cd "$PERF/inventory"
clang -std=c17 -O2 -Wall -Wextra -Werror -I"$GCCDIR" gcc-index.c -o "$WORK/gcc-index"
"$WORK/gcc-index" generic >gcc-generic.tsv 2>"$WORK/no-literal"
"$WORK/gcc-index" x86 >gcc-x86.tsv
for table in Builtins BuiltinsX86 BuiltinsX86_64; do
    (cd "$CLANGDIR" && "$TBLGEN" -dump-json -Iinclude "include/clang/Basic/$table.td" -o "$WORK/$table.json")
    { printf 'name\tsource\tprototype\tisa\tlanguages\theader\tnamespace\talias\tattributes\tkind\trequires_undef\tdocumentation\n'
      jq -r '. as $all
| .["!instanceof"].Builtin[] as $id
| .[$id] as $b
| (if (($b.Affixes|length) > 0) then range(0; $b.Affixes|length) else 0 end) as $j
| ($b.Affixes[$j] // "") as $affix
| ($b.Substitutions[$j] // "T") as $sub
| $b.Spellings[] as $s
| (if $b.AsPrefix == 1 then $affix + $s else $s + $affix end) as $full
| (if $b.RequiredNamePrefix then $all[$b.RequiredNamePrefix.def].Spelling else "" end) as $prefix
| (if ($b.AddBuiltinPrefixedAlias == 1 and ($b["!superclasses"]|index("TargetLibBuiltin")|not)) then (0,1) else 0 end) as $alias
| [($prefix + (if $alias == 1 then "__builtin_" else "" end) + $full),
    ($b["!locs"] | join(",")),($b.Prototype | gsub("\\bT\\b";$sub)),($b.Features // "-"),
    ($b.Languages // "-"),($b.Header // "-"),($b.Namespace // "-"),$alias,
    (if $alias != 1 and $b.OnlyBuiltinPrefixedAliasIsConstexpr==1 then ($b.Attributes | map(if (.def|startswith("anonymous_")) then ($all[.def] | .["!superclasses"][-1] + "(" + ((.Indices // [.Index])|map(tostring)|join("/")) + ")") else .def end) - ["Constexpr"]) else ($b.Attributes | map(if (.def|startswith("anonymous_")) then ($all[.def] | .["!superclasses"][-1] + "(" + ((.Indices // [.Index])|map(tostring)|join("/")) + ")") else .def end)) end | if length==0 then "-" else join(",") end),
    ($b["!superclasses"]|map(select(endswith("Builtin")))|join(",")), ($b.RequiresUndef // "-"),
    ($b.Documentation|map(.def)|join(",")|if length==0 then "-" else . end)]
| @tsv' "$WORK/$table.json"
    } > "clang-$table.tsv"
done
cd "$PERF/inventory"; {
  printf 'name\tsource\tclass\n'
  (cd "$GCCDIR"
   grep -nE '^[[:space:]]*\{ "__builtin_[[:alnum:]_]+",' c-family/c-common.cc |
     grep -v 'D_CXXONLY' | awk -F '"' '{sub(/:.*/,"",$1);print $2"\tc-family/c-common.cc:"$1"\tC-keyword"}'
   grep -nE '"__builtin_[[:alnum:]_]+"' config/i386/i386-builtins.cc |
     awk -F '"' '{sub(/:.*/,"",$1);print $2"\tconfig/i386/i386-builtins.cc:"$1"\tx86-registration"}'
  )
} > gcc-explicit.tsv
{
  printf 'name\tsource\n'
  (cd "$GCCDIR/doc"
   grep -noE '__(builtin|sync|atomic)_[[:alnum:]_]+' extend.texi |
     awk -F: '($1>=14912 && $1<18549 && ($1<17720 || $1>=17764)) || ($1>=29059 && $1<30887) {print $2"\textend.texi:"$1}'
  )
  (cd "$CLANGDIR/docs"
   grep -noE '__(builtin|sync|atomic|c11_atomic)_[[:alnum:]_]+' LanguageExtensions.md |
     awk -F: '{print $2"\tLanguageExtensions.md:"$1}'
  )
} > mentions.tsv
for file in gcc-*.tsv clang-*.tsv mentions.tsv; do tail -n +2 "$file" | cut -f1; done | sed -E 's/ +$//' | sort -u > "$WORK/names"
clang -std=c17 -O2 -Wall -Wextra -Werror query.c -o "$WORK/query"
cd "$WORK"
./query <names > queries.c
export BUSTER_OPT="$BASE/buster-opt"
cd "$WORK"
set -euo pipefail
export BUSTER_OPT="$BASE/buster-opt"
dest="$PERF/inventory"
count=$(wc -l <names)
printf 'driver\tcolumn\targuments\texit\tyes\tfirst_diagnostic\n' > "$dest/query-runs.tsv"
for tool in clang "$ORACLE" "$BASE/buster-cc" "$BASE/opt2"; do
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
```
