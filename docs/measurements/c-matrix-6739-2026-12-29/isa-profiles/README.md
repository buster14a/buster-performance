# Builtin queries and target macros by x86-64 architecture

[Target counts](counts.tsv) · [Per-builtin answers](builtin-comparison.tsv)
· [Feature macros](features-comparison.tsv) · [Experimental C2y](experimental-counts.tsv)
· [Comparison tool](isa.c)

At [selector 1b5372a66](https://github.com/buster14a/buster/commit/1b5372a663fd8636684854e9ed2fec25730ca04a),
each driver accepted all 110 through-C23 configurations. The word
"accepted" here concerns the query translation unit. The source asks
`__has_builtin` for the [8,491 candidates](../index/names.tsv) and
checks the presence of [72 macros](features.txt). It calls no intrinsic.
Those names include compiler helpers, other-language controls and
unresolved candidates. A positive answer does not validate the signature,
constant evaluator, generated instructions or runtime semantics.

## Observations

In the two tables below, agreement means positive answers from both GCC
16.2.0 and Clang 23.1.4. The last column counts names for which both
references answer yes and both Buster drivers answer no. The optimizer uses the specified target.
The baseline driver accepts the option, targets baseline x86-64 and
[documents that behavior](https://github.com/buster14a/buster/blob/1b5372a66/docs/commands/wavefront-codegen.md#instructions-outside-baseline-x86-64-5981).
For that driver the higher rows compare the same command line across
tools, even though their effective targets differ.

| Hosted C23 | GCC | Clang | cc | opt | Reference agreement | Both drivers negative |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| x86-64 | 2268 | 1562 | 236 | 236 | 1126 | 893 |
| x86-64-v2 | 2375 | 1626 | 236 | 236 | 1190 | 957 |
| x86-64-v3 | 2743 | 1820 | 236 | 236 | 1366 | 1133 |
| x86-64-v4 | 4259 | 2617 | 236 | 236 | 1956 | 1723 |
| znver5 | 4556 | 2798 | 236 | 236 | 2040 | 1807 |

| Hosted GNU17 | GCC | Clang | cc | opt | Reference agreement | Both drivers negative |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| x86-64 | 2896 | 1518 | 236 | 236 | 1145 | 912 |
| x86-64-v2 | 3003 | 1582 | 236 | 236 | 1209 | 976 |
| x86-64-v3 | 3371 | 1776 | 236 | 236 | 1385 | 1152 |
| x86-64-v4 | 4887 | 2573 | 236 | 236 | 1975 | 1742 |
| znver5 | 5184 | 2754 | 236 | 236 | 2059 | 1826 |

Across the paired profiles through C23, GCC changes a builtin answer
with the target for 2,288 names. Clang does so for 1,236. Their overlap
is 891, with 2,633 distinct names in all. GCC's set includes
`__builtin_clzs` and `__builtin_ctzs`. The two Buster drivers give the
same builtin answers throughout and show no target-driven changes. Both
drivers advertise `__builtin_exit`, `__builtin_putchar` and
`__builtin_puts` in hosted C23 like GCC. Clang answers false.

Macro presence varies with the target for 61 of the 72 names on GCC,
63 on Clang and 61 on the Buster optimizer. The baseline driver keeps
the same answers. For hosted C23, `__k8__` is present on the first
four targets in GCC and only the first in Clang and buster-opt.
Clang alone defines `__tune_k8__` at baseline. Both references define
`__GCC_HAVE_SYNC_COMPARE_AND_SWAP_16` on v2, v3, v4 and znver5. Both
Buster drivers omit it in these tests. Coordinate the latter with
[#6797](https://github.com/buster14a/buster/pull/6797) and verify the
implementation before changing a macro. The list selects double-underscore
macro names whose presence varies in a reference, plus eight explicit
baseline or ABI names. It does not enumerate every target predefine.

## How to read an answer

The comparison tables show whether a name varies with architecture in
any single language and environment combination. The five characters
for each hosted comparison are x86-64, x86-64-v2, x86-64-v3, x86-64-v4
and znver5, in that order. 1 means yes, 0 means no and a dash means
there is no observation. Follow the spelling to
[common signatures](../index/common.tsv) or
[x86 masks, features and patterns](../index/x86.tsv) for static evidence.
A feature list on a declaration and a positive query can differ.

* [GCC options and outcomes](gcc/runs.tsv), [ISO](gcc/builtin-iso.tsv), [GNU](gcc/builtin-gnu.tsv)
* [Clang options and outcomes](clang/runs.tsv), [ISO](clang/builtin-iso.tsv), [GNU](clang/builtin-gnu.tsv)
* [buster-cc options and outcomes](cc/runs.tsv), [ISO](cc/builtin-iso.tsv), [GNU](cc/builtin-gnu.tsv)
* [buster-opt options and outcomes](opt/runs.tsv), [ISO](opt/builtin-iso.tsv), [GNU](opt/builtin-gnu.tsv)

For every target column in those four directories, the individual
bits are hosted then freestanding, first C90, the 1995 amendment,
C99, C11, C17 and C23 in the ISO file, and GNU90, GNU99, GNU11, GNU17
and GNU23 in the GNU file. Each ISO mode uses pedantic errors.
The matching `features-*.tsv` tables use the same order. No native
target is selected, so the profile definitions are independent of
the build machine. The counts table records the number of positive
answers, cases with one positive reference, the three ways Buster
answers can split on shared positives, Buster positives absent from
both references and differences between the two Buster drivers.

The separate [C2y query table](experimental-builtin-comparison.tsv)
and [macro table](experimental-features-comparison.tsv) cover C2y
and GNU2y only. The reference compilers supplied 40 translations.
Both Buster drivers rejected these mode options in all 40 attempts.
These rows have no Buster answers. Altogether 480 successful compiles
produced 4,110,240 observations. Only the data initializer was inspected.
No generated code was executed.

## Reproduction

Use the [pinned releases](../README.md) and a fresh scratch WORK.
Set PERF to the [first record](https://github.com/buster14a/buster-performance/tree/8d716b1923/docs/measurements/c-compat-6739-2026-12-29),
MATRIX to the parent of this directory and NEW to the directory holding
[the two drivers](drivers.sha256). ORACLE selects the pinned GCC.
Run in Bash with GNU binutils. The [input hashes](inputs.sha256)
include the shared query generator. The reference compilers produced
byte-identical comparison tables. All the baseline builtin masks,
including unavailable modes, match the earlier per-profile records.

```bash
set -euo pipefail
export LC_ALL=C
mkdir -p "$WORK/isa"
cd "$WORK/isa"
for tag in gcc clang;do
    tool=clang
    if test "$tag" = gcc;then tool="$ORACLE";fi
    for arch in x86-64 x86-64-v2 x86-64-v3 x86-64-v4 znver5;do
        "$tool" -std=gnu17 -O2 "-march=$arch" -dM -E -x c /dev/null > "$tag.$arch.macros"
        awk '$1=="#define" && $2~/^__[[:alnum:]_]+__$/ {print $2}' "$tag.$arch.macros" |sort -u > "$tag.$arch.names"
    done
    cat "$tag".*.names|sort|uniq -c |awk '$1<5 {print $2}' > "$tag.variants"
done
printf '%s\n' __MMX__ __SSE__ __SSE2__ __SSE_MATH__ __SSE2_MATH__ __x86_64__ __LP64__ __GCC_HAVE_SYNC_COMPARE_AND_SWAP_16 |cat - gcc.variants clang.variants |sort -u > features.txt
awk -F '\t' 'NR>1{print $1}' "$MATRIX/index/names.tsv" > names.txt
test "$(wc -l < names.txt)" = 8491
sort -cu names.txt
clang -std=c17 -O2 -Wall -Wextra -Werror -pedantic-errors "$PERF/inventory/query.c" -o query
./query < names.txt > builtin.c
awk 'BEGIN{print "unsigned char isa_features[] = {\n    97,"}
     $1!~/^__[a-zA-Z0-9_]+$/{exit 1}
     {printf "#ifdef %s\n    1,\n#else\n    0,\n#endif\n",$1}
     END{print "    98\n};"}' features.txt > features.c
sha256sum names.txt features.txt builtin.c features.c
wc -lc features.txt names.txt

cp "$MATRIX/isa-profiles/isa.c" .
TAGS="gcc clang cc opt"
set -euo pipefail
export LC_ALL=C
cd "$WORK/isa"
for tag in $TAGS;do
    case "$tag" in
        gcc) cmd=("$ORACLE" -O2) ;;
        clang) cmd=(clang -O2) ;;
        cc) cmd=("$NEW/buster-cc") ;;
        opt) cmd=("$NEW/buster-opt" -O2 --opt-list --opt-verify) ;;
        *) exit 1 ;;
    esac
    mkdir "$tag"
    (
        cd "$tag"
        head -n -2 ../builtin.c > combined.c
        tail -n +3 ../features.c >> combined.c
        cat ../names.txt ../features.txt > keys
        count=$(wc -l < keys)
        printf 'driver\tarch\tprofile\targuments\tcompile\tyes\tdefined\tfirst_message\n' > runs.tsv
        for series in iso gnu experimental;do
            case "$series" in
                iso) modes='c90 iso9899:199409 c99 c11 c17 c23' ;;
                gnu) modes='gnu90 gnu99 gnu11 gnu17 gnu23' ;;
                experimental) modes='c2y gnu2y' ;;
            esac
            cols=()
            for arch in x86-64 x86-64-v2 x86-64-v3 x86-64-v4 znver5;do
                parts=()
                for mode in $modes;do
                    for env in hosted freestanding;do
                        part="$mode.$env"
                        parts+=("$part")
                        flags=("-std=$mode" "-f$env" "-march=$arch")
                        if [[ $mode != gnu* ]];then flags+=(-pedantic-errors);fi
                        rc=0
                        "${cmd[@]}" "${flags[@]}" -c combined.c -o result.o >log 2>&1 || rc=$?
                        if test "$rc" = 0;then
                            objcopy -O binary --only-section=.data result.o result.bin
                            od -An -v -tu1 result.bin |awk '{for(i=1;i<=NF;i++)print $i}' > answers
                            awk -v rows="$count" 'NR==1{if ($1!=97)exit 1;next} NR==rows+2{if ($1!=98)exit 1;next}
                                $1!=0&&$1!=1{exit 1} {print} END{if (NR!=rows+2)exit 1}' answers > "$part"
                            read -r yes defined < <(awk 'NR<=8491{q+=$1;next}{d+=$1}END{print q+0,d+0}' "$part")
                        else
                            test "$rc" = 1
                            awk '{print "-"}' keys > "$part"
                            yes=-;defined=-
                        fi
                        first=$(head -1 log |tr '\t' ' '|sed 's/[[:blank:]]\+$//')
                        printf '%s\t%s\t%s\t%s\t%d\t%s\t%s\t%s\n' "$tag" "$arch" "$part" "${cmd[*]:1} ${flags[*]}" "$rc" "$yes" "$defined" "${first:--}" >> runs.tsv
                    done
                done
                paste -d '' "${parts[@]}" > "$arch"
                cols+=("$arch")
            done
            paste keys "${cols[@]}" > rows
            for kind in builtin features;do
                {
                    printf 'name\tx86-64\tx86-64-v2\tx86-64-v3\tx86-64-v4\tznver5\n'
                    if [[ $kind = builtin ]];then head -8491 rows;else tail -n +8492 rows;fi
                } > "$kind-$series.tsv"
            done
        done
        sha256sum combined.c
        wc -lc *.tsv|tail -1
        awk -F '\t' 'NR>1&&($3=="gnu17.hosted"||$3=="c23.hosted"){print $1,$2,$3,$5,$6,$7}' runs.tsv
    )
done
set -euo pipefail
export LC_ALL=C
cd "$WORK/isa"
flags=(-std=c17 -O2 -Wall -Wextra -Werror -pedantic-errors)
clang "${flags[@]}" isa.c -o compare
./compare
mkdir -p clang-out
cp *counts.tsv *comparison.tsv clang-out/
"$ORACLE" "${flags[@]}" isa.c -o compare-gcc
./compare-gcc
for f in *counts.tsv *comparison.tsv;do cmp "$f" "clang-out/$f";done
for t in gcc clang cc opt;do cmp gcc/combined.c "$t/combined.c";test "$(wc -l < "$t/runs.tsv")" = 131; done
awk -F '\t' '$1=="builtin"&&$3=="hosted"&&($2=="gnu17"||$2=="c23")' counts.tsv
wc -lc *comparison.tsv
set -euo pipefail
export LC_ALL=C
cd "$WORK/isa"
for series in iso gnu experimental; do
    for t in gcc clang; do
        awk -F '\t' 'NR>1{b="";for(i=2;i<=NF;i++)b=b$i;print $1,b}' "$PERF/inventory/query-$t-$series.tsv" > baseline
        awk -F '\t' 'NR>1{print $1,$2}' "$t/builtin-$series.tsv" > measured
        cmp baseline measured
    done
    for t in cc opt; do
        col=2
        if test "$t" = opt;then col=3;fi
        awk -v c=$col -F '\t' 'NR>1{print $1,$c}' "$MATRIX/index/selector-$series.tsv" > baseline
        awk -F '\t' 'NR>1{print $1,$2}' "$t/builtin-$series.tsv" > measured
        cmp baseline measured
    done
    cmp cc/builtin-$series.tsv opt/builtin-$series.tsv
done
awk -F '\t' 'FNR>1{n++;if ($5==1) {if ($3!~/^(gnu|c)2y\./||$1!~/^(cc|opt)$/)exit 1; skip++} else if ($5==0)ok++;else exit 1}END{if(n!=520||skip!=40||ok!=480)exit 1}' {gcc,clang,cc,opt}/runs.tsv

```
