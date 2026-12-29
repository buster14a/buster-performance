# Compiler runtime symbols on Linux x86-64

[2,205-name matrix](runtime.tsv) · [GCC documented forms](runtime-docs.tsv) ·
[Exception and data names](extra.tsv) · [Clang declarations](clang-declarations.tsv) ·
[Archive and header hashes](archives.tsv) · [Build pins](../README.md)

The matrix joins the manual, installed archives and undefined symbol
references from 26 C expressions. The five right columns list expression
numbers, with a dash for no observed reference. A dash in an archive
column means this scan did not find a global definition there. The letters
in those columns are the symbol classifications reported by GNU nm.
This index intentionally retains foreign targets, unused functions, data,
aliases and archive bookkeeping symbols. None of the counts measures
Buster implementations.

## Source boundaries

GCC 16.2.0 `gcc/doc/libgcc.texi` has 1,651 runtime function entries.
There are 60 integer, 124 floating, 186 decimal floating, 1,279 fixed
point and two miscellaneous entries. Of these names, 91 occur in both
the scanned libgcc and compiler-rt builtins archives, 107 only in
libgcc, 65 only in compiler-rt and 1,388 in neither. The same manual
lists 28 exception functions without signatures and three split-stack
variables. Of those 28, 23 occur in the separate GCC exception archive.
The remaining five are SjLj names. All three data names occur in libgcc.

| Source | Evidence |
| --- | --- |
| [GCC libgcc.a](runtime-gcc.tsv) | 699 global definitions with archive member |
| [GCC libgcc_eh.a](runtime-eh.tsv) | 36 global definitions |
| [LLVM libclang_rt.builtins.a](runtime-clang.tsv) | 195 global definitions |
| [Clang unwind.h](unwind-clang.tsv) | 37 matching function or type declarations |
| [GCC unwind.h](unwind-gcc.tsv) | 34 matching function or type declarations |

The manual describes machine modes using illustrative C types. Use the
machine ABI when evaluating actual calls. For example, the TI arithmetic
functions correspond to 128-bit integers here, even where the manual
renders `long long`. TF is binary128 and XF is the extended x87 format.
A manual form alone is unsuitable as an external prototype.

The [declaration scan](scans.tsv) covers 166 compiler-rt C sources and
three x86-64 assembly sources in the pinned release. With the build's
half-precision flag, Clang's AST gives 190 function definitions or aliases
and two data definitions. The three assembly signatures are marked
`AssemblyComment` and come from the named source lines. The type column
retains source typedefs. Parameters include the desugared types where
Clang supplied them. The generic `src_t` and `dst_t` in the converters
depend on the per-file precision defines. Separate [GCC](unwind-gcc.tsv)
and [Clang](unwind-clang.tsv) header scans use the same Clang AST reader.
Check the originals when comparing attributes, guards and inline functions.

## C expression evidence

[26 cases](expressions/expressions.c) · [130 object and link rows](expressions/results.tsv)

Each case was compiled in GNU17. Two links place the selected archive
before `-lm` and Clang's default libraries. The table records the
undefined symbols in each input object. It does not attribute every
linked symbol to a specific archive. Both ordinary Buster drivers
referenced the same 24 distinct runtime symbols. GCC and Clang each
referenced 25. For example, Buster emits extra conversions in binary128
comparisons with integer constants. A successful value check alone
does not establish optimal code generation or folding.

| Cases | Operations | GCC and Clang | buster-cc and buster-opt | Strict optimization |
| --- | --- | ---: | ---: | ---: |
| 1–8 | signed and unsigned 128-bit division, remainder and double conversion | 8 | 8 | 8 |
| 9–16 | binary128 arithmetic and conversions | 8 | 8 | 0 |
| 17–22 | three complex precisions, multiplication and division | 6 | 6 | 0 |
| 23–26 | binary16 conversions | 4 | 0 | 0 |

Counts are per configuration. All 104 successful translations returned
zero at both links. Cases 9–22 use fallback in the ordinary optimizer
and fail in strict mode. The scalar `_Float16` gap is
[#6814](https://github.com/buster14a/buster/issues/6814). In an initial
link without `-lm`, compiler-rt's `__divxc3` lacked `fmaxl` and `logbl`
for all four configurations that emitted case 22. Adding the math library
resolved these two references.

Next steps include per-mode type and return registers, boundary and
rounding controls, explicit helper call selection at each ISA level,
separate constant-expression checks, libatomic and the remaining
non-builtin runtime archives. No exception was raised by the header scans.

## Reproduction

Use a fresh directory, the [pinned GCC and Clang installations](../README.md)
and GNU nm. Set `GCCDIR` to the GCC source tree's gcc directory and `RT` to
`compiler-rt/lib/builtins` in LLVM 23.1.4. Copy [decls.jq](decls.jq) into
this directory and the C test into a new expressions directory. Use
`BASE` for the two baseline Buster drivers and `ORACLE` for the pinned
GCC executable.

```bash
set -euo pipefail
export LC_ALL=C
libgcc=$(realpath "$("$ORACLE" -print-libgcc-file-name)")
rt=$(realpath "$(clang --rtlib=compiler-rt -print-libgcc-file-name)")
{
    printf 'library\tdigest\n'
    printf 'libgcc.a\t%s\n' "$(sha256sum < "$libgcc" | cut -d' ' -f1)"
    printf 'libclang_rt.builtins.a\t%s\n' "$(sha256sum < "$rt" | cut -d' ' -f1)"
} > archives.tsv
for v in gcc clang; do
    a=$libgcc
    if test "$v" = clang; then a=$rt; fi
    {
        printf 'name\tbinding\tmember\n'
        nm -g --defined-only --format=posix "$a" |
            awk '/\]:$/{sub(/^.*\[/,"");sub(/\]:$/,"");member=$0;next}
                 NF >= 2 {print $1"\t"$2"\t"member}' | sort
    } > "runtime-$v.tsv"
done
awk -F'\t' '
    BEGIN{OFS="\t"; print "name","source","group","documented_form","libgcc","compiler_rt"}
    FILENAME=="runtime-gcc.tsv" {if(FNR>1)a[$1]=$2;next}
    FILENAME=="runtime-clang.tsv" {if(FNR>1)b[$1]=$2;next}
    /^@section / {section=substr($0,10)}
    /^@deftypefnx? / {
        n=FNR
        while ($0~/@$/) {sub(/@$/,""); getline extra; $0=$0 extra}
        sub(/^@deftypefnx? [{]Runtime Function[}] /,"")
        gsub(/@var|@code|[{}]/,"")
        if (!match($0, /__[A-Za-z0-9_]+[ ]*[(]/)) {print n":"$0 > "/dev/stderr";next}
        name=substr($0,RSTART,RLENGTH)
        sub(/ *[(]$/,"",name)
        print name,"libgcc.texi:"n,section,$0,(name in a?a[name]:"-"),(name in b?b[name]:"-")
    }
' runtime-gcc.tsv runtime-clang.tsv "$GCCDIR/doc/libgcc.texi" > runtime-docs.tsv
set -euo pipefail
export LC_ALL=C
eh=$(realpath "$("$ORACLE" -print-file-name=libgcc_eh.a)")
printf 'libgcc_eh.a\t%s\n' "$(sha256sum < "$eh" | cut -d' ' -f1)" >> archives.tsv
{
    printf 'name\tbinding\tmember\n'
    nm -g --defined-only --format=posix "$eh" |
        awk '/\]:$/{sub(/^.*\[/,"");sub(/\]:$/,"");member=$0;next}
             NF >= 2 {print $1"\t"$2"\t"member}' | sort
} > runtime-eh.tsv
awk -F'\t' '
    BEGIN{OFS="\t"; print "name","source","kind","libgcc","libgcc_eh","compiler_rt"}
    FILENAME=="runtime-gcc.tsv" {if(FNR>1)a[$1]=$2;next}
    FILENAME=="runtime-eh.tsv" {if(FNR>1)b[$1]=$2;next}
    FILENAME=="runtime-clang.tsv" {if(FNR>1)c[$1]=$2;next}
    /^@section /{eh=($0~/Language-independent routines for exception handling/)}
    (eh && /^  _[A-Za-z0-9_]+$/) || /^@defvarx? __/{
        name=$0
        sub(/^  |^@defvarx? /,"",name)
        print name,"libgcc.texi:"FNR,(eh?"exception":"data"),(name in a?a[name]:"-"),(name in b?b[name]:"-"),(name in c?c[name]:"-")
    }
' runtime-gcc.tsv runtime-eh.tsv runtime-clang.tsv "$GCCDIR/doc/libgcc.texi" > extra.tsv
printf '#include <unwind.h>\n' > unwind.c
for v in clang gcc; do
    if [[ "$v" == clang ]]; then
        inc="$(clang -print-resource-dir)/include"
    else
        inc="$("$ORACLE" -print-file-name=include)"
    fi
    printf '%s/include/unwind.h\t%s\n' "$v" "$(sha256sum < "$inc/unwind.h" | cut -d' ' -f1)" >> archives.tsv
    clang -I"$inc" -std=gnu17 -fsyntax-only -Xclang -ast-dump=json unwind.c > ast.json
    {
        printf 'name\tline\tkind\ttype\tparameters\n'
        jq -r '.inner[] | select(.kind=="FunctionDecl" or .kind=="TypedefDecl") |
            select(.name != null and (.name|test("^(_Unwind_|__register_frame|__deregister_frame)"))) |
            [.name, (.loc.line // .loc.expansionLoc.line // "-"), .kind, (.type.qualType // "-"),
             ([.inner[]? | select(.kind=="ParmVarDecl") | (.type.desugaredQualType // .type.qualType // "-")] | join(","))] |
            map(if .=="" then "-" else . end) | @tsv' ast.json | sort
    } > unwind-$v.tsv
done
set -euo pipefail
export LC_ALL=C
H=$PWD
cd "$RT"
awk -F'\t' 'NR>1{sub(/\.o$/,"",$3);print $3}' "$H/runtime-clang.tsv" | sort -u > "$H/members"
: > "$H/decls"
printf 'file\texit\tfirst_message\n' > "$H/scans.tsv"
while read -r m; do
    case "$m" in
        x86.c) m=cpu_model/x86.c ;;
        floatdidf.c|floatdisf.c|floatdixf.c|*.S) m=x86_64/$m ;;
    esac
    test -f "$m"
    if [[ "$m" == *.S ]]; then
        printf '%s\t-\tassembly\n' "$m" >> "$H/scans.tsv"
        awk -v file="$m" 'BEGIN{OFS="\t"}
            /^\/\/ (xf_float|double|float) __floatundi..\(du_int a\);/ {
                split($3,f,"(")
                print f[1],file,NR,"AssemblyComment",$2 " (du_int)","-","a:du_int"
            }' "$m" >> "$H/decls"
        continue
    fi
    rc=0
    clang -I. -DCOMPILER_RT_HAS_FLOAT16 -std=gnu17 -fsyntax-only -Xclang -ast-dump=json "$m" > "$H/ast.json" 2> "$H/rt.log" || rc=$?
    msg=$(head -1 "$H/rt.log" | tr '\t' ' ')
    printf '%s\t%d\t%s\n' "$m" "$rc" "${msg:--}" >> "$H/scans.tsv"
    if [[ "$rc" == 0 ]]; then
        jq -r --arg src "$m" -f "$H/decls.jq" "$H/ast.json" >> "$H/decls"
    fi
done < "$H/members"
cd "$H"
awk -F'\t' '
    BEGIN{OFS="\t";print "name","member","source","line","kind","type","desugared","parameters"}
    NR==FNR{key=$2;sub(/^.*\//,"",key);a[$1,key".o"]=substr($0,length($1)+2);next}
    FNR>1{key=$1 SUBSEP $3; print $1,$3,(key in a?a[key]:"-\t-\t-\t-\t-\t-")}
' decls runtime-clang.tsv > clang-declarations.tsv
wc -l clang-declarations.tsv scans.tsv
awk -F'\t' 'NR>1&&$2!="0"{print}' scans.tsv|head -14
awk -F'\t' 'NR>1&&$3=="-"{print $1}' clang-declarations.tsv|paste -sd' ' -
```

```bash
cd expressions
set -euo pipefail
export LC_ALL=C
libgcc=$(realpath "$("$ORACLE" -print-libgcc-file-name)")
rt=$(realpath "$(clang --rtlib=compiler-rt -print-libgcc-file-name)")
printf 'case\tdriver\tcompile\tundefined\tlibgcc_link\tlibgcc_run\tcompiler_rt_link\tcompiler_rt_run\tdetails\n' > results.tsv
for k in {1..26}; do
    for tag in gcc clang cc opt strict; do
        case "$tag" in
            gcc) args=("$ORACLE" -O2) ;;
            clang) args=(clang -O2) ;;
            cc) args=("$BASE/buster-cc") ;;
            opt) args=("$BASE/buster-opt" -O2 --opt-list --opt-verify) ;;
            strict) args=("$BASE/buster-opt" -O2 --opt-strict --opt-list --opt-verify) ;;
        esac
        obj=$k.$tag.o
        rc=0
        "${args[@]}" -std=gnu17 -DBUSTER_CASE="$k" -c expressions.c -o "$obj" > "$obj.log" 2>&1 || rc=$?
        sym=-
        if test "$rc" = 0; then
            test -s "$obj"
            sym=$(nm -u --format=posix "$obj" | awk '{print $1}' | sort | paste -sd, -)
        else
            test ! -f "$obj"
        fi
        printf '%d\t%s\t%d\t%s' "$k" "$tag" "$rc" "${sym:--}" >> results.tsv
        for archive in "$libgcc" "$rt"; do
            link=-
            run=-
            if test "$rc" = 0; then
                link=0
                clang -no-pie "$obj" "$archive" -lm -o sample 2>> "$obj.log" || link=$?
                if test "$link" = 0; then
                    run=0
                    timeout 5 ./sample || run=$?
                fi
            fi
            printf '\t%s\t%s' "$link" "$run" >> results.tsv
        done
        msg=$(tr '\t' ' ' < "$obj.log" | paste -sd'|' -)
        printf '\t%s\n' "${msg:--}" >> results.tsv
    done
done
cd ..
set -euo pipefail
export LC_ALL=C
awk -F'\t' '
    BEGIN{OFS="\t"}
    FNR==1 {next}
    FILENAME=="runtime-docs.tsv" {docs[$1]=$2; group[$1]=$3}
    FILENAME=="extra.tsv" {docs[$1]=$2; group[$1]=$3}
    FILENAME=="runtime-clang.tsv"{rt[$1]=$2}
    FILENAME=="runtime-gcc.tsv"{gcc[$1]=$2}
    FILENAME=="runtime-eh.tsv"{eh[$1]=$2}
    FILENAME=="expressions/results.tsv"{
        n=split($4,f,",")
        for(i=1;i<=n;i++) if(f[i]!="-"){
            name=f[i]
            rows[name]=1
            cases[name,$2]=cases[name,$2] (cases[name,$2]?",":"") $1
        }
        next
    }
    {rows[$1]=1}
    function def(v){return v?v:"-"}
    END{
        for(s in rows) print s,def(docs[s]),def(group[s]),def(gcc[s]),def(eh[s]),def(rt[s]),
            def(cases[s,"gcc"]),def(cases[s,"clang"]),def(cases[s,"cc"]),def(cases[s,"opt"]),def(cases[s,"strict"])
    }
' runtime-docs.tsv extra.tsv runtime-gcc.tsv runtime-eh.tsv runtime-clang.tsv expressions/results.tsv |
    sort > joined
printf 'name\tmanual\tgroup\tlibgcc\tlibgcc_eh\tcompiler_rt\tgcc_refs\tclang_refs\tcc_refs\topt_refs\tstrict_refs\n' > runtime.tsv
cat joined >> runtime.tsv
```
